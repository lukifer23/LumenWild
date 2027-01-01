"""Local, loopback-only integration tests. Uses temporary worlds and pseudo terminals."""
import fcntl
import os
from pathlib import Path
import pty
import re
import select
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
import tty

build = Path(__file__).resolve().parent / "build"
host = [str(build / "islesd")]
bridge = [str(build / "tether")]
guest = shlex.split(os.environ.get("LW_GUEST", "")) or host
cable = shlex.split(os.environ.get("LW_TETHER", "")) or bridge
jobs = []

def launch(cmd, **kwargs):
    proc = subprocess.Popen(cmd, **kwargs)
    jobs.append(proc)
    return proc

def test(root):
    subprocess.run(host + ["--test", str(root / "sim")], check=True)
    world = root / "network"
    world.mkdir()
    with (world / "isle1.lw.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        denied = subprocess.run(host + ["--server", str(world)], timeout=4)
        assert denied.returncode == 2 and not (world / "isle1.lw").exists()
    server = launch(host + ["--server", str(world)])
    time.sleep(.3)
    assert server.poll() is None, "loopback port 36470 in use"
    other = root / "other"
    busy = subprocess.run(host + ["--server", str(other)], timeout=4)
    assert busy.returncode == 3 and not other.exists()
    print("PASS exclusive save lock and no writes on bind failure")
    # Two independent serial endpoints attach to the same game host.
    # Keep one direct connection to verify mixed transports.
    def links():
        tunnels = []
        for port in (36472, 36471):
            master, slave = pty.openpty()
            tty.setraw(slave)
            mac = launch(bridge + ["--hostfd"], stdin=master)
            tekko = launch(cable, stdin=slave, stdout=slave,
                           env=dict(os.environ, LW_TETHER_PORT=str(port)))
            tunnels.append((mac, tekko, master, slave))
        time.sleep(.6)
        for mac, tekko, _, _ in tunnels:
            assert mac.poll() is tekko.poll() is None
        return tunnels

    def drain(tunnels):
        for mac, tekko, master, slave in tunnels:
            assert tekko.wait(5) == mac.wait(5) == 0
            os.close(master)
            os.close(slave)

    ports = {1:36470, 2:36472, 3:36471}
    tunnels = links()
    peers = [launch((guest if i == 2 else host) +
                    ["--probe", "127.0.0.1", str(i), str(ports[i])],
                    stdout=subprocess.PIPE, text=True) for i in (1, 2, 3)]
    time.sleep(1)
    # A duplicate ID cannot assume a running player's inventory.
    assert server.poll() is None
    dup = subprocess.run(host + ["--probe", "127.0.0.1", "1"], timeout=10)
    assert dup.returncode == 3
    hashes = set()
    inventories = []
    for number, peer in enumerate(peers, 1):
        line, _ = peer.communicate(timeout=22)
        print(line.rstrip())
        assert peer.returncode == 0 and "saw 3 guests" in line
        assert ("boards 10" if number == 2 else "boards 15") in line, line
        inventories.append(line.split("inventory ")[1].strip())
        hashes.add(re.search(r"-> (\w+)", line).group(1))
    assert len(hashes) == 1
    assert len(set(inventories)) == 3
    drain(tunnels)
    server.terminate()
    assert server.wait(4) == 0
    assert (world / "isle1.lw").stat().st_size > 2048
    # Load the game after server restart, then check the previous voxel edits.
    server = launch(host + ["--server", str(world)])
    time.sleep(.25)
    assert server.poll() is None
    saved = hashes.pop()
    tunnels = links()
    resumed = [launch(host + ["--inspect", "127.0.0.1", str(i), str(ports[i])],
                      stdout=subprocess.PIPE, text=True) for i in (1, 2, 3)]
    for peer, inventory in zip(resumed, inventories):
        line, _ = peer.communicate(timeout=20)
        assert peer.returncode == 0 and f"world {saved} inventory {inventory}" in line, line
    server.terminate()
    assert server.wait(4) == 0
    drain(tunnels)
    print("PASS 3 peers, two serial PTYs, eight block edits including a wall and music box, matching worlds, duplicate rejection, all inventories after restart")

    # One cable session outlives the games on both of its ends.
    def seat(number=1, inspect=True):
        peer = subprocess.run(host + ["--inspect" if inspect else "--probe", "127.0.0.1", str(number), "36472"],
                              stdout=subprocess.PIPE, text=True, timeout=22)
        return peer.returncode, peer.stdout

    master, slave = pty.openpty()
    tty.setraw(slave)
    mac = launch(bridge + ["--hostfd"], stdin=master, stderr=subprocess.DEVNULL)
    tekko = launch(cable + ["--stay"], stdin=slave, stdout=slave,
                   env=dict(os.environ, LW_TETHER_PORT="36472"))
    time.sleep(.4)
    assert seat()[0] == 3, "joined without a host"
    for visit in range(3):
        server = launch(host + ["--server", str(world)])
        time.sleep(.3)
        # Leave and return, including at once, and lose a game mid-stream.
        for _ in range(4):
            rc, line = seat()
            assert rc == 0 and f"world {saved} inventory {inventories[0]}" in line, line
        killed = launch(host + ["--probe", "127.0.0.1", "1", "36472"], stdout=subprocess.DEVNULL)
        time.sleep(.35)
        killed.kill()
        killed.wait()
        time.sleep(.15)
        assert seat()[0] == 0
        server.terminate()
        assert server.wait(4) == 0
        assert seat()[0] == 3
    assert mac.poll() is tekko.poll() is None
    mac.terminate()
    assert mac.wait(5) == tekko.wait(5) == 0
    os.close(master)
    os.close(slave)
    print("PASS one cable session through repeated visits, a killed game, no host and three host restarts")

    party(root, world, saved, inventories[0])

def party(root, world, saved, pack):
    """party.py against a pretend console with a login, a shell and the real helper."""
    kit = root / "console"
    kit.mkdir()
    for source, name in ((build / "tether", "tether"), (build.parent / "usb-session.sh", "usb-session.sh")):
        shutil.copy(source, kit / name)
    getty = kit / "getty.sh"
    getty.write_text("""#!/bin/sh
export LW_TETHER_PORT=36472
while :; do
  printf 'pretend login: '; read who || exit 0
  printf 'Password: '; stty -echo; read word; stty echo; echo
  if [ "$who $word" = "player lantern" ]; then PS1='# ' sh -i; else echo Login incorrect; fi
done
""")
    near, cable_end = pty.openpty()
    far, console = pty.openpty()
    tty.setraw(cable_end)
    launch(["setsid", "-c", "sh", str(getty)], stdin=console, stdout=console, stderr=console)
    def pump():
        while True:
            for fd in select.select([near, far], [], [])[0]:
                try:
                    os.write(far if fd == near else near, os.read(fd, 65536))
                except OSError:
                    return
    threading.Thread(target=pump, daemon=True).start()

    def host_party(word="lantern"):
        log = (root / "party.log").open("w")
        job = launch([sys.executable, str(build.parent / "party.py"), str(world), "--port", os.ttyname(cable_end),
                      "--folder", str(kit)], stdin=subprocess.PIPE, stdout=log, stderr=log, text=True)
        job.stdin.write(f"player\n{word}\n")
        job.stdin.close()
        return job

    def visit(seconds=15, same=True):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            peer = subprocess.run(host + ["--inspect", "127.0.0.1", "1", "36472"], capture_output=True, text=True, timeout=20)
            if peer.returncode == 0:
                assert not same or f"world {saved} inventory {pack}" in peer.stdout, peer.stdout
                return
            time.sleep(.3)
        raise AssertionError("no link\n" + (root / "party.log").read_text())

    def finish(job, rc=0):
        assert job.wait(25) == rc, (root / "party.log").read_text()

    wrong = host_party("candle")
    finish(wrong, 1)
    assert "refused that login" in (root / "party.log").read_text()
    night = host_party()
    visit()
    visit()
    # The computer's end dies without a word. The party signs in again.
    helpers = subprocess.run(["pgrep", "-P", str(night.pid), "-x", "tether"], capture_output=True, text=True).stdout.split()
    assert len(helpers) == 1
    os.kill(int(helpers[0]), signal.SIGKILL)
    time.sleep(.5)
    visit(30)
    # And again in the middle of play, with half a message on its way.
    for _ in range(3):
        player = launch(host + ["--probe", "127.0.0.1", "1", "36472"], stdout=subprocess.DEVNULL)
        time.sleep(1.3)
        helpers = subprocess.run(["pgrep", "-P", str(night.pid), "-x", "tether"], capture_output=True, text=True).stdout.split()
        assert len(helpers) == 1
        os.kill(int(helpers[0]), signal.SIGKILL)
        time.sleep(.3)
        player.kill()
        player.wait()
        end = time.monotonic() + 30
        while (root / "party.log").read_text().count("linked.") < 3 + _:
            assert time.monotonic() < end, (root / "party.log").read_text()
            time.sleep(.2)
    night.send_signal(signal.SIGINT)
    finish(night)
    assert "World saved" in (root / "party.log").read_text()
    # Everything was signed out, so a second evening starts cleanly.
    again = host_party()
    visit(same=False)
    again.terminate()
    finish(again)
    print("PASS party host: refused login, two visits, four broken links, saved world and a second evening")

if __name__ == "__main__":
    try:
        with tempfile.TemporaryDirectory() as directory:
            test(Path(directory))
    finally:
        for job in jobs:
            if job.poll() is None:
                job.terminate()
                try:
                    job.wait(3)
                except subprocess.TimeoutExpired:
                    job.kill()
                    job.wait()
