# -*- coding: utf-8 -*-
"""test_host.py - HOST and the two settings that were only in the README (2026-11-29), in scratch files (check.ps1 runs
it; nothing starts, nothing is asked of Windows - a stand-in answers for PowerShell):
  - helpers\\lan.py: this PC's home-network address (never a VPN's or 169.254), the firewall read, its one prompt only
    when something is missing, Cancel's block rules taken out, a refusal never stops the start
  - play.py: a plain start with the SETTINGS panel's HOST, and "PLAY.exe host", start the server then this PC's cabinet
    on it as DREAM TEAM at that address; no network = this PC alone; data\\hosting.txt for the panel; closing a HOST
    run's game ends its server, closing a cabinet beside a "PLAY.exe server" does not; a full stop forgets the address
  - USE on a backup (cards\\wallet.py restore, play.py card_restore=): only this card's own backups, the card in the slot
    kept as a backup, a bad request leaves the slot alone; the club view lists only the slot card's backups
    python source\\test_host.py"""
import json
import os
import shutil
import sys
import tempfile

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = tempfile.mkdtemp(prefix="wccf-host-")
sys.path.insert(0, os.path.join(KIT, "code"))
import play  # noqa: E402
from helpers import defender, lan  # noqa: E402
from cards import edit as E  # noqa: E402
from cards import view as V  # noqa: E402
from cards import wallet as W  # noqa: E402

fails, n = [], 0


def check(cond, what):
    global n
    n += 1
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


BLOCKS = [bytearray(16) for _ in range(256)]
BLOCKS[4][8:12] = bytes([0x95, 0x71, 0x66, 0x40])                 # the reader signature (as test_wallet_transferred)
BLOCKS[6][12:16] = bytes([0x00, 0x98, 0x96, 0x81])


def card(path, term):
    """a card file the game accepts; term: its contract, so two cards differ"""
    copy = bytearray(E.D.COPY_BYTES)
    _key, row, bit = E.resolve("Coach.COACH_LAST_TERM")
    E.write_bits(copy, bit, row[3] * row[4], term)
    with open(path, "wb") as f:
        f.write(E.stamp_copy(bytes([0xDE, 0xAD, 0xBE, 0xEF, 0x18, 0xF0, 0xFF]) + bytes(9), BLOCKS, copy))


def read(path):
    with open(path, "rb") as f:
        return f.read()


said = []
real_runner = defender.runner
try:
    # ---- the address: the route's, if it is a home network's; else the name's first private one; else none
    check(lan.address(route=lambda: "192.168.1.10") == "192.168.1.10", "the route's home address")
    check(lan.address(route=lambda: "100.101.1.2", names=lambda: ["100.101.1.2", "10.0.0.5"]) == "10.0.0.5",
          "a VPN's address on the route: the PC's own home address instead")
    check(lan.address(route=lambda: "169.254.3.3", names=lambda: ["169.254.3.3"]) is None, "169.254 only: none")

    def no_route():
        raise OSError("no route")
    check(lan.address(route=no_route, names=lambda: ["172.20.1.9"]) == "172.20.1.9", "no route: the name's")
    check(lan.address(route=no_route, names=lambda: []) is None, "no network at all: none")
    check(not lan.private("8.8.8.8") and not lan.private("junk") and lan.private("172.31.255.1") and
          not lan.private("172.32.0.1"), "private: 10/8, 172.16/12, 192.168/16 only")

    # ---- the firewall: read without asking; one prompt only when something is missing
    game = os.path.join(T, "game")
    progs = lan.programs(game)
    asked = []

    def runner(answers):
        def run(command, timeout=30):
            asked.append(command)
            if "Start-Process powershell.exe -Verb RunAs" in command:
                return answers.get("elevated", (0, ""))
            return answers.get("read", (0, ""))
        return run
    allow_all = "allow=" + "|".join(progs) + "\nblock=0"
    defender.runner = runner({"read": (0, allow_all)})
    asked.clear()
    check(lan.ensure(game, said.append) == "had" and not any("RunAs" in a for a in asked),
          "all three programs allowed, no block: no prompt")
    defender.runner = runner({"read": (0, "allow=\nblock=0"), "elevated": (0, "")})
    asked.clear()
    check(lan.ensure(game, said.append) == "done" and sum("RunAs" in a for a in asked) == 1, "none allowed: one prompt")
    defender.runner = runner({"read": (0, allow_all.replace("block=0", "block=2")), "elevated": (0, "")})
    check(lan.ensure(game, said.append) == "done" and "block 2" in said[-2], "Cancel's block rules: a prompt, said")
    defender.runner = runner({"read": (0, "allow=\nblock=0"), "elevated": (defender.DECLINED, "")})
    check(lan.ensure(game, said.append) == "declined" and "cannot join" in said[-1], "answered No: said, not stopped")
    defender.runner = runner({"read": (1, "Get-NetFirewallRule: denied")})
    check(lan.ensure(game, said.append) == "unknown" and "TCP 20002" in said[-1], "unreadable: the ports are named")
    defender.runner = runner({"read": (0, "garbage")})
    check(lan.state(game) is None, "an answer without allow= / block=: unreadable, not 'allowed'")

    def boom(command, timeout=30):
        raise RuntimeError("no PowerShell")
    defender.runner = boom
    check(lan.ensure(game, said.append) == "failed", "PowerShell missing: never raises")
    ps = lan.open_ps(os.path.join(T, "O'Brien game"))
    check(ps.count("New-NetFirewallRule") == 6 and "o''brien" in ps and "O'Brien" not in ps and "20002,20030,20031,20050,20060" in ps and
          "-LocalPort 20040" in ps and "Remove-NetFirewallRule" in ps, "the rules: 3 programs x TCP/UDP, quotes doubled")
    defender.runner = real_runner

    # ---- play.py: HOST from the panel and from the command line
    play.PANEL, play.RUNNING, play.HOSTING = (os.path.join(T, f) for f in ("panel.txt", "running.json", "hosting.txt"))
    calls = []
    real = {k: getattr(play, k) for k in ("host", "play", "play_online", "setup_state", "running_info")}
    play.host = lambda debug: calls.append("host") or 0
    with open(play.PANEL, "w") as f:
        f.write("play_on=host\nserver=1.2.3.4\n")
    check(play.main([]) == 0 and calls == ["host"], "a plain start with HOST chosen: host()")
    calls.clear()
    check(play.main(["host"]) == 0 and calls == ["host"], "PLAY.exe host: host()")
    play.host = real["host"]

    play.setup_state = lambda: (game, os.path.join(T, "seat1"))
    play.play = lambda debug, mode="local", *a, **k: calls.append(("play", mode)) or 0
    play.play_online = lambda debug, ip, seat_no=None, dream=False: calls.append(("online", ip, dream,
                                                                                  open(play.HOSTING).read())) or 0
    play.running_info = lambda: {}
    real_addr, real_ensure = lan.address, lan.ensure
    lan.ensure = lambda g, say: calls.append("firewall") or "had"
    lan.address = lambda: "192.168.1.10"
    from helpers import internet
    real_check = internet.check
    internet.check = lambda ip, say: calls.append(("internet", ip)) or ("open", "93.40.1.2", "friends can join")
    real_keep = play.keep_router
    play.keep_router = lambda ip: calls.append(("keep", ip))
    calls.clear()
    check(play.host(False) == 0 and calls == ["firewall", ("play", "server"),
                                              ("online", "192.168.1.10", True, "192.168.1.10\nchecking\n\n\n"),
                                              ("internet", "192.168.1.10"), ("keep", "192.168.1.10")] and
          open(play.HOSTING).read() == "192.168.1.10\nopen\n93.40.1.2\nfriends can join\n",
          "HOST: the firewall, the server, this PC as DREAM TEAM at its own address first (hosting.txt: 'checking'), "
          "then the internet's check (its status, address and words) and the router kept")
    real_online = play.play_online
    play.play_online = lambda debug, ip, seat_no=None, dream=False: (os.remove(play.HOSTING), 0)[1]
    calls.clear()
    play.host(False)
    check(("internet", "192.168.1.10") not in calls, "a fall back to playing alone (hosting.txt gone): nothing checked")
    play.play_online = real_online
    play.running_info = lambda: {"mode": "server"}
    real_gp = play.K.game_processes
    play.K.game_processes = lambda g: [(7, 1, "control_Release.exe")]
    calls.clear()
    play.host(False)
    check(("play", "server") not in calls, "a server already running here: not started twice")
    play.K.game_processes = real_gp
    play.running_info = lambda: {}
    os.remove(play.HOSTING)
    play.play = lambda debug, mode="local", *a, **k: calls.append(("play", mode)) or (3 if mode == "server" else 0)
    calls.clear()
    check(play.host(False) == 3 and not os.path.exists(play.HOSTING) and not any(c[0] == "online" for c in calls
                                                                                 if isinstance(c, tuple)),
          "the server would not start: stop there, no address written")
    lan.address = lambda: None
    calls.clear()
    check(play.host(False) == 0 and calls == [("play", "local")], "no home network: this PC alone, nothing asked")

    # PLAY.exe server (2026-12-01): the server, then the firewall and the internet's check - the firewall never on a
    # keeper's restart (nobody may be there to answer), nothing at all under Wine; a server that did not start: neither
    lan.address = lambda: "192.168.1.10"
    play.play = lambda debug, mode="local", *a, **k: calls.append(("play", mode)) or 0
    real_wine, real_logs = internet.under_wine, play.K.LOGS
    play.K.LOGS = T
    internet.under_wine = lambda: False
    calls.clear()
    check(play.main(["server"]) == 0 and calls == [("play", "server"), "firewall", ("internet", "192.168.1.10"),
                                                   ("keep", "192.168.1.10")] and
          open(os.path.join(T, "internet.txt")).read().startswith("open 93.40.1.2"),
          "PLAY.exe server: the server, the firewall, the internet's check (data\\logs\\internet.txt), the router kept")
    os.environ["WCCF_KEEPER"] = "1"
    calls.clear()
    play.main(["server"])
    check(calls == [("play", "server"), ("internet", "192.168.1.10"), ("keep", "192.168.1.10")],
          "the keeper's restart: no firewall question")
    del os.environ["WCCF_KEEPER"]
    internet.under_wine = lambda: True
    calls.clear()
    play.main(["server"])
    check(calls == [("play", "server")], "under Wine (the Linux servers): the server only")
    internet.under_wine = lambda: False
    play.play = lambda debug, mode="local", *a, **k: calls.append(("play", mode)) or 1
    calls.clear()
    check(play.main(["server"]) == 1 and calls == [("play", "server")], "a server that did not start: nothing else")
    internet.under_wine, internet.check, play.K.LOGS, play.keep_router = real_wine, real_check, real_logs, real_keep
    lan.address, lan.ensure = real_addr, real_ensure
    for k, v in real.items():
        setattr(play, k, v)

    # ---- closing the game: a HOST run's server stops with it; a cabinet beside "PLAY.exe server" leaves it running
    stops = []
    stub = {"running_info": lambda: {"mode": "remote", "server": "192.168.1.10"}, "running_roles": lambda: {},
            "window_launchers": lambda roles: {1: "run_seat1.txt"}, "live_roles": lambda info: [],
            "projector_only": lambda l, a: False, "crashed_logs": lambda l, a, r: None,
            "went_wrong": lambda logs: None, "gone_logs": lambda l, a: {},
            "stop": lambda force, check=False, keep_server=False: stops.append(keep_server) or 0,
            "report_bad_run": lambda *a: None, "logs_saved_after": lambda *a: None}
    saved = {k: getattr(play, k) for k in stub}
    for k, v in stub.items():
        setattr(play, k, v)
    play.K.game_processes = lambda g: [(7, 1, "control_Release.exe")]
    with open(play.HOSTING, "w") as f:
        f.write("192.168.1.10\n")
    play._ended(game)
    os.remove(play.HOSTING)
    play._ended(game)
    check(stops == [False, True], "closing: a HOST run stops its server; beside 'PLAY.exe server' it keeps running")
    for k, v in saved.items():
        setattr(play, k, v)
    play.K.game_processes = real_gp

    # a full stop forgets HOST's address; a stop that keeps the server does too only when it ends the whole run
    real_kp = play.kit_pythons
    play.kit_pythons = lambda: []
    play.K.game_processes = lambda g: []
    for f in (play.HOSTING, play.RUNNING):
        with open(f, "w") as fh:
            fh.write("{}")
    os.environ["WCCF_KEEPER"] = "1"                       # the keeper's file is not this test's
    from helpers import internet
    real_state, internet.STATE = internet.STATE, os.path.join(T, "router_ports.json")   # nor the router's record
    play._stop(game, None, None, False, False)
    internet.STATE = real_state
    check(not os.path.exists(play.HOSTING) and not os.path.exists(play.RUNNING), "a full stop: hosting.txt gone too")
    play.kit_pythons, play.K.game_processes = real_kp, real_gp
    del os.environ["WCCF_KEEPER"]

    # ---- the leftover box (#100, Kit 9.5's review): never offered over a server other players use; never for the
    # keeper; no answer within its time = No
    saved = {k: getattr(play, k) for k in ("setup_state", "kit_pythons", "running_roles", "running_info", "end_leftover",
                                           "say")}
    boxes = []
    play.setup_state = lambda: (game, os.path.join(T, "seat1"))
    play.kit_pythons = lambda: []
    play.running_roles = lambda: {}
    play.end_leftover = lambda busy, keep: boxes.append(keep) or False
    play.say = lambda m: said.append(m)
    play.K.game_processes = lambda g: [(7, 1, "control_Release.exe", os.path.join(game, "control_Release.exe"))]
    play.running_info = lambda: {"mode": "server"}
    check(play.play(False, "local") == 3 and not boxes and "left alone" in said[-1],
          "THIS PC over a 'PLAY.exe server' server: refused, no box, the server untouched")
    play.running_info = lambda: {"mode": "remote"}
    with open(play.HOSTING, "w") as f:
        f.write("192.168.1.10\n")
    check(play.play(False, "server") == 3 and not boxes, "a second server start over a HOST run: refused, no box")
    os.remove(play.HOSTING)
    play.running_info = lambda: {"mode": "local"}
    check(play.play(False, "local") == 3 and boxes == [False], "a THIS PC run left over: the box is offered")
    for k, v in saved.items():
        setattr(play, k, v)
    play.K.game_processes = real_gp
    os.environ["WCCF_KEEPER"] = "1"
    real_run = play.subprocess.run
    play.subprocess.run = lambda *a, **k: boxes.append("shown")
    check(play.ask_player("x") is False and "shown" not in boxes, "the keeper's start: no box, No")
    del os.environ["WCCF_KEEPER"]

    def slow(*a, **k):
        assert k.get("timeout") == play.ASK_WAIT
        raise play.subprocess.TimeoutExpired("powershell", k["timeout"])
    play.subprocess.run = slow
    check(play.ask_player("x") is False, "no answer within ASK_WAIT: No")
    play.subprocess.run = real_run

    # ---- USE on a backup
    save = os.path.join(T, "save")
    backups = os.path.join(save, "backup")
    os.makedirs(backups)
    slot = os.path.join(save, "seat1_club.bin")
    old = os.path.join(backups, "seat1_club.bin.20261111-102200.bak")
    card(slot, 50)
    card(old, 10)
    card(os.path.join(backups, "seat1_club.new.bin.20261201-000000.bak"), 30)     # a transfer card's: not this card's
    now = read(slot)
    done, what = W.restore("seat1_club.bin.20261111-102200.bak", slot=slot, folder=backups)
    mine = sorted(f for f in os.listdir(backups) if f.startswith("seat1_club.bin."))
    check(done and read(slot) == read(old) and len(mine) == 2 and any(read(os.path.join(backups, f)) == now
                                                                       for f in mine),
          "USE: the backup in the slot, the card it replaced kept as a backup (%s)" % what)
    before = read(slot)
    for bad in ("..\\seat1_club.bin.x.bak", "seat1_club.new.bin.20261201-000000.bak", "seat1_club.bin.x.txt",
                "seat1_club.bin.20990101-000000.bak", ""):
        done, what = W.restore(bad, slot=slot, folder=backups)
        check(not done and read(slot) == before, "a bad request leaves the slot alone: %r (%s)" % (bad, what))
    with open(os.path.join(backups, "seat1_club.bin.20200101-000000.bak"), "wb") as f:
        f.write(b"junk")
    done, _what = W.restore("seat1_club.bin.20200101-000000.bak", slot=slot, folder=backups)
    check(not done and read(slot) == before, "an unreadable backup: refused")
    os.remove(slot)                                       # a slot with no card: the backup still goes in
    done, _what = W.restore("seat1_club.bin.20261111-102200.bak", slot=slot, folder=backups)
    check(done and read(slot) == read(old), "an empty slot: the backup goes in")

    # the start does it once, then takes the line out; the club view lists only this card's backups
    with open(play.PANEL, "w") as f:
        f.write("play_on=this_pc\ncard_restore=seat1_club.bin.nope.bak\n")
    play.say = lambda m: said.append(m)
    play.apply_card_request()
    check("card_restore" not in open(play.PANEL).read() and "not there" in said[-1], "the request: said, taken out")
    lines = [ln for ln in V.build(card=slot, catalogue=os.path.join(T, "none.tsv"), backups=backups,
                                  running=play.RUNNING, cards=os.path.join(save, "cards")) if ln.startswith("backup|")]
    check(lines and all("|seat1_club.bin." in ln and ln.count("|") == 3 for ln in lines),
          "the view: backup|WHEN|FILE|CLUB, this card's own only (%s)" % lines[:2])
finally:
    defender.runner = real_runner
    shutil.rmtree(T, ignore_errors=True)

print("host: %d checks, %d failed" % (n, len(fails)))
sys.exit(1 if fails else 0)
