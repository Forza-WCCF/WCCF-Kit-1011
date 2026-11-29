# -*- coding: utf-8 -*-
"""test_leftover_run.py - a run still going when PLAY starts (#94, check.ps1 runs it; no game, no box shown):
PLAY asks with a Yes/No box; Yes ends that run as PLAY.exe stop does, No (or no box) refuses as before.
    python source\\test_leftover_run.py"""
import os
import sys

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import play  # noqa: E402

n = 0
said, asked, stops = [], [], []
play.say = said.append
BUSY = [(7, 1, "control_Release.exe", r"C:\kit\extracted\control_Release.exe"), (8, 1, "python.exe", r"C:\kit\p.exe")]


def answer(yes, rc=0):
    play.ask_player = lambda text: asked.append(text) or yes
    play.stop = lambda force, check=False, keep_server=False: stops.append((force, keep_server)) or rc


answer(True)
assert play.end_leftover(BUSY, False) and stops == [(False, False)] and not said, (stops, said)
assert "still running" in asked[0] and "Yes" not in asked[0], "the box says what runs, its buttons say Yes / No"
n += 2
del stops[:], said[:]
answer(False)
assert not play.end_leftover(BUSY, True) and stops == [], "No: nothing stopped"
assert said == ["Already running (control_Release.exe, python.exe) - close the game's window first (a game that is "
                "stuck: PLAY.exe stop)."], said
n += 2
del stops[:], said[:]
answer(True, rc=3)                                   # the card rule refused (a card in, a match on): still refused
assert not play.end_leftover(BUSY, True) and stops == [(False, True)] and said[-1].startswith("Already running")
n += 1

assert play.message_box("YesNo")[-1].endswith("'WCCF 2010-11', 'YesNo')") and \
    play.message_box("OK")[0] == "powershell.exe", "the box is #92's PowerShell message box"
with open(os.path.join(KIT, "code", "play.py"), encoding="utf-8") as f:
    src = f.read()
assert "if not end_leftover(busy, server_here):\n            return 3" in src, "play() no longer asks at a busy start"
n += 2
print("leftover run: %d checks passed" % n)
