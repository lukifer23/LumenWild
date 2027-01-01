#!/usr/bin/env python3
"""Play Lumenwild together on Tekkos plugged into this computer.

    sh src/build.sh host
    python3 src/party.py ~/Lumenwild-crew

Starts the shared world here and links every Tekko on a USB cable. On each
handheld choose Join a World, its own guest slot, then USB via PC or Mac.
The console login is asked for once and is never written down. Ctrl-C saves
the world, closes the links and signs out.
"""
import argparse, fcntl, getpass, glob, os, re, select, signal, subprocess, sys, termios, threading, time, tty
from pathlib import Path

here = Path(__file__).resolve().parent
folder = "/home/player/lumenwild-v2"
prompt = "lantern-party> "
stop = threading.Event()

def say(*words):
    print(time.strftime("%H:%M:%S"), *words, flush=True)

class Refused(Exception):
    """The login was wrong. Trying again would only repeat it."""

class Console:
    """One serial login, used only to start and stop the link."""
    def __init__(self, port):
        self.fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            fcntl.ioctl(self.fd, termios.TIOCEXCL)
            tty.setraw(self.fd)
        except BaseException:
            os.close(self.fd)
            raise
        self.count = 0

    def write(self, text):
        data = text.encode()
        while data:
            if not select.select([], [self.fd], [], 5)[1]:
                raise OSError("console stopped reading")
            data = data[os.write(self.fd, data):]

    def until(self, pattern, seconds):
        seen, end = b"", time.monotonic() + seconds
        while time.monotonic() < end and not stop.is_set():
            if select.select([self.fd], [], [], .1)[0]:
                part = os.read(self.fd, 65536)
                if not part:
                    raise OSError("console closed")
                seen += part
                if re.search(pattern, seen):
                    return seen
        return None

    def login(self, user, word):
        seen = b""
        for _ in range(3):
            self.write("\r")
            seen = self.until(rb"(login: ?|[#$>] ?)$", 3) or b""
            if seen.endswith(prompt.encode()):
                # A broken link dropped back to our own shell. Leave it.
                self.write("stty sane\nexit\n")
                seen = self.until(rb"login: ?$", 12) or b""
            if seen:
                break
            # Or our own helper is still waiting for the link to return.
            self.write("\nLWSTOP\n")
            self.until(rb"LWBYE", 2)
            time.sleep(.5)
        if not re.search(rb"login: ?$", seen):
            # Never type into a session that someone else left open.
            raise OSError("no login prompt. Sign out of the console first")
        self.write(user + "\r")
        if self.until(rb"[Pp]assword: ?$", 6):
            self.write(word + "\r")
        seen = self.until(rb"(incorrect|login: ?$|[#$] ?(\x1b\[[0-9;?]*[a-zA-Z])*$)", 12)
        if not seen or b"ncorrect" in seen or re.search(rb"login: ?$", seen):
            raise Refused()
        self.run(f"stty -echo; PS1='{prompt}'; PS2=; unset HISTFILE")

    def run(self, command, seconds=15):
        self.count += 1
        mark = f"E{os.getpid()}_{self.count}"
        self.write(f"{command}\nprintf '\\n%s:%s:' {mark[:2]}''{mark[2:]} $?; echo\n")
        seen = self.until(rf"\n{mark}:(\d+):".encode(), seconds)
        if seen is None:
            raise OSError("console did not answer")
        found = re.search(rf"\r?\n{mark}:(\d+):".encode(), seen)
        return int(found[1]), seen[:found.start()].decode(errors="replace").replace("\r", "").replace(prompt, "").strip()

    def close(self, leave=True):
        try:
            if leave:
                self.write("stty sane\nexit\n")
                time.sleep(.3)
        except OSError:
            pass
        try:
            fcntl.ioctl(self.fd, termios.TIOCNXCL)
        except OSError:
            pass
        os.close(self.fd)

def link(port, user, word, before, folder, problems):
    """Keep one Tekko connected until the party ends, even if its cable drops."""
    name, quiet = Path(port).name, False
    while not stop.is_set():
        desk = None
        helper = None
        signed = False
        try:
            desk = Console(port)
            desk.login(user, word)
            signed = True
            rc, _ = desk.run(f"test -x {folder}/tether && grep -q -- --stay {folder}/tether")
            if rc:
                problems.append(f"{name} needs Lumenwild 6.0 or later")
                return
            if before:
                desk.run(before)
                before = None
            desk.write(f"sh {folder}/usb-session.sh --stay\n")
            helper = subprocess.Popen([str(here / "build/tether"), "--hostfd"], stdin=desk.fd,
                                      stderr=subprocess.DEVNULL, start_new_session=True)
            say(name, "linked. Join a World > guest slot > USB via PC or Mac")
            quiet = False
            while helper.poll() is None and not stop.wait(.2):
                pass
            if not stop.is_set():
                say(name, "link lost. Trying again")
        except Refused:
            problems.append(f"{name} refused that login")
            return
        except OSError as error:
            if not quiet and not stop.is_set():
                say(name, "waiting:", error)
            quiet = True
        finally:
            if helper and helper.poll() is None:
                helper.terminate()
                try:
                    helper.wait(5)
                except subprocess.TimeoutExpired:
                    helper.kill()
                    helper.wait()
            if desk:
                time.sleep(.2)
                desk.close(signed)
        stop.wait(2)

def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("world", help="folder for the shared world, made if missing")
    ask.add_argument("--seed", default="1701")
    ask.add_argument("--mode", default="0", choices="0123", help="0 Expedition, 1 Haven, 2 Creative, 3 Dusk Rush")
    ask.add_argument("--port", action="append", help="one console, instead of every one found")
    ask.add_argument("--no-server", action="store_true", help="link to a game already hosted on this computer")
    ask.add_argument("--before", help=argparse.SUPPRESS)
    ask.add_argument("--folder", default=folder, help=argparse.SUPPRESS)
    a = ask.parse_args()
    ports = a.port or sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/cu.usbmodem*"))
    if not ports:
        sys.exit("No Tekko found. Plug one in with a data cable.")
    if len(ports) > 3:
        sys.exit("A world has room for three guests. Choose consoles with --port.")
    for tool in ("islesd", "tether"):
        if not (here / "build" / tool).exists():
            sys.exit("Run  sh src/build.sh host  first.")
    for port in ports:
        if not os.access(port, os.R_OK | os.W_OK):
            sys.exit(f"This account may not use {port}. Ask for serial port access first.")
    user = input("Console user: ").strip()
    word = getpass.getpass("Console password (not saved): ") if sys.stdin.isatty() else sys.stdin.readline().rstrip("\n")
    for number in (signal.SIGINT, signal.SIGTERM):
        signal.signal(number, lambda *_: stop.set())
    server = None
    if not a.no_server:
        world = Path(a.world).expanduser()
        world.mkdir(parents=True, exist_ok=True)
        server = subprocess.Popen([str(here / "build/islesd"), "--server", str(world), a.seed, a.mode], start_new_session=True)
        time.sleep(.5)
        if server.poll() is not None:
            sys.exit("The shared world could not be opened.")
    problems = []
    seats = [threading.Thread(target=link, args=(port, user, word, a.before and a.before.replace("@N", str(n)), a.folder, problems))
             for n, port in enumerate(ports, 1)]
    for seat in seats:
        seat.start()
    while not stop.is_set() and any(seat.is_alive() for seat in seats):
        if server and server.poll() is not None:
            problems.append("the shared world stopped")
            break
        stop.wait(.3)
    stop.set()
    for seat in seats:
        seat.join()
    if server and server.poll() is None:
        server.terminate()
        if server.wait(20):
            problems.append("the shared world could not be saved")
        else:
            say("World saved in", a.world)
    for problem in problems:
        print("Problem:", problem)
    return bool(problems)

if __name__ == "__main__":
    sys.exit(main())
