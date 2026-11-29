# -*- coding: utf-8 -*-
"""test_setup_place.py - the game or the kit on the Desktop or under OneDrive (#95): setup.py notes it and goes on
(OneDrive can lock files or keep them online only); a plain folder gets no note (check.ps1 runs it; only paths, no
game, nothing written).
    python source\\test_setup_place.py"""
import os
import sys

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import setup  # noqa: E402

fails = []


def check(cond, what):
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


for k in ("OneDrive", "OneDriveConsumer", "OneDriveCommercial"):
    os.environ.pop(k, None)
os.environ["OneDriveCommercial"] = r"C:\Users\p\Work Files"      # a business OneDrive with no "OneDrive" in its name
cases = [
    (r"C:\WCCF\extracted", None),
    (r"D:\Games\WCCF", None),
    (r"C:\Users\p\Desktop\WCCF\extracted", "on the Desktop"),
    (r"C:\Users\p\OneDrive\Desktop\WCCF", "in a OneDrive folder"),
    (r"C:\Users\p\OneDrive - Company\Games\WCCF", "in a OneDrive folder"),
    (r"C:\Users\p\Work Files\WCCF", "in a OneDrive folder"),
    (r"C:\Users\p\Work Files 2\WCCF", None),
    (r"C:\Games\DesktopGames\WCCF", None),
]
for path, want in cases:
    got = setup.risky_place(path)
    check(got == want, "%s: %r (wanted %r)" % (path, got, want))

said = []
setup.note = said.append
setup.K.KIT = r"C:\WCCF-kit"
setup.place_notes(r"C:\Users\p\Desktop\extracted")
check(len(said) == 1 and "Desktop" in said[0] and "C:\\WCCF" in said[0], "one note for the game on the Desktop")
said.clear()
setup.place_notes(r"C:\WCCF\extracted")
check(not said, "a plain folder: no note")
n = len(cases) + 2
print("setup place notes: %d of %d checks passed" % (n - len(fails), n))
sys.exit(1 if fails else 0)
