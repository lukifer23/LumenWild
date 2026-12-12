"""Local, loopback-only integration tests. Uses temporary worlds and pseudo terminals."""
import fcntl
import os
from pathlib import Path
import pty
import re
import shlex
import subprocess
import tempfile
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
