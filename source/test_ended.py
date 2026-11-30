# -*- coding: utf-8 -*-
"""test_ended.py - play.py's choice when a game window's launcher ends (check.ps1 runs it; nothing live, no game):
a closed window stops the rest, a crash never does; another crash stops nothing while another game
window runs (the projector keeps running).
    python source\\test_ended.py"""
import os
import sys

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
import play  # noqa: E402

CLOSED = "  t+ 42.0s %s - ending client_Release.exe\n" % play.WINDOW_CLOSED
roles = {10: "scene service", 11: "server launcher", 12: "projector launcher", 13: "seat 1 launcher", 14: "key driver"}
win = play.window_launchers(roles)
assert win == {12: "run_projector.txt", 13: "run_seat1.txt"}, win
assert play.window_launchers({20: "seat 2 launcher", 21: "seat  launcher"}) == {20: "run_seat1.txt"}


def logs(**text):
    return lambda name: text.get(name.replace(".txt", ""), "")


assert play.crashed_logs(win, {12}, logs(run_seat1=CLOSED)) is None, "seat closed: the rest stops"
assert play.crashed_logs(win, {12}, logs(run_seat1="  FATAL 0xC0000005\n")) == ["run_seat1.txt"], "seat crashed"
assert play.crashed_logs(win, {13}, logs()) == ["run_projector.txt"], "projector crashed: seat 1 plays on"
FATAL = "  t+737.2s SECOND-chance / FATAL exception 0xC0000005\n"     # #94: the cabinet never comes back by itself
assert play.crashed_logs(win, {12}, logs(run_seat1=FATAL)) == ["run_seat1.txt"], \
    "seat's fatal crash: the projector keeps running (Ali's rule; the next PLAY's box ends the run)"
assert play.crashed_logs(win, {13}, logs(run_projector=FATAL)) == ["run_projector.txt"], "projector's: seat 1 plays on"
assert play.crashed_logs(win, set(), logs()) is None, "no game window left: the rest stops"
assert play.crashed_logs(win, {12, 13}, logs()) == [], "nothing ended (a hand-run ended): nothing stops"
assert play.crashed_logs({}, set(), logs()) is None, "no running.json: the rest stops, as before"

# the projector's window never stops the run (2026-10-17), closed or gone; the cabinet's still does
assert play.projector_only(win, {13}), "projector gone, seat 1 runs: nothing stops"
assert not play.projector_only(win, {12}), "seat 1 gone: the rest stops, the projector too"
assert not play.projector_only(win, set()), "both gone: the rest stops"
assert not play.projector_only(win, {12, 13}), "nothing ended: not a projector close"
assert not play.projector_only({13: "run_seat1.txt"}, set()), "online, no projector: the cabinet's close stops the rest"

# the projector closed, its game quitting by itself (exit code 0, before debugger.py saw the window go): a close
EXIT0 = "  t+ 61.0s %s\n" % play.CLEAN_EXIT
assert play.projector_only(win, {13}) and play.went_wrong(["run_projector.txt"], logs(run_projector=EXIT0)) == []
assert play.crashed_logs(win, {13}, logs(run_projector=EXIT0)) is None, "a clean quit is a close"
with open(os.path.join(KIT, "code", "play.py"), encoding="utf-8") as f:   # CLOSE PROJECTOR's line in its log
    assert '"  %s %s - by CLOSE PROJECTOR (SETTINGS)\\n" % (time.strftime("%H:%M:%S"), WINDOW_CLOSED)' in f.read()

# the stop after the cabinet's close judges only what has ended: the projector alive at the stop is no crash
assert play.gone_logs(win, {12}) == ["run_seat1.txt"] and play.gone_logs(win, set()) == sorted(win.values())
assert play.went_wrong(play.gone_logs(win, {12}), logs(run_seat1=CLOSED)) == [], "the projector the stop ends"

with open(os.path.join(KIT, "code", "hardware", "debugger.py"), encoding="utf-8") as f:
    dbg = f.read()
assert play.WINDOW_CLOSED in dbg and 'process exited, %s' in dbg and '"exit code 0x%08X"' in dbg, \
    "debugger.py no longer prints the lines play.py looks for"

# a run that went wrong (the automatic report, 2026-10-11): a crash, or the server link lost
seat = ["run_seat1.txt"]
assert play.went_wrong(seat, logs(run_seat1=CLOSED)) == [], "closed by the player, link fine: nothing to report"
assert play.went_wrong(seat, logs(run_seat1="  t+ 9.0s process exited\n"))[0].startswith(
    "run_seat1.txt: the game window went by itself"), "gone without a close: reported"
why = play.went_wrong(seat, logs(run_seat1=CLOSED + "  SECOND-chance / FATAL exception 0xC0000005\n"))
assert why == ["run_seat1.txt: a crash recorded (SECOND-chance / FATAL)"], why
why = play.went_wrong(seat, logs(run_seat1=CLOSED, server_link="2026-10-11 20:01:02 UP 1.2.3.4\n"
                                 "2026-10-11 20:09:40 LOST (it was up 518 s)\n"))
assert why == ["server_link.txt: 2026-10-11 20:09:40 LOST (it was up 518 s)"], why
assert play.went_wrong(seat, logs(run_seat1=CLOSED, run_server="  STOP: invalid parameter\n")) == [
    "run_server.txt: a crash recorded (STOP: invalid parameter)"], "a crash of the server on this PC counts too"
for sign in play.CRASH_SIGNS:                                    # the words must stay the launcher's own
    assert sign in dbg, "debugger.py no longer prints %r" % sign
with open(os.path.join(KIT, "source", "panel", "wccfpanel.c"), encoding="utf-8") as f:
    assert " LOST (it was up " in f.read(), "wccfpanel.c no longer writes the LOST line play.py looks for"
# the game's picture lost (#96): wccfk.dll's picture_lost.txt line makes the run one that went wrong
why = play.went_wrong(seat, logs(run_seat1=CLOSED, picture_lost="03:12:09 the projector: the picture is LOST - "
                                 "Present failed for 5016 ms (0x88760868)\n"))
assert why == ["picture_lost.txt: 03:12:09 the projector: the picture is LOST - Present failed for 5016 ms "
               "(0x88760868)"], why
with open(os.path.join(KIT, "source", "hook", "wccfk.c"), encoding="utf-8") as f:
    hook = f.read()
assert '"picture_lost.txt"' in hook and ": the picture is LOST - Present failed for" in hook, \
    "wccfk.c no longer writes the picture_lost.txt line play.py looks for"

# SAVE LOGS after a run that went wrong (2026-11-27): the ZIP in Downloads and the player told where, no window here
import shutil  # noqa: E402
import tempfile  # noqa: E402
from online import send_logs  # noqa: E402
down, told, said = tempfile.mkdtemp(prefix="wccf_saved_"), [], []
scratch = tempfile.mkdtemp(prefix="wccf_saved_data_")
send_logs.downloads, play.tell_player, play.say = (lambda: down), told.append, said.append
play.AUTO_SAVED, play.PANEL = os.path.join(scratch, "logs_saved.txt"), os.path.join(scratch, "panel.txt")
WHY = ["run_seat1.txt: the game window went by itself, not closed"]
try:
    play.logs_saved_after(WHY, None)
    got = os.listdir(down)
    assert len(got) == 1 and got[0].startswith("WCCF-2010-11-logs-") and len(told) == 1 and got[0] in told[0] \
        and "went by itself" in told[0], (got, told)
    assert said and got[0] in said[-1] and down not in said[-1], "the log names the ZIP, never its folder: %r" % said
    play.logs_saved_after(WHY, None)                 # a game that crashes at every start: no second ZIP or box
    assert len(os.listdir(down)) == 1 and len(told) == 1, "saved again within AUTO_SAVE_GAP"
    os.utime(play.AUTO_SAVED, (0, 0))                # the last one long ago, but auto_logs=0: nothing either
    with open(play.PANEL, "w", encoding="ascii") as f:
        f.write("auto_logs=0\n")
    play.logs_saved_after(WHY, None)
    assert len(os.listdir(down)) == 1 and len(told) == 1, "auto_logs=0 still saved the logs"
finally:
    shutil.rmtree(down, ignore_errors=True)
    shutil.rmtree(scratch, ignore_errors=True)
print("ended: 33 checks passed")
