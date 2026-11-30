# -*- coding: utf-8 -*-
"""test_setup_game_files.py - #95: setup.check_files names a game copy cut short (a folder with fewer files, a file
cut short, a file the programs load missing) and passes a whole one, a bigger one and an English one; link_seat links
no program seat 1 never runs and removes an earlier setup's link to one, but keeps a file of its own (check.ps1 runs
it; a scratch game folder of small files, no game).
    python source\\test_setup_game_files.py"""
import os
import shutil
import sys
import tempfile

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import setup  # noqa: E402

fails, checks = [], 0


def check(cond, what):
    global checks
    checks += 1
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


def put(path, size):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"x" * size)


said = []
setup.ok = lambda msg: said.append("ok " + msg)
setup.note = lambda msg: said.append("NOTE " + msg)
setup.GAME_TOP = ("cg.dll", "kisoku.INI")
setup.GAME_FOLDERS = {"data\\sound": (3, 30), "data\\string": (2, None), "script": (1, 5)}


def run(game):
    del said[:]
    setup.check_files(game)
    return " | ".join(said)


t = tempfile.mkdtemp(prefix="wccf-kit-files-")
try:
    game, seat = os.path.join(t, "extracted"), os.path.join(t, "seat1")
    for n in setup.GAME_TOP:
        put(os.path.join(game, n), 1)
    for i in range(3):
        put(os.path.join(game, "data", "sound", "se", "s%d.bin" % i), 10)     # deeper folders count to data\sound
    put(os.path.join(game, "data", "string", "a.bin"), 7)
    put(os.path.join(game, "data", "string", "a.hf"), 7)
    put(os.path.join(game, "script", "x.lua"), 5)
    put(os.path.join(game, "local", "client_user_option.conf"), 1)             # setup's own: never counted
    r = run(game)
    check(r.startswith("ok ") and "all there" in r, "a whole copy passes: " + r)

    put(os.path.join(game, "data", "string", "a.bin"), 900)                    # English rewrote it: size not checked
    put(os.path.join(game, "data", "sound", "extra.bin"), 1)                   # one file more: a mod
    r = run(game)
    check(r.startswith("ok "), "an English copy and an extra file pass: " + r)

    os.remove(os.path.join(game, "data", "sound", "se", "s1.bin"))
    os.remove(os.path.join(game, "data", "sound", "extra.bin"))
    r = run(game)
    check(r.startswith("NOTE ") and "data\\sound has 2 of its 3 files" in r, "a missing file is named: " + r)
    put(os.path.join(game, "data", "sound", "se", "s1.bin"), 10)

    put(os.path.join(game, "script", "x.lua"), 2)
    r = run(game)
    check(r.startswith("NOTE ") and "script's files hold 2 of 5 bytes" in r, "a file cut short is named: " + r)
    put(os.path.join(game, "script", "x.lua"), 5)

    os.remove(os.path.join(game, "cg.dll"))
    shutil.rmtree(os.path.join(game, "data", "string"))
    r = run(game)
    check("missing beside the programs: cg.dll" in r and "data\\string has 0 of its 2 files" in r,
          "a missing DLL and a missing folder are both named: " + r)
    put(os.path.join(game, "cg.dll"), 1)
    os.makedirs(os.path.join(game, "[SYSTEM]"))
    put(os.path.join(game, "[SYSTEM]", "junk"), 1)
    put(os.path.join(game, "data", "string", "a.bin"), 7)
    put(os.path.join(game, "data", "string", "a.hf"), 7)
    r = run(game)
    check(r.startswith("ok "), "the disk image's [SYSTEM] folder is left out: " + r)

    # seat 1's links: no program it never runs; an earlier setup's link to one goes, a file of its own stays
    for d in setup.JUNCTIONS:
        os.makedirs(os.path.join(game, d), exist_ok=True)
    for n in ("Launcher.exe", "Launcher1011.exe.manifest", "testmode_Release.exe", "gametest.bat",
              "control_Release.exe", "match_Release.exe", "logowin.exe", "mxGetHwInfo.exe", "mxGetHwInfo.ini"):
        put(os.path.join(game, n), 1)
    os.makedirs(seat)
    os.link(os.path.join(game, "Launcher.exe"), os.path.join(seat, "Launcher.exe"))       # an earlier setup's link
    os.link(os.path.join(game, "logowin.exe"), os.path.join(seat, "logowin_sega.exe"))    # a kit-before-6 name
    put(os.path.join(seat, "game.bat"), 1)                                                  # not a link: its own
    setup.link_seat(seat, game)
    have = set(os.listdir(seat))
    check(not have & {"Launcher1011.exe.manifest", "testmode_Release.exe", "gametest.bat", "control_Release.exe",
                      "logowin.exe", "mxGetHwInfo.exe"}, "programs seat 1 never runs are not linked: %s" % sorted(have))
    check("Launcher.exe" not in have and "logowin_sega.exe" not in have, "an earlier setup's links to them are removed")
    check(os.path.isfile(os.path.join(game, "Launcher.exe")) and os.path.isfile(os.path.join(game, "logowin.exe")),
          "the game folder's own copies stay")
    check("game.bat" in have, "a file of seat 1's own (not a link) is left alone")
    check({"match_Release.exe", "mxGetHwInfo.ini", "cg.dll", "kisoku.INI"} <= have,
          "match_Release.exe and the other files are still linked")
    check(any("2 programs seat 1 never runs no longer linked" in s for s in said), "setup says how many it unlinked")
    print("setup game files: %d of %d checks passed" % (checks - len(fails), checks))
finally:
    shutil.rmtree(t, ignore_errors=True)

sys.exit(1 if fails else 0)
