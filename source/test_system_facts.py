# -*- coding: utf-8 -*-
"""test_system_facts.py - this PC's facts for a report (code\\helpers\\system.ps1, play.py's system_facts(), 2026-11-29):
the collector run for real on this PC writes every key, finds a DLL that replaces the game's graphics (DXVK) and never
the PC's name, the user's name or a folder path; one stuck past its time limit still writes what it found and an
"error:" line; play.py starts it without waiting, and no PowerShell never stops a start (check.ps1 runs it; scratch
folders only).
    python source\\test_system_facts.py"""
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import play  # noqa: E402

SCRIPT = os.path.join(KIT, "code", "helpers", "system.ps1")
KEYS = ["windows", "windows version", "windows build", "windows bits", "display language", "system locale", "cpu",
        "cpu cores", "ram", "displays", "scale", "graphics adapters", "touchscreen", "audio output",
        "d3dx9_40.dll (DirectX June 2010)", "graphics dlls, game folder", "graphics dlls, seat1",
        "free space, kit drive", "kit under OneDrive", "kit on the Desktop", "free space, game drive",
        "game under OneDrive", "game on the Desktop", "antivirus", "defender exclusions for the game", "on battery",
        "power plan"]
fails, checks = [], [0]


def check(cond, what, got=""):
    checks[0] += 1
    if not cond:
        fails.append(what)
        print("FAILED: %s%s" % (what, (" - %r" % (got,)) if got != "" else ""))


def collect(out, game, seat, limit=None):
    env = dict(os.environ, WCCF_SYSTEM_OUT=out, WCCF_KIT=KIT, WCCF_GAME=game, WCCF_SEAT=seat)
    if limit is not None:
        env["WCCF_SYSTEM_LIMIT"] = str(limit)
    t = time.time()
    rc = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File",
                         SCRIPT], env=env, stdin=subprocess.DEVNULL, capture_output=True, timeout=60).returncode
    with open(out, encoding="utf-8") as f:
        return rc, f.read(), time.time() - t


tmp = tempfile.mkdtemp(prefix="wccf-system-")
try:
    game, seat = os.path.join(tmp, "sbwg", "extracted"), os.path.join(tmp, "sbwg", "seat1")
    os.makedirs(game)
    os.makedirs(seat)
    with open(os.path.join(game, "d3d9.dll"), "wb") as f:      # a stand-in for DXVK's
        f.write(b"MZ" + b"\0" * 98)

    rc, text, took = collect(os.path.join(tmp, "system.txt"), game, seat)
    if len(sys.argv) > 1:                                      # a copy for whoever reads this PC's facts
        shutil.copy(os.path.join(tmp, "system.txt"), sys.argv[1])
    facts = dict(line.split(": ", 1) for line in text.splitlines() if ": " in line)
    check(rc == 0 and "error" not in facts, "the collector ends well within its time", (rc, took))
    check([k for k in KEYS if k not in facts] == [], "every key written", [k for k in KEYS if k not in facts])
    check(facts.get("graphics dlls, game folder") == "d3d9.dll 100 bytes version none", "a d3d9.dll beside the game "
          "is named with its size", facts.get("graphics dlls, game folder"))
    check(facts.get("graphics dlls, seat1") == "none", "none in seat1", facts.get("graphics dlls, seat1"))
    check(re.fullmatch(r"\d+\.\d+", facts.get("windows build", "")), "the build with its update number",
          facts.get("windows build"))
    names = [os.environ.get("COMPUTERNAME", ""), os.environ.get("USERNAME", "")]
    for n in names:
        check(len(n) < 3 or not re.search(r"(?<![0-9A-Za-z])%s(?![0-9A-Za-z])" % re.escape(n), text, re.I),
              "the PC's and the user's name never written")
    for p in (os.environ.get("USERPROFILE", ""), KIT, game, tmp):
        check(p and p.lower() not in text.lower(), "no folder path", p)
    try:                                                       # driver versions look like IPs: this PC's own
        ips = [ip for ip in socket.gethostbyname_ex(socket.gethostname())[2] if ip != "127.0.0.1"]
    except OSError:
        ips = []
    check(not [ip for ip in ips if re.search(r"(?<![0-9.])%s(?![0-9.])" % re.escape(ip), text)] and
          not re.search(r"\b([0-9A-F]{2}[:-]){5}[0-9A-F]{2}\b", text, re.I), "no IP or MAC address")

    rc, text, took = collect(os.path.join(tmp, "stuck.txt"), game, seat, limit=0)    # stopped at once: "stuck"
    check(rc == 1 and text.splitlines()[-1:] and text.splitlines()[-1].startswith("error: the queries took over 0 s"),
          "a stuck query: the file says so and the collector ends", (rc, text[-200:]))

    # play.py: started, never waited on; the file arrives later
    play.K.LOGS = tmp
    os.remove(os.path.join(tmp, "system.txt"))
    t = time.time()
    play.system_facts(game, seat)
    check(time.time() - t < 2, "play.py does not wait for the collector", time.time() - t)
    for _ in range(300):
        if os.path.isfile(os.path.join(tmp, "system.txt")):
            break
        time.sleep(0.1)
    check(os.path.isfile(os.path.join(tmp, "system.txt")), "play.py's collector writes data\\logs\\system.txt")
    time.sleep(1)                                              # its last write ends before the folder goes

    said, real = [], play.subprocess.Popen

    def no_powershell(*a, **k):
        raise FileNotFoundError(2, "The system cannot find the file specified")
    play.subprocess.Popen, play.say = no_powershell, said.append
    try:
        play.system_facts(game, seat)                          # Wine: no PowerShell
    finally:
        play.subprocess.Popen = real
    check(len(said) == 1 and "not written" in said[0], "no PowerShell: one line, no error", said)
finally:
    shutil.rmtree(tmp, ignore_errors=True)

print("system facts: %d checks, %d failed" % (checks[0], len(fails)))
sys.exit(1 if fails else 0)
