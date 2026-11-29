# -*- coding: utf-8 -*-
"""test_english_no_data.py - SETUP's language buttons with the kit's data\\ folder renamed or moved (#95): english.py
says the data folder is missing (not "the game is not set up yet"), and an English/Italian step stops before it
builds when a game file is not the original and its backup in data\\english_backup is gone (check.ps1 runs it; a
scratch kit data folder and game folder of small files, no game).
    python source\\test_english_no_data.py"""
import contextlib
import io
import json
import os
import shutil
import sys
import tempfile

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import english as E  # noqa: E402

fails = []


def check(cond, what):
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


def run(args):
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        rc = E.main(args)
    return rc, out.getvalue()


t = tempfile.mkdtemp(prefix="wccf-kit-nodata-")
try:
    data, game = os.path.join(t, "data"), os.path.join(t, "extracted")
    E.K.DATA = data                                       # not there yet: renamed away
    E.K.SETTINGS = os.path.join(data, "settings.json")
    E.BACK = os.path.join(data, "english_backup")
    E.MANIFEST = os.path.join(E.BACK, "manifest.json")
    for mode in (["on"], ["on", "it"], ["off"]):
        rc, said = run(mode)
        check(rc == 2 and "data folder is missing" in said and "not set up yet" not in said,
              "%s with no data folder: says the data folder is missing" % " ".join(mode))

    os.makedirs(os.path.join(game, "data", "string"))
    for n in ("client_Release.exe", "control_Release.exe", "match_Release.exe", E.BIN):
        with open(os.path.join(game, n), "wb") as f:
            f.write(b"the kit's English, not the original")
    os.makedirs(data)
    with open(E.K.SETTINGS, "w", encoding="utf-8") as f:
        json.dump({"game": game}, f)
    check(E.no_backup(game) == [E.BIN, E.PROJECTOR], "changed files with no backup are named; missing ones are not")
    rc, said = run(["on"])
    check(rc == 1 and "english_backup" in said and "building" not in said,
          "on: stops before building, and says the backup is not there")
    os.makedirs(os.path.join(E.BACK, "data", "string"))
    shutil.copy(os.path.join(game, E.BIN), os.path.join(E.BACK, E.BIN))
    with open(E.MANIFEST, "w", encoding="utf-8") as f:
        json.dump({E.BIN: {"sega": E.SEGA[E.BIN]}}, f)
    check(E.no_backup(game) == [E.PROJECTOR], "a file with its backup in place is not named")
    n = 6
    print("english with no data folder: %d of %d checks passed" % (n - len(fails), n))
finally:
    shutil.rmtree(t, ignore_errors=True)

sys.exit(1 if fails else 0)
