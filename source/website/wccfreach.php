<?php
/* wccfreach.php - can the internet reach a server a player hosts? (wccf.online/wccfreach.php, the kit's
 * code\helpers\internet.py asks it after HOST or "PLAY.exe server" starts; 2026-12-01, the owner: "make any gaps go away
 * for good", after a player asked how to host a tournament and which ports to open).
 *
 * It answers only about the address that asks (REMOTE_ADDR - Caddy hands the visitor's own address to PHP, no header
 * is read), on the kit's own ports only, so it can never be used to probe anyone else:
 *   TCP 20002 (the game's server), 20030 (seat desk), 20031 (projector relay), 20050 (log inbox), 20060 (card bank):
 *   a connection is made and closed, nothing is sent;
 *   UDP 20040 (the match relay): its ping, "WRL1" "P" + 8 random bytes, answered by "WRL1" "Q" + the same 8 bytes
 *   (code\server\relay.py).
 * At most LIMIT checks per address in WINDOW seconds.  JSON: {"address": "...", "tcp": {"20002": true, ...},
 * "udp": {"20040": true}} - or {"address": "...", "error": "..."}.
 * Copied from the website at each change, never edited here (source\website\HANDOFF.md). */
const TCP_PORTS = [20002, 20030, 20031, 20050, 20060];
const UDP_PORT = 20040;
const LIMIT = 6;
const WINDOW = 600;
const WAIT = 3.0;

header('Content-Type: application/json');
header('Cache-Control: no-store');
$ip = $_SERVER['REMOTE_ADDR'] ?? '';
function answer(array $a): void { echo json_encode($a), "\n"; exit; }
if (!filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4)) {
    answer(['address' => $ip, 'error' => 'not an IPv4 address - the game plays over IPv4 only']);
}
if (!filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4 | FILTER_FLAG_NO_PRIV_RANGE | FILTER_FLAG_NO_RES_RANGE)) {
    answer(['address' => $ip, 'error' => 'a private address cannot be checked from the internet']);
}

// the per-address limit: one small file per address, its check times in it
$dir = sys_get_temp_dir() . '/wccfreach';
@mkdir($dir, 0700);
$file = $dir . '/' . hash('sha256', $ip);
$now = time();
$times = array_filter(array_map('intval', @file($file, FILE_IGNORE_NEW_LINES) ?: []), fn($t) => $t > $now - WINDOW);
if (count($times) >= LIMIT) {
    answer(['address' => $ip, 'error' => 'too many checks - try again in a few minutes']);
}
$times[] = $now;
@file_put_contents($file, implode("\n", $times) . "\n", LOCK_EX);

$tcp = [];
foreach (TCP_PORTS as $port) {
    $s = @stream_socket_client("tcp://$ip:$port", $errno, $errstr, WAIT);
    $tcp[(string)$port] = $s !== false;
    if ($s) {
        fclose($s);
    }
}

$udp = false;
$sock = @socket_create(AF_INET, SOCK_DGRAM, SOL_UDP);
if ($sock) {
    socket_set_option($sock, SOL_SOCKET, SO_RCVTIMEO, ['sec' => 1, 'usec' => 0]);
    $token = random_bytes(8);
    for ($try = 0; $try < 3 && !$udp; $try++) {
        @socket_sendto($sock, "WRL1P" . $token, 13, 0, $ip, UDP_PORT);
        $end = microtime(true) + 1.0;
        while (!$udp && microtime(true) < $end) {
            $buf = '';
            $from = '';
            $fport = 0;
            if (@socket_recvfrom($sock, $buf, 64, 0, $from, $fport) === false) {
                break;
            }
            $udp = $from === $ip && $buf === "WRL1Q" . $token;
        }
    }
    socket_close($sock);
}
answer(['address' => $ip, 'tcp' => $tcp, 'udp' => [(string)UDP_PORT => $udp]]);
