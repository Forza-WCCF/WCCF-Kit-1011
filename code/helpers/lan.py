# -*- coding: utf-8 -*-
r"""lan.py - hosting a game for the other PCs on this network (SETTINGS > PLAY ON > HOST, or PLAY.exe host; 2026-11-29).

A player asked for "a LAN game, two PCs": the kit could do it, but only through commands in the README, and the first
try ended in "Satellite ID error" (the main PC played THIS PC, which runs no seat desk, so the second PC took seat 1
and the projector a second time).  HOST makes the main PC the server AND a player, and this file does the two things
that needs from Windows:
  address()      this PC's address on the home network (what the other PC types), or None
  ensure(game)   Windows Firewall lets the other PCs in: allow rules for the three programs that listen (the server
                 control_Release.exe, and the kit's python.exe / pythonw.exe: seat desk, relays, log inbox, card bank),
                 on the kit's ports only.  A rule for the program also keeps Windows from asking "allow access?" - and
                 the block rules Windows made when someone answered Cancel to that question (a block beats any allow)
                 are taken out.  One Windows "make changes?" prompt, the first time only (defender.py's way).
The router plays no part on one network: port forwarding is only for players coming in over the internet.
    python code\helpers\lan.py GAME       the address, and whether the firewall lets the other PCs in
"""
import ipaddress
import os
import socket
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # code\, when run on its own
import kit_common as K  # noqa: E402
from helpers import defender  # noqa: E402

TCP = (20002, 20030, 20031, 20050, 20060)    # server, seat desk, projector relay, log inbox, card bank (README ONLINE)
UDP = (20040,)                               # the match relay
RULE = "WCCF 2010-11 kit - host"             # every rule this file makes carries this name


def private(ip):
    """an address of a home or office network (10.x, 172.16-31.x, 192.168.x) - not a VPN's, not 169.254 (no network)"""
    try:
        a = ipaddress.IPv4Address(ip)
    except ValueError:
        return False
    return any(a in ipaddress.IPv4Network(n) for n in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16"))


def address(route=None, names=None):
    """this PC's address on its network: the one Windows sends from on its way out (no packet is sent - a UDP
    "connect" only picks the route), else the first private address of this PC's name; None when it has none.
    route / names: the tests' stand-ins"""
    def by_route():
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            s.connect(("10.255.255.255", 1))
            return s.getsockname()[0]
        finally:
            s.close()

    def by_name():
        return [i[4][0] for i in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)]
    try:
        ip = (route or by_route)()
        if private(ip):
            return ip
    except OSError:
        pass
    try:
        return next((ip for ip in (names or by_name)() if private(ip)), None)
    except OSError:
        return None


def programs(game):
    """the three programs that listen for the other PCs, lower case (as the firewall's rules are compared)"""
    return [os.path.normcase(os.path.abspath(p)).lower() for p in
            (os.path.join(game, "control_Release.exe"), os.path.join(K.KIT, "python", "python.exe"),
             os.path.join(K.KIT, "python", "pythonw.exe"))]


def ps_list(items):
    return "@(%s)" % ",".join("'%s'" % p.replace("'", "''") for p in items)


def blocks_ps(progs):
    """PowerShell: the enabled inbound block rules for these programs"""
    return ("(Get-NetFirewallApplicationFilter -ErrorAction SilentlyContinue | Where-Object { $_.Program -and "
            "(%s -contains $_.Program.ToLower()) } | Get-NetFirewallRule -ErrorAction SilentlyContinue | "
            "Where-Object { $_.Direction -eq 'Inbound' -and $_.Action -eq 'Block' -and $_.Enabled -eq 'True' })"
            % ps_list(progs))


def state(game):
    """(the programs our allow rules cover, the number of block rules in the way); None when it cannot be read"""
    progs = programs(game)
    code, out = defender.runner(
        "$r = @(Get-NetFirewallRule -DisplayName '%s*' -ErrorAction SilentlyContinue | Where-Object { $_.Enabled -eq "
        "'True' -and $_.Action -eq 'Allow' -and $_.Direction -eq 'Inbound' }); "
        "'allow=' + ((@($r | Get-NetFirewallApplicationFilter | ForEach-Object { $_.Program.ToLower() }) | "
        "Sort-Object -Unique) -join '|'); 'block=' + @%s.Count" % (RULE, blocks_ps(progs)), 60)
    if code != 0:
        return None
    got = dict(ln.partition("=")[::2] for ln in out.splitlines() if "=" in ln)
    if "allow" not in got or not got.get("block", "").strip().isdigit():
        return None
    return set(p for p in got["allow"].split("|") if p), int(got["block"])


def open_ps(game):
    """PowerShell, run as administrator: our old rules out, the blocks for our programs out, a rule per program in"""
    progs = programs(game)
    lines = ["Get-NetFirewallRule -DisplayName '%s*' -ErrorAction SilentlyContinue | Remove-NetFirewallRule" % RULE,
             "%s | Remove-NetFirewallRule" % blocks_ps(progs)]
    for p in progs:
        for proto, ports in (("TCP", TCP), ("UDP", UDP)):
            lines.append("New-NetFirewallRule -DisplayName '%s (%s)' -Direction Inbound -Action Allow -Profile Any "
                         "-Program '%s' -Protocol %s -LocalPort %s | Out-Null"
                         % (RULE, proto, p.replace("'", "''"), proto, ",".join(str(n) for n in ports)))
    return "; ".join(lines)


def ensure(game, say):
    """HOST's firewall step -> "had" / "done" / "declined" / "failed" / "unknown"; says one line.  Never raises: the
    host plays whatever the answer (the other PC then cannot join, and is told why)"""
    try:
        got = state(game)
        if got is None:
            say("  (could not read Windows Firewall here - if the other PC cannot join, let in TCP %s and UDP %s)"
                % (", ".join(map(str, TCP)), ", ".join(map(str, UDP))))
            return "unknown"
        allow, blocks = got
        if set(programs(game)) <= allow and not blocks:
            say("  firewall: the other PCs on this network can join (asked before)")
            return "had"
        say("  firewall: Windows asks once whether the kit may let the other PCs in - answer Yes%s"
            % (" (it was told to block %d of the kit's programs: HOST lets them in)" % blocks if blocks else ""))
        rc = defender.elevated(open_ps(game))
        if rc == 0:
            say("  firewall: done - the other PCs on this network can join")
            return "done"
        if rc == defender.DECLINED:
            say("  firewall: not changed (the question was answered No) - this PC plays, but the other PC cannot join; "
                "the next HOST start asks again")
            return "declined"
        say("  firewall: could not be changed (%s) - the other PC may not be able to join" % rc)
        return "failed"
    except Exception as ex:                    # never a reason not to start
        say("  firewall: not checked (%s)" % ex)
        return "failed"


if __name__ == "__main__":
    print("address:", address())
    if len(sys.argv) > 1:
        print("programs:", programs(sys.argv[1]))
        print("firewall:", state(sys.argv[1]))
