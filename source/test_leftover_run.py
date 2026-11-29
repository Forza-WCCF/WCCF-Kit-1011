# -*- coding: utf-8 -*-
"""test_leftover_run.py - a run still going when PLAY starts (#94, check.ps1 runs it; no game, no box shown):
PLAY asks with a Yes/No box; Yes ends that run as PLAY.exe stop does, No (or no box) refuses as before.  Then with
stand-in processes (build\\zz_spin.exe copied as two scratch kits' Pythons and game programs): a cabinet's fatal
crash stops nothing (the projector keeps running - Kit 9.5's review), and the box's Yes then ends that run - only that
kit's programs, never the other kit's.
    python source\\test_leftover_run.py"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import types

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import kit_common as K  # noqa: E402
import play  # noqa: E402

n = 0
real_stop, real_say = play.stop, play.say
said, asked, stops = [], [], []
play.say = said.append
BUSY = [(7, 1, "control_Release.exe", r"C:\kit\extracted\control_Release.exe"), (8, 1, "python.exe", r"C:\kit\p.exe")]


def answer(yes, rc=0):
    play.ask_player = lambda text: asked.append(text) or yes
    play.stop = lambda force, check=False, keep_server=False: stops.append((force, keep_server)) or rc


answer(True)
BOX = "The game is still running from your last start - a box asks whether to end it (it waits 120 s)."
assert play.end_leftover(BUSY, False) and stops == [(False, False)] and said == [BOX], (stops, said)
assert "still running" in asked[0] and "Yes" not in asked[0], "the box says what runs, its buttons say Yes / No"
n += 2
del stops[:], said[:]
answer(False)
assert not play.end_leftover(BUSY, True) and stops == [], "No: nothing stopped"
assert said == [BOX, "Already running (control_Release.exe, python.exe) - close the game's window first (a game that is "
                "stuck: PLAY.exe stop)."], said
n += 2
del stops[:], said[:]
answer(True, rc=3)                                   # the card rule refused (a card in, a match on): still refused
assert not play.end_leftover(BUSY, True) and stops == [(False, True)] and said[-1].startswith("Already running")
n += 1

assert play.message_box("YesNo")[-1].endswith("'WCCF 2010-11', 'YesNo', 'Question', 'No', 'DefaultDesktopOnly')") and \
    play.message_box("OK")[-1].endswith("'OK', 'Information', 'OK', 'DefaultDesktopOnly')") and \
    play.message_box("OK")[0] == "powershell.exe", "the box: #92's PowerShell message box, on top, Yes/No's default No"
assert not play.BOX_FLAGS & 0x00000008 and play.BOX_FLAGS & 0x08000000, \
    "never DETACHED_PROCESS (a detached PowerShell ends at once and shows nothing - Kit 9.5's review)"
with open(os.path.join(KIT, "code", "play.py"), encoding="utf-8") as f:
    src = f.read()
assert "if not end_leftover(busy, server_here):\n            return 3" in src, "play() no longer asks at a busy start"
n += 2

# ---- stand-in processes ------------------------------------------------------------------------------------------
SPIN = os.path.join(KIT, "source", "build", "zz_spin.exe")
assert os.path.isfile(SPIN), "no build\\zz_spin.exe - run source\\build.ps1 first"
root = tempfile.mkdtemp(prefix="wccf_leftover_")
procs = []


def scratch_kit(name):
    k = os.path.join(root, name)
    for d in ("python", "extracted", "seat1", os.path.join("data", "logs")):
        os.makedirs(os.path.join(k, d))
    for exe in (r"python\python.exe", r"extracted\control_Release.exe", r"extracted\match_Release.exe"):
        shutil.copy(SPIN, os.path.join(k, exe))
    return k


def spin(kit, exe):
    p = subprocess.Popen([os.path.join(kit, exe), "0", "120"])     # no busy thread: asleep for 2 minutes
    procs.append(p)
    return p


def gone(ps, seconds=5):
    end = time.time() + seconds
    while time.time() < end and any(p.poll() is None for p in ps):
        time.sleep(0.1)
    return all(p.poll() is not None for p in ps)


a, b = scratch_kit("a"), scratch_kit("b")
game = os.path.join(a, "extracted")
K.KIT, K.LOGS = a, os.path.join(a, "data", "logs")                 # kit_pythons() and read_log() see kit a only
play.RUNNING, play.LOCK = os.path.join(a, "data", "running.json"), os.path.join(a, "data", "run.lock")
play.KEEPER_WANTED = os.path.join(a, "data", "server.wanted")
play.setup_state = lambda: (game, os.path.join(a, "seat1"))
play.card_in, play.club_session = (lambda: False), (lambda: ("closed", 0))
saved = []
play.logs_saved_after = lambda why, g: saved.append(why)           # no ZIP in the real Downloads
fake_cards = types.ModuleType("cards")
fake_cards.formation = types.SimpleNamespace(keep=lambda seat: None)
sys.modules["cards"], sys.modules["cards.formation"] = fake_cards, fake_cards.formation
play.stop, play.say = real_stop, real_say


def ours():
    """what a stop of kit a would end; never anything outside the scratch kit (the checks beside run this Python)"""
    got = K.game_processes(game) + play.kit_pythons()
    assert got and all(os.path.normcase(p[3]).startswith(os.path.normcase(a) + os.sep) for p in got), got
    return got


try:
    other = [spin(b, r"python\python.exe"), spin(b, r"extracted\control_Release.exe")]
    seat = spin(a, r"python\python.exe")
    seat.kill()
    seat.wait()
    run = [spin(a, r"python\python.exe"), spin(a, r"python\python.exe"),
           spin(a, r"extracted\control_Release.exe"), spin(a, r"extracted\match_Release.exe")]
    with open(play.RUNNING, "w", encoding="utf-8") as f:
        json.dump({"mode": "local", "processes": {str(run[0].pid): "projector launcher", str(seat.pid): "seat 1 launcher",
                                                  str(run[1].pid): "scene service"}}, f)
    with open(os.path.join(K.LOGS, "run_seat1.txt"), "w", encoding="utf-8") as f:
        f.write("  t+737.2s SECOND-chance / FATAL exception 0xC0000005 at 0x6D5D50A1\n")
    assert len(ours()) == 4
    rc = play._ended(game)
    assert rc == 3 and all(p.poll() is None for p in run), "a cabinet's fatal crash stopped its run: rc %r" % rc
    assert os.path.exists(play.RUNNING), "running.json dropped while the run goes on"
    n += 2

    play.ask_player = lambda text: True                 # the next start finds that run: the box's Yes ends it
    assert play.end_leftover(ours(), False) and gone(run), "the box's Yes left kit a's programs running"
    n += 1
    assert all(p.poll() is None for p in other), "a stop of kit a ended another kit's programs"
    n += 1
finally:
    for p in procs:
        if p.poll() is None:
            p.kill()
            p.wait()
    shutil.rmtree(root, ignore_errors=True)
print("leftover run: %d checks passed" % n)
