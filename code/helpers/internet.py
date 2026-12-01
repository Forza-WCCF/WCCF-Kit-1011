# -*- coding: utf-8 -*-
r"""internet.py - a server hosted at home, reachable from the internet (HOST and "PLAY.exe server"; 2026-12-01).

A player asked how to host a tournament for his friends over the internet and which ports to open; the owner: "make any
gaps go away for good".  The gaps were the router (forwarding by hand), the address (only the home one was shown), not
knowing whether friends could reach the server at all, and a line that can never host (CGNAT).  So, after the server is
up, check(lan_ip, say):
  1. asks the router to forward the kit's ports to this PC: UPnP (most home routers), else NAT-PMP / PCP; what it
     forwarded is kept in data\router_ports.json, and close() takes it back when this PC stops hosting
  2. asks wccf.online (wccfreach.php, source\website) which of the ports this PC's server listens on the internet
     reaches - it connects back to the asking address only, on the kit's ports only
  3. tells the host in one line, and returns it for SETTINGS (data\hosting.txt's second line): the internet address
     and "open"; or which ports are closed and what to forward by hand (the router took no request); or that the line
     has no public address of its own (CGNAT: the router's own internet address is a shared one, or not the one the
     internet sees) - then no forwarding can help, and the provider is the one to ask
Never raises and never holds a start up for long (a few seconds without a router that answers): hosting goes on, the
players at home can always join.  Under Wine (the Linux servers) there is no home router: nothing is done.
    python code\helpers\internet.py LAN_IP        the router, the gateway and the internet's view - nothing forwarded
"""
import ipaddress
import json
import os
import re
import socket
import struct
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # code\, when run on its own
import kit_common as K  # noqa: E402
from helpers import lan  # noqa: E402

REACH_URL = os.environ.get("WCCF_REACH_URL", "https://wccf.online/wccfreach.php")
STATE = os.path.join(K.DATA, "router_ports.json")       # what this PC asked its router to forward (close() undoes it)
NAME = "WCCF 2010-11 kit"                               # the port mappings' description, as the router lists them
LEASE = 86400                                           # a day: a PC that dies without close() frees them by itself
SSDP = ("239.255.255.250", 1900)
WAIT = 2.5                                              # seconds for a router's answer
IGD = ("urn:schemas-upnp-org:service:WANIPConnection:2", "urn:schemas-upnp-org:service:WANIPConnection:1",
       "urn:schemas-upnp-org:service:WANPPPConnection:1")
CGNAT = ipaddress.IPv4Network("100.64.0.0/10")          # RFC 6598, the providers' shared address space


def under_wine():
    try:
        import winreg
        winreg.CloseKey(winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Wine"))
        return True
    except OSError:
        return False


def ports(listening=None):
    """the kit's ports this PC's server listens on now: [("TCP", n)...] + [("UDP", 20040)] - 20060 only with the
    server's own card bank (a server whose accounts live on a website has none)"""
    tcp = listening if listening is not None else K.listening_ports()
    up = [("TCP", p) for p in lan.TCP if p in tcp]
    # the match relay (UDP) starts with the server; K.listening_ports() sees TCP only - so UDP counts once TCP does
    return up + [("UDP", p) for p in lan.UDP] if up else []


# ---- UPnP (Internet Gateway Device) ------------------------------------------------------------------------------
def soap(control, service, action, args=(), timeout=WAIT):
    """one UPnP action -> {name: value} of the answer; raises OSError (with the router's error code) on a refusal"""
    body = "".join("<%s>%s</%s>" % (k, v, k) for k, v in args)
    env = ('<?xml version="1.0"?><s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/" '
           's:encodingStyle="http://schemas.xmlsoap.org/soap/encoding/"><s:Body><u:%s xmlns:u="%s">%s</u:%s>'
           '</s:Body></s:Envelope>' % (action, service, body, action))
    req = urllib.request.Request(control, env.encode(), {"Content-Type": 'text/xml; charset="utf-8"',
                                                         "SOAPAction": '"%s#%s"' % (service, action)})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return dict(re.findall(r"<(?:\w+:)?(New\w+)>([^<]*)</", r.read().decode("utf-8", "replace")))
    except urllib.error.HTTPError as ex:
        text = ex.read().decode("utf-8", "replace")
        code = re.search(r"<errorCode>(\d+)</errorCode>", text)
        raise OSError("the router refused %s (UPnP error %s)" % (action, code.group(1) if code else ex.code))


def find_igd(lan_ip, wait=WAIT, ssdp=SSDP):
    """the router's UPnP control point for port forwarding: (control URL, service type), or None"""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.bind((lan_ip, 0))                              # from the home network's address: a PC with several (a VPN,
        s.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_IF, socket.inet_aton(lan_ip))   # WSL...) asks there
        s.settimeout(0.5)
        for st in ("urn:schemas-upnp-org:device:InternetGatewayDevice:2",
                   "urn:schemas-upnp-org:device:InternetGatewayDevice:1"):
            s.sendto(('M-SEARCH * HTTP/1.1\r\nHOST: %s:%d\r\nMAN: "ssdp:discover"\r\nMX: 2\r\nST: %s\r\n\r\n'
                      % (ssdp[0], ssdp[1], st)).encode(), ssdp)
        found, end = [], time.time() + wait
        while time.time() < end:
            try:
                data, _ = s.recvfrom(4096)
            except (socket.timeout, ConnectionResetError):      # Windows: an ICMP "unreachable" arrives as a reset
                continue
            m = re.search(r"(?im)^location:\s*(\S+)", data.decode("latin-1"))
            if m and m.group(1) not in found:
                found.append(m.group(1))
                end = min(end, time.time() + 0.3)        # a router answered: a moment for a second one, no more
    finally:
        s.close()
    for loc in found:
        try:
            with urllib.request.urlopen(loc, timeout=wait) as r:
                xml = r.read().decode("utf-8", "replace")
        except (OSError, ValueError):
            continue
        for service in IGD:
            m = re.search(r"<service>(?:(?!</service>).)*<serviceType>%s</serviceType>(?:(?!</service>).)*"
                          r"<controlURL>\s*([^<]+?)\s*</controlURL>" % re.escape(service), xml, re.S)
            if m:
                return urllib.parse.urljoin(loc, m.group(1)), service
    return None


def upnp_open(lan_ip, wanted, wait=WAIT, ssdp=SSDP):
    """-> ("upnp", the router's own internet address or None, [forwarded], error or None), or None: no UPnP router"""
    igd = find_igd(lan_ip, wait, ssdp)
    if not igd:
        return None
    control, service = igd
    try:
        ext = soap(control, service, "GetExternalIPAddress").get("NewExternalIPAddress") or None
    except OSError:
        ext = None
    done, err = [], None
    for proto, port in wanted:
        args = [("NewRemoteHost", ""), ("NewExternalPort", port), ("NewProtocol", proto), ("NewInternalPort", port),
                ("NewInternalClient", lan_ip), ("NewEnabled", 1), ("NewPortMappingDescription", NAME)]
        try:
            try:
                soap(control, service, "AddPortMapping", args + [("NewLeaseDuration", LEASE)])
            except OSError as ex:
                if "725" not in str(ex):                 # 725: this router takes only leases without an end
                    raise
                soap(control, service, "AddPortMapping", args + [("NewLeaseDuration", 0)])
            done.append([proto, port])
        except Exception as ex:                          # 718: the port is forwarded to another PC already; a
            err = str(ex)                                # router's broken answer (http.client) is not an OSError
    return "upnp", ext, done, err, {"control": control, "service": service}


def upnp_close(rec, wait=1.5):
    """each recorded forwarding taken back; a router that does not answer (this PC on another network now) is given
    up on at once, not once per port"""
    for proto, port in rec.get("ports", []):
        try:
            soap(rec["control"], rec["service"], "DeletePortMapping",
                 [("NewRemoteHost", ""), ("NewExternalPort", port), ("NewProtocol", proto)], wait)
        except (urllib.error.URLError, socket.timeout, KeyError):
            return                                       # no router there: nothing more to take back
        except Exception:
            pass                                         # this one refused (gone already): the next


# ---- NAT-PMP (RFC 6886; most PCP routers answer it too) -------------------------------------------------------------
def natpmp(gateway, payload, wait=WAIT, port=5351):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.settimeout(wait)
        s.sendto(payload, (gateway, port))
        return s.recvfrom(64)[0]
    except (socket.timeout, ConnectionResetError, OSError):
        return None
    finally:
        s.close()


def natpmp_open(gateway, wanted, lease=LEASE, wait=1.0, port=5351):
    """-> ("natpmp", external address or None, [forwarded], error or None, {...}), or None: no NAT-PMP router.
    [forwarded]: those on their own port (the only ones friends can use); {"taken": [...]} every one the router
    accepted, also on another port - what close() must take back"""
    got = natpmp(gateway, b"\x00\x00", wait, port)
    if not got or len(got) < 12 or got[1] != 128:
        return None
    ext = socket.inet_ntoa(got[8:12]) if struct.unpack("!H", got[2:4])[0] == 0 else None
    done, taken, err = [], [], None
    for proto, p in wanted:
        op = 2 if proto == "TCP" else 1
        r = natpmp(gateway, struct.pack("!BBHHHI", 0, op, 0, p, p, lease), wait, port)
        if r and len(r) >= 16 and r[1] == 128 + op and struct.unpack("!H", r[2:4])[0] == 0:
            taken.append([proto, p])
            if struct.unpack("!H", r[10:12])[0] == p:
                done.append([proto, p])
                continue
        err = "the router refused to forward %s %d (NAT-PMP)" % (proto, p)
    return "natpmp", ext, done, err, {"gateway": gateway, "port": port, "taken": taken}


def natpmp_close(rec):
    for proto, p in rec.get("ports", []):        # a mapping with no lifetime is taken back (RFC 6886 3.4)
        if natpmp(rec["gateway"], struct.pack("!BBHHHI", 0, 2 if proto == "TCP" else 1, 0, p, 0, 0), 1.0,
                  rec.get("port", 5351)) is None:
            return                               # no router answers there any more: nothing more to take back


def gateway():
    """the default gateway's address (Windows' route table), or None"""
    try:
        import subprocess
        out = subprocess.run(["route", "print", "-4", "0.0.0.0"], capture_output=True, text=True, timeout=10,
                             creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).stdout
        m = re.search(r"^\s*0\.0\.0\.0\s+0\.0\.0\.0\s+(\d+\.\d+\.\d+\.\d+)", out, re.M)
        return m.group(1) if m else None
    except (OSError, ValueError):
        return None


# ---- the check from the internet ------------------------------------------------------------------------------------
def reach(url=REACH_URL, timeout=25):
    """wccf.online's view: {"address": ..., "tcp": {...}, "udp": {...}} or {"error": ...}"""
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "WCCF-kit"})
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return json.loads(r.read().decode("utf-8"))
    except (OSError, ValueError) as ex:
        return {"error": "wccf.online could not check (%s)" % ex}


def verdict(wanted, seen, router=None, lan_ip="this PC"):
    """Pure: (status, address, text) for the host - status "open" / "closed" / "partly" / "cgnat" / "unknown".
    wanted: the ports this server listens on; seen: reach()'s answer; router: upnp/natpmp's result or None"""
    # every text fits SETTINGS' one line (TEXT_MAX; at the hint's size it holds about 140), so what to do is never cut
    # off - 2026-12-01 on the test kit, 134 characters at the old size were cut at 126
    addr = ipv4(seen.get("address"))             # only an IPv4 address goes on (the game plays IPv4; SETTINGS'
    ext = ipv4(router[1] if router else None)    # line holds one); 0.0.0.0 = the router reports none
    if not wanted:                               # nothing to reach: never "open" for a server that is not there
        return "unknown", addr, "the server is not listening yet - nothing to check"
    if "error" in seen and "tcp" not in seen:
        return "unknown", addr, ("not checked from the internet: %s" % seen["error"])[:TEXT_MAX]
    shut = [(proto, p) for proto, p in wanted if not seen.get(proto.lower(), {}).get(str(p))]
    if not shut:
        return "open", addr, "friends on the internet can join: DREAM TEAM (or ONLINE) with the address %s" % addr
    if ext and ipaddress.IPv4Address(ext).is_private and ipaddress.IPv4Address(ext) not in CGNAT:
        return "doublenat", addr, ("your router is behind another (its address %s): forward the ports on the "
                                   "provider's box too" % ext)
    if ext and (ipaddress.IPv4Address(ext) in CGNAT or (addr and ext != addr)):
        return "cgnat", addr, ("CGNAT (router %s, internet %s): no address of your own - ask your provider for a "
                               "public IP" % (ext, addr))
    listed = port_list(shut)
    if router and router[2]:
        how = "the router forwarded them, still closed: check Windows Firewall or restart the router"
    elif router:
        code = re.search(r"error (\d+)", router[3] or "")
        how = "the router refused%s: forward %s to %s" % (
            " (UPnP error %s)" % code.group(1) if code else "", listed, lan_ip)
    else:
        how = "UPnP is off on your router: forward %s to %s" % (listed, lan_ip)
    return ("partly" if len(shut) < len(wanted) else "closed"), addr, how


TEXT_MAX = 118                                  # SETTINGS draws at most 120 letters on a line (wccfpanel.c put_str)


def ipv4(a):
    """a usable IPv4 address as text, else "" (None, IPv6, 0.0.0.0, junk)"""
    try:
        return a if a and ipaddress.IPv4Address(a) != ipaddress.IPv4Address("0.0.0.0") else ""
    except ValueError:
        return ""


def port_list(ports_):
    """[("TCP", 20002), ("TCP", 20030), ("UDP", 20040)] -> "TCP 20002, 20030 and UDP 20040" """
    groups = [(proto, [str(p) for q, p in ports_ if q == proto]) for proto in ("TCP", "UDP")]
    return " and ".join("%s %s" % (proto, ", ".join(ps)) for proto, ps in groups if ps)


def check(lan_ip, say, listening=None):
    """HOST / "PLAY.exe server": the router asked, the internet's view, one line said -> (status, address, text).
    Never raises."""
    try:
        if under_wine():
            return "skipped", "", "no home router under Wine"
        wanted = ports(listening)
        router = upnp_open(lan_ip, wanted)
        if router is None:
            gw = gateway()
            router = natpmp_open(gw, wanted) if gw else None
        record(router)
        seen = reach()
        status, addr, text = verdict(wanted, seen, router, lan_ip)
        say("  internet: %s" % text)
        return status, addr, text
    except Exception as ex:                      # never a reason not to host: the players at home still join
        say("  internet: not checked (%s)" % ex)
        return "unknown", "", "not checked (%s)" % ex


def record(router):
    """what the router accepted, for close() (data\\router_ports.json): every port it took, also one it gave another
    outside port (NAT-PMP's "taken"), so none is left behind"""
    taken = (router[4].get("taken") or router[2]) if router else []
    if not taken:
        return
    rec = {"how": router[0], "ports": taken}
    rec.update({k: v for k, v in router[4].items() if k != "taken"})
    with open(STATE + ".tmp", "w", encoding="utf-8") as f:
        json.dump(rec, f)
    os.replace(STATE + ".tmp", STATE)


RENEW = 1800                                    # seconds: a day's lease, or a router that restarted and forgot


def keep(lan_ip, life):
    """for as long as this PC hosts (play.py starts it beside the server; "stop" ends it with the kit's other
    programs): every RENEW seconds the router is asked again for what it forwards - a lease runs out after a day, a
    router that restarts forgets - while the server still listens.  Never raises."""
    end = time.time() + life
    while time.time() < end:
        time.sleep(RENEW)
        try:
            wanted = ports()
            if not wanted:                       # the server is gone: stop's close() takes the rest back
                return
            try:
                with open(STATE, encoding="utf-8") as f:
                    rec = json.load(f)
            except (OSError, ValueError):
                rec = {}
            router = (natpmp_open(rec["gateway"], wanted, port=rec.get("port", 5351)) if rec.get("how") == "natpmp"
                      else upnp_open(lan_ip, wanted))
            record(router)
            print("%s renewed: %s" % (time.strftime("%Y-%m-%d %H:%M:%S"), router[2] if router else "no router"),
                  flush=True)
        except Exception as ex:
            print("%s not renewed (%s)" % (time.strftime("%Y-%m-%d %H:%M:%S"), ex), flush=True)


def close():
    """this PC stops hosting: the router's forwarding taken back (data\\router_ports.json).  Never raises."""
    try:
        with open(STATE, encoding="utf-8") as f:
            rec = json.load(f)
    except (OSError, ValueError):
        return
    try:
        (upnp_close if rec.get("how") == "upnp" else natpmp_close)(rec)
    except Exception:
        pass
    try:
        os.remove(STATE)
    except OSError:
        pass


if __name__ == "__main__" and sys.argv[1:2] == ["keep"]:          # play.py: python internet.py keep LAN_IP LIFE
    keep(sys.argv[2], float(sys.argv[3]))
elif __name__ == "__main__":
    ip = sys.argv[1] if len(sys.argv) > 1 else lan.address()
    w = ports()
    print("ports this server listens on:", w or "(none - is the server running?)")
    print("UPnP router:", find_igd(ip) if ip else "no home address")
    gw = gateway()
    print("gateway:", gw, "- NAT-PMP:", natpmp(gw, b"\x00\x00") if gw else None)
    print("the internet sees:", reach())
