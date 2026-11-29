# -*- coding: utf-8 -*-
"""test_setup_zone.py - a game copy made from some extracts carries Windows' download marks (name_Zone.Identifier,
or name + WSL's stand-in for ":" + Zone.Identifier) and the disk image's [SYSTEM] folder (#95): setup.link_seat links
neither into seat1\\, removes a mark an earlier setup linked, and still links the game's own files (check.ps1 runs it;
a scratch game folder of small files, no game).
    python source\\test_setup_zone.py"""
import os
import shutil
import sys
import tempfile

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import setup  # noqa: E402

fails = []


def check(cond, what):
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


t = tempfile.mkdtemp(prefix="wccf-kit-zone-")
try:
    game, seat = os.path.join(t, "extracted"), os.path.join(t, "seat1")
    for d in setup.JUNCTIONS + ["[SYSTEM]"]:
        os.makedirs(os.path.join(game, d))
    os.makedirs(seat)
    marks = ["mxGetHwInfo.exe_Zone.Identifier", "control_Release.exeZone.Identifier"]
    for n in ["mxGetHwInfo.exe", "control_Release.exe"] + marks:
        with open(os.path.join(game, n), "wb") as f:
            f.write(b"x")
    with open(os.path.join(seat, "match_Release.exe_Zone.Identifier"), "wb") as f:   # an earlier setup's link
        f.write(b"x")
    setup.ok = lambda msg: None
    setup.link_seat(seat, game)
    have = set(os.listdir(seat))
    check({"mxGetHwInfo.exe", "control_Release.exe"} <= have, "the game's own files are linked")
    check(not any(setup.ZONE_MARK.search(n) for n in have), "no Zone.Identifier file in seat1\\")
    check("[SYSTEM]" not in have, "no [SYSTEM] folder in seat1\\")
    check(all(os.path.isfile(os.path.join(game, n)) for n in marks), "the marks in the game folder are left as they are")
    check(not setup.ZONE_MARK.search("Zone.Identifier.txt") and not setup.ZONE_MARK.search("client_Release.exe"),
          "other names are not taken for a mark")
    n = 5
    print("setup zone marks: %d of %d checks passed" % (n - len(fails), n))
finally:
    shutil.rmtree(t, ignore_errors=True)

sys.exit(1 if fails else 0)
