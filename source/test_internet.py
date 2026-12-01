# -*- coding: utf-8 -*-
"""test_internet.py - helpers\\internet.py (a server hosted at home, reachable from the internet; 2026-12-01) against
stand-ins on 127.0.0.1, no router and no internet: a UPnP router (SSDP answer, device description, SOAP), a NAT-PMP
router, and verdict()'s every answer (open, closed with no router, partly, refused, forwarded but closed, CGNAT three
ways, not checked, the server not up).  check.ps1 runs it.
    python source\\test_internet.py"""
import http.server
import json
import os
import re
import socket
import socketserver
import struct
import sys
import tempfile
import threading

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(KIT, "code"))
from helpers import internet  # noqa: E402

fails, checks = [], 0


def check(cond, what):
    global checks
    checks += 1
    if not cond:
        fails.append(what)
        print("FAILED: " + what)


WANT = [("TCP", 20002), ("TCP", 20030), ("TCP", 20031), ("TCP", 20050), ("TCP", 20060), ("UDP", 20040)]

# ---- verdict(): what the host is told -------------------------------------------------------------------------------
ALL = {"address": "93.40.1.2", "tcp": {str(p): True for _, p in WANT[:5]}, "udp": {"20040": True}}
NONE = {"address": "93.40.1.2", "tcp": {str(p): False for _, p in WANT[:5]}, "udp": {"20040": False}}
st, addr, text = internet.verdict(WANT, ALL)
check(st == "open" and addr == "93.40.1.2" and "93.40.1.2" in text, "every port reached: open, with the address")
st, _, text = internet.verdict(WANT, NONE, None, "192.168.1.20")
check(st == "closed" and "UPnP is off" in text and "192.168.1.20" in text and "UDP 20040" in text and "TCP 20002" in text,
      "nothing reached, no router that forwards: what to forward, to which PC - " + text)
half = json.loads(json.dumps(ALL))
half["udp"]["20040"] = False
st, _, text = internet.verdict(WANT, half, None, "192.168.1.20")
check(st == "partly" and "UDP 20040" in text and "TCP 20002" not in text, "only the closed one named: " + text)
st, _, text = internet.verdict(WANT, NONE, ("upnp", "93.40.1.2", [], "the router refused AddPortMapping (UPnP error 718)",
                                            {}))
check(st == "closed" and "refused" in text and "718" in text, "the router refused: its reason")
st, _, text = internet.verdict(WANT, NONE, ("upnp", "93.40.1.2", [["TCP", 20002]], None, {}))
check(st == "closed" and "still closed" in text and "restart the router" in text, "forwarded but still closed: said so")
# SETTINGS shows the text on one line (2026-12-01: a longer one was cut off mid-port on the test kit): each answer, at
# its longest - all 6 ports, the longest addresses - fits
L = "223.255.255.255"                     # 15 characters and public (255.255.255.255 counts as private: CGNAT)
cases = [(None, "closed"), (("upnp", L, [], "the router refused AddPortMapping (UPnP error 718)", {}), "closed"),
         (("upnp", L, [["TCP", 20002]], None, {}), "closed"), (("upnp", "100.127.255.255", [], None, {}), "cgnat"),
         (("upnp", "192.168.100.100", [], None, {}), "doublenat")]
got = [internet.verdict(WANT, dict(NONE, address=L), r, L) for r, _ in cases]
check([g[0] for g in got] == [want for _, want in cases], "each long case took its own branch: %s" % [g[0] for g in got])
worst = [g[2] for g in got]
worst.append(internet.verdict(WANT, {"address": L, "error": "x" * 400})[2])
worst.append(internet.verdict(WANT, dict(ALL, address=L))[2])
check(all(len(t) <= internet.TEXT_MAX for t in worst), "every answer fits SETTINGS' line: %s" % [len(t) for t in worst])
check(internet.port_list(WANT) == "TCP 20002, 20030, 20031, 20050, 20060 and UDP 20040" and
      internet.port_list(WANT[5:]) == "UDP 20040", "the ports grouped as a router's settings ask for them")
for ext, why in (("100.72.3.4", "a CGNAT address"), ("80.1.1.1", "not the address the internet sees")):
    st, _, text = internet.verdict(WANT, NONE, ("upnp", ext, [["TCP", 20002]], None, {}))
    check(st == "cgnat" and "provider" in text and ext in text, "CGNAT (%s): the provider named" % why)
st, _, text = internet.verdict(WANT, NONE, ("upnp", "192.168.0.2", [["TCP", 20002]], None, {}))
check(st == "doublenat" and "provider's box" in text and "192.168.0.2" in text,
      "a router behind the provider's box (a private address): double NAT, fixable at home - not CGNAT")
st, _, text = internet.verdict(WANT, NONE, ("upnp", "0.0.0.0", [], "x", {}), "192.168.1.20")
check(st == "closed" and "0.0.0.0" not in text, "0.0.0.0 (the router reports no address): not taken for CGNAT")
st, addr, _ = internet.verdict(WANT, {"address": "2a01:4f8::1", "error": "not an IPv4 address"})
check(st == "unknown" and addr == "", "an IPv6 answer: no address handed on (SETTINGS' line holds IPv4 only)")
check(internet.verdict(WANT, {"address": "93.40.1.2", "error": "too many checks"})[0] == "unknown",
      "the check refused: unknown, never open")
check(internet.verdict([], ALL)[0] == "unknown", "no port listening (the server not up): never open")
check(internet.verdict(WANT[:4] + WANT[5:], dict(ALL, tcp=dict(ALL["tcp"], **{"20060": False})))[0] == "open",
      "a server without its own card bank: 20060 is not asked for")
check(internet.ports({20002, 20030, 20031, 20050}) == WANT[:4] + WANT[5:] and internet.ports(set()) == [],
      "ports(): only what listens, UDP only with the server up")

# ---- a UPnP router on 127.0.0.1 ------------------------------------------------------------------------------------
SERVICE = "urn:schemas-upnp-org:service:WANIPConnection:1"
router = {"maps": {}, "calls": [], "only_permanent": False, "taken": set(), "ext": "93.40.1.2"}


class IGD(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        xml = ('<?xml version="1.0"?><root><device><deviceList><device><serviceList><service><serviceType>%s'
               '</serviceType><controlURL>/ctl/IPConn</controlURL></service></serviceList></device></deviceList>'
               '</device></root>' % SERVICE)
        self.send_response(200)
        self.end_headers()
        self.wfile.write(xml.encode())

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"])).decode()
        action = self.headers["SOAPAction"].strip('"').split("#")[1]
        a = dict(re.findall(r"<(New\w+)>([^<]*)</", body))
        router["calls"].append((action, a))
        err, out = None, ""
        if action == "GetExternalIPAddress":
            out = "<NewExternalIPAddress>%s</NewExternalIPAddress>" % router["ext"]
        elif action == "AddPortMapping":
            key = (a["NewProtocol"], int(a["NewExternalPort"]))
            if key in router["taken"]:
                err = 718
            elif router["only_permanent"] and a["NewLeaseDuration"] != "0":
                err = 725
            else:
                router["maps"][key] = (a["NewInternalClient"], a["NewLeaseDuration"], a["NewPortMappingDescription"])
        elif action == "DeletePortMapping":
            router["maps"].pop((a["NewProtocol"], int(a["NewExternalPort"])), None)
        if err:
            self.send_response(500)
            self.end_headers()
            self.wfile.write(("<s:Envelope><s:Body><s:Fault><detail><UPnPError><errorCode>%d</errorCode></UPnPError>"
                              "</detail></s:Fault></s:Body></s:Envelope>" % err).encode())
            return
        self.send_response(200)
        self.end_headers()
        self.wfile.write(("<s:Envelope><s:Body><u:%sResponse>%s</u:%sResponse></s:Body></s:Envelope>"
                          % (action, out, action)).encode())


web = socketserver.ThreadingTCPServer(("127.0.0.1", 0), IGD)
threading.Thread(target=web.serve_forever, daemon=True).start()
ssdp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
ssdp.bind(("127.0.0.1", 0))


def answer_ssdp():
    while True:
        try:
            data, peer = ssdp.recvfrom(2048)
        except OSError:
            return
        if b"M-SEARCH" in data and b"InternetGatewayDevice" in data:
            ssdp.sendto(("HTTP/1.1 200 OK\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\nLOCATION: "
                         "http://127.0.0.1:%d/desc.xml\r\n\r\n" % web.server_address[1]).encode(), peer)


threading.Thread(target=answer_ssdp, daemon=True).start()
SS = ("127.0.0.1", ssdp.getsockname()[1])

check(internet.find_igd("127.0.0.1", 1.0, SS) == ("http://127.0.0.1:%d/ctl/IPConn" % web.server_address[1], SERVICE),
      "SSDP answer -> description -> the control URL of WANIPConnection")
got = internet.upnp_open("127.0.0.1", WANT, 1.0, SS)
check(got[0] == "upnp" and got[1] == "93.40.1.2" and got[2] == [list(w) for w in WANT] and got[3] is None,
      "UPnP: the router's address read, all 6 ports forwarded")
check(all(v == ("127.0.0.1", str(internet.LEASE), internet.NAME) for v in router["maps"].values()),
      "each to this PC, a day's lease, named for the kit")
router["maps"].clear()
router["only_permanent"] = True
got = internet.upnp_open("127.0.0.1", WANT[:1], 1.0, SS)
check(got[2] == [["TCP", 20002]] and router["maps"][("TCP", 20002)][1] == "0",
      "a router that takes only leases without end (725): asked again with 0")
router["only_permanent"] = False
router["taken"] = {("TCP", 20030)}
got = internet.upnp_open("127.0.0.1", WANT[:2], 1.0, SS)
check(got[2] == [["TCP", 20002]] and "718" in (got[3] or ""), "a port forwarded to another PC (718): the rest done, "
      "the refusal kept")
router["taken"] = set()

# close(): the state file -> DeletePortMapping for each, the file gone
tmp = tempfile.mkdtemp(prefix="wccf-internet-")
internet.STATE = os.path.join(tmp, "router_ports.json")
router["maps"].clear()
said = []
internet.under_wine = lambda: False
internet.reach = lambda: dict(ALL)
real_upnp = internet.upnp_open
internet.upnp_open = lambda ip, wanted: real_upnp(ip, wanted, 1.0, SS)
status, public, text = internet.check("127.0.0.1", said.append, {20002, 20030, 20031, 20050, 20060})
check(status == "open" and public == "93.40.1.2" and len(router["maps"]) == 6 and os.path.isfile(internet.STATE) and
      said and said[0].startswith("  internet: friends on the internet can join"), "check(): forwarded, checked, said")
internet.close()
check(not router["maps"] and not os.path.exists(internet.STATE), "close(): every port taken back, the record gone")
internet.close()
check(True, "close() twice: nothing to do, no error")
internet.upnp_open = lambda ip, wanted: (_ for _ in ()).throw(RuntimeError("a broken router"))
said.clear()
check(internet.check("127.0.0.1", said.append, {20002})[0] == "unknown" and "not checked" in said[0],
      "anything going wrong: said, never raised")
internet.upnp_open = real_upnp
internet.under_wine = lambda: True
check(internet.check("127.0.0.1", said.append)[0] == "skipped", "under Wine: nothing done")

# ---- a NAT-PMP router on 127.0.0.1 ---------------------------------------------------------------------------------
pmp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
pmp.bind(("127.0.0.1", 0))
pmp_maps = {}


def answer_pmp():
    while True:
        try:
            d, peer = pmp.recvfrom(64)
        except OSError:
            return
        if d[1] == 0:
            pmp.sendto(struct.pack("!BBHI", 0, 128, 0, 1) + socket.inet_aton("93.40.1.2"), peer)
        else:
            _, op, _, inner, ext, life = struct.unpack("!BBHHHI", d[:12])
            if life:
                pmp_maps[(op, ext)] = inner
            else:
                pmp_maps.pop((op, inner), None)
            pmp.sendto(struct.pack("!BBHIHHI", 0, 128 + op, 0, 1, inner, ext, life), peer)


threading.Thread(target=answer_pmp, daemon=True).start()
got = internet.natpmp_open("127.0.0.1", WANT, port=pmp.getsockname()[1], wait=1.0)
check(got[0] == "natpmp" and got[1] == "93.40.1.2" and len(got[2]) == 6 and len(pmp_maps) == 6,
      "NAT-PMP: the address read, all 6 forwarded (TCP and UDP)")
check(internet.natpmp_open("127.0.0.1", WANT, port=1, wait=0.3) is None, "no NAT-PMP router: None, quickly")
with open(internet.STATE, "w", encoding="utf-8") as f:
    json.dump(dict({"how": got[0], "ports": got[2]}, **got[4]), f)
internet.close()
check(not pmp_maps and not os.path.exists(internet.STATE), "close() with NAT-PMP: every port taken back")

# a NAT-PMP router that gives one port another outside number: not usable, but recorded - close() takes it back too
odd = {"on": True}
real_pmp = internet.natpmp


def other_port(gw, payload, wait=1.0, port=5351):
    r = real_pmp(gw, payload, wait, port)
    if odd["on"] and r and len(r) >= 16 and payload[1] == 1:          # the UDP one comes back on 30040
        r = r[:10] + struct.pack("!H", 30040) + r[12:]
    return r


internet.natpmp = other_port
got = internet.natpmp_open("127.0.0.1", WANT, port=pmp.getsockname()[1], wait=1.0)
check(["UDP", 20040] not in got[2] and ["UDP", 20040] in got[4]["taken"] and "UDP 20040" in (got[3] or ""),
      "a port given another outside number: not counted as forwarded, kept for close()")
odd["on"] = False
internet.natpmp = real_pmp
internet.record(got)
internet.close()
check(not pmp_maps, "close(): that one taken back as well")

# close() with a router that is gone (this PC on another network): given up at once, not once per port
import time  # noqa: E402
with open(internet.STATE, "w", encoding="utf-8") as f:
    json.dump({"how": "upnp", "control": "http://127.0.0.1:9/ctl", "service": SERVICE,
               "ports": [list(w) for w in WANT]}, f)
t0 = time.time()
internet.close()
check(time.time() - t0 < 3 and not os.path.exists(internet.STATE), "a router gone: close() gives up at once (%.1f s)"
      % (time.time() - t0))

# keep(): the router asked again on its own, while the server listens; it stops once the server is gone
internet.RENEW = 0.05
asked = []
internet.upnp_open = lambda ip, wanted: asked.append(len(wanted)) or ("upnp", None, [list(wanted[0])], None,
                                                                         {"control": "c", "service": "s"})
listening = {"n": 3}
internet.ports = lambda listening_=None: WANT if (listening.update(n=listening["n"] - 1) or listening["n"] > 0) else []
internet.keep("127.0.0.1", 5)
check(asked == [6, 6] and os.path.isfile(internet.STATE), "keep(): asked again while the server listens, then stopped")
os.remove(internet.STATE)
internet.upnp_open = real_upnp

print("internet: %d of %d checks passed" % (checks - len(fails), checks))
web.shutdown()
sys.exit(1 if fails else 0)
