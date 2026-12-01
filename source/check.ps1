# check.ps1 - the kit's own checks that need no game (2026-10-08), after build.ps1; CI runs it too (kit.yml):
#   every script in code\ compiles with the kit's own Python (nothing written)
#   the key driver's self-test (hardware\keyboard.py --selftest: a scratch file, nothing live)
#   play.py's choice when a game window ends: a closed window or a cabinet's fatal crash stops the rest, another
#   crash does not (source\test_ended.py)
#   PLAY with a run still going asks Yes/No: Yes ends it as PLAY.exe stop does, No refuses; with stand-in processes, a
#   cabinet's fatal crash leaves nothing running and the box ends only that kit's programs (source\test_leftover_run.py)
#   the online projector that lost the server comes back, one the player closed does not (source\test_projector_keeper.py)
#   its restart, OPEN and CLOSE keep the card session's start and never end another process (test_projector_restart.py)
#   the club card editor's self-test (cards\edit.py --self-test: cards made in memory, no real card)
#   a missing club-card helper file never stops a start (source\test_card_fix.py: a scratch panel.txt)
#   the run before last zipped into data\logs\archive, the archive kept to its size (source\test_log_archive.py)
#   a transferred card is listed as such and never played again (source\test_wallet_transferred.py: scratch cards)
#   the club card's links reach the view the FORMATION board draws (source\test_club_links.py: a scratch card)
#   after a manager transfer the view is the new club's, not the used-up card's (source\test_club_view_transfer.py)
#   the seat desk never gives a seat that is in the game (source\test_seat_desk_game.py: a scratch control log, the
#   desk on 127.0.0.1:20932)
#   a connection with no address never stops the seat desk, projector relay or log inbox (test_accept_no_address.py:
#   a fake listening socket, no network)
#   setup's Windows Defender step: only the game's folders, with the player's Yes, undo puts them back
#   (test_defender.py: a stand-in answers for PowerShell, nothing is asked of Windows)
#   the projector relay: a fake control and fake projectors (source\test_projector_relay.py: 127.0.0.1:20960-1)
#   the projector box held off the game until a player is in (source\test_hold_projector.py: the desk on 127.0.0.1:20933-6,
#   the firewall rule written to a scratch file)
#   SEND LOGS: packed without the club card, names taken out, kept by the log inbox - which refuses junk, too big, not
#   a ZIP and too many (source\test_send_logs.py: a scratch kit, inboxes on 127.0.0.1:20952-20956)
#   this PC's facts in data\logs\system.txt: every key, no names or paths, never holding a start up
#   (source\test_system_facts.py: the collector run for real on this PC, scratch folders)
#   English in the game's pictures: added at the archive's end, taken back out byte for byte
#   (source\test_english_pictures.py: a scratch archive with one picture)
#   the Italian tables: each key once, the game's font, the kit's English codes (source\test_italian_tables.py)
#   a crash leaves a lean and a full memory snapshot (source\test_crash_dump.py: build\crashme.exe under the real
#   debugger.py, from a scratch folder)
#   SETTINGS > GRAPHICS' NEXT START rows reach the game's hook, valid values only (source\test_graphics_env.py)
#   the run log's graphics-card line never raises on a PC's ANSI code page (source\test_graphics_card_log.py)
#   the projector's window kept at the size it asked for on a smaller screen, its frame whole; a seat's left as Windows
#   made it (hook\test_winsize.c as client_Release.exe in a scratch folder, with programs\wccfk.dll)
#   the panel's money, relay, dealt-card, settings and TEXTURES self-tests (wccfpanel.dll loaded by source\build\fakegame.exe, in a
#   scratch folder; the relay test plays two seats through code\server\relay.py on 127.0.0.1:20941 - the C side and
#   the Python side of the match relay checked against each other)
#   the server link watch: a link lost while the game runs is written LOST, the player's own close is not
#   (source\test_link_close.py: fakegame.exe linked to a listener on 127.0.0.1:20002)
#   the projector window, resized: its picture composed at the new size (fakegame.exe as the projector)
#   a game folder reached through a junction or a short ~1 path, or at a drive root's child: PLAY still finds its
#   running programs (source\test_game_junction.py: a scratch folder, ping.exe on 127.0.0.1 as a match engine)
# The panel's frame-wait test (WCCFPANEL_LIMITERTEST) measures milliseconds and stays out: a busy machine fails it.
#
#   powershell -ExecutionPolicy Bypass -File source\check.ps1
$ErrorActionPreference = 'Stop'
$kit = Split-Path $PSScriptRoot -Parent
$py = Join-Path $kit 'python\python.exe'
$failed = @()

& $py -I -c "import pathlib, sys; [compile(p.read_bytes(), str(p), 'exec') for p in sorted(pathlib.Path(sys.argv[1]).rglob('*.py'))]; print('code: all compile (every folder)')" (Join-Path $kit 'code')
if ($LASTEXITCODE) { $failed += 'code compile' }

# the launchers run python\python.exe code\<script>: the kit's modules are found ONLY through python\python313._pth
# (2026-10-11: scripts\ was renamed to code\ but the _pth still said ..\scripts - every test here adds code\ to the
# path itself, so they all passed while a real PLAY.exe could not import kit_common).  Every file, every folder.
& $py -I (Join-Path $PSScriptRoot 'test_imports.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'every file in code\ imports through python313._pth, as the launchers run them' }

# a HANDOFF.md in every folder, naming every file in it - a file added or renamed without its line fails here
& $py -I (Join-Path $PSScriptRoot 'test_handoffs.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'every folder has a HANDOFF.md that names every file in it' }

# the key driver's live file is where play.py's stop guard reads the card state, and the I/O board's outputs file is
# beside it (hardware\io_board.py derives it): if they ever disagree, the stop guard reads "card out" with a card in
& $py -I -c "import os, play; from hardware import keyboard as k; n = os.path.normcase; assert n(play.KEYS_INPUT) == n(k.LIVE), (play.KEYS_INPUT, k.LIVE); assert n(k.OUTPUTS) == n(k.LIVE[:-len('_input.txt')] + '_outputs.txt'); assert os.path.basename(os.path.dirname(k.LIVE)) == 'data'; print('key driver files: in data\\, the same for play.py and the I/O board')"
if ($LASTEXITCODE) { $failed += 'the key driver, the I/O board and play.py name the same live files in data\' }

# Kit 5.5 reused the name PANEL for wccfpanel.dll: a plain start read the dll as data\panel.txt and never went online
& $py -I -c "import sys; sys.path.insert(0, sys.argv[1]); import play; assert play.PANEL.endswith('panel.txt'), play.PANEL; print('play.py: PANEL is panel.txt')" (Join-Path $kit 'code')
if ($LASTEXITCODE) { $failed += 'play.py PANEL' }

& $py -I (Join-Path $PSScriptRoot 'test_graphics_env.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'GRAPHICS: panel.txt''s msaa= shadows= motion_blur= reach the hook, valid values only' }
& $py -I (Join-Path $PSScriptRoot 'test_graphics_card_log.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the run log''s graphics-card line never raises on an ANSI code page' }

& $py -I (Join-Path $kit 'code\hardware\keyboard.py') --selftest | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'key driver self-test' }

& $py -I (Join-Path $PSScriptRoot 'test_ended.py')
if ($LASTEXITCODE) { $failed += 'play.py ended: a closed window vs a crash' }

& $py -I (Join-Path $PSScriptRoot 'test_leftover_run.py')
if ($LASTEXITCODE) { $failed += 'a crashed cabinet leaves nothing running; PLAY''s Yes/No box ends only this kit''s programs' }

& $py -I (Join-Path $PSScriptRoot 'test_projector_keeper.py')
if ($LASTEXITCODE) { $failed += 'the online projector: restarted once it lost the server, never after the player closed it' }

& $py -I (Join-Path $PSScriptRoot 'test_projector_restart.py')
if ($LASTEXITCODE) { $failed += 'the online projector: its restart, OPEN and CLOSE (play.py restart_projector)' }

& $py -I (Join-Path $kit 'code\cards\edit.py') --self-test | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'club card editor self-test' }

& $py -I (Join-Path $PSScriptRoot 'test_card_fix.py')
if ($LASTEXITCODE) { $failed += 'a missing card helper file must not stop a start' }

& $py -I (Join-Path $PSScriptRoot 'test_icc_reader.py')
if ($LASTEXITCODE) { $failed += 'the card reader: a failed save never writes in place; a bad card does not lock out' }

& $py -I (Join-Path $PSScriptRoot 'test_take_seat.py')
if ($LASTEXITCODE) { $failed += 'the seat decision: only "no broker" falls back to seat 1; other answers stop' }

& $py -I (Join-Path $PSScriptRoot 'test_dream_team.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'DREAM TEAM: chosen by the panel or "remote ADDRESS dream", no sign-in sent, RESTART NOW keeps it' }

& $py -I (Join-Path $PSScriptRoot 'test_host.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'HOST, the firewall step and USE on a backup: server + DREAM TEAM here, one prompt, the slot kept' }
& $py -I (Join-Path $PSScriptRoot 'test_internet.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'hosting from home: the router asked (UPnP, NAT-PMP), the internet check read, CGNAT named' }

& $py -I (Join-Path $PSScriptRoot 'test_seat_lease.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the seat lease reconnects and re-claims its seat after a break' }

& $py -I (Join-Path $PSScriptRoot 'test_accept_no_address.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'a connection with no address stops a server helper (seat desk, projector relay, log inbox)' }

& $py -I (Join-Path $PSScriptRoot 'test_relay.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the match relay: a live seat cannot be taken over by another address' }

& $py -I (Join-Path $PSScriptRoot 'test_relay_routing.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the match relay: socket migration, stale keepalives, expiry and real UDP forwarding' }

& $py -I (Join-Path $PSScriptRoot 'test_match_patience.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the match wait: applied before every online cabinet start/restart, restored for local play' }

& $py -I (Join-Path $PSScriptRoot 'test_server_conf.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the server settings: the random-pairing line, and an older kit''s file replaced' }

& $py -I (Join-Path $PSScriptRoot 'test_rotate_logs.py')
if ($LASTEXITCODE) { $failed += 'log rotation never stops a start when a log file is held open' }

& $py -I (Join-Path $PSScriptRoot 'test_setup_state.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'a missing card catalogue does not stop a start' }

& $py -I (Join-Path $PSScriptRoot 'test_defender.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'setup leaves only the game''s folders out of Windows Defender, with the player''s Yes; undo puts them back' }
& $py -I (Join-Path $PSScriptRoot 'test_setup_kit_english.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'SETUP tells a game another copy of the kit made English from a foreign file' }
& $py -I (Join-Path $PSScriptRoot 'test_setup_zone.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'SETUP never links Windows'' Zone.Identifier marks or [SYSTEM] into seat1\' }
& $py -I (Join-Path $PSScriptRoot 'test_setup_game_files.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'SETUP names a game copy cut short and links no program seat 1 never runs' }
& $py -I (Join-Path $PSScriptRoot 'test_english_no_data.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'the language buttons with no data\ folder: it is named missing; no build without the backup' }
& $py -I (Join-Path $PSScriptRoot 'test_setup_place.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'SETUP notes a game or kit on the Desktop or under OneDrive, and goes on' }

& $py -I (Join-Path $PSScriptRoot 'test_old_layout.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'an older kit''s scripts\ bin\ overlay\ tidied, the catalogue moved to data\cache\' }
& $py -I (Join-Path $PSScriptRoot 'test_game_junction.py') | Select-Object -Last 1
if ($LASTEXITCODE) { $failed += 'a game folder reached through a junction: PLAY still finds its running programs' }

& $py -I (Join-Path $PSScriptRoot 'test_patch_hook_import.py')
if ($LASTEXITCODE) { $failed += 'the hook-import patcher: winmm -> wccfk, valid checksum, reversible' }

& $py -I (Join-Path $PSScriptRoot 'test_log_archive.py')
if ($LASTEXITCODE) { $failed += 'logs: the run before last zipped, the archive kept to its size' }

& $py -I (Join-Path $PSScriptRoot 'test_wallet_transferred.py')
if ($LASTEXITCODE) { $failed += 'a transferred card: listed as such, never played again' }

& $py -I (Join-Path $PSScriptRoot 'test_club_links.py')
if ($LASTEXITCODE) { $failed += 'the club card''s links in the view: from 151, the game''s pair order, no empty slot' }

& $py -I (Join-Path $PSScriptRoot 'test_club_view_transfer.py')
if ($LASTEXITCODE) { $failed += 'after a manager transfer: the view and the board''s lines are the new club''s' }

# The checks that wait on their own servers (the seat desk, SEND LOGS) run side by side, beside the panel's
# self-tests below (each on its own ports); their last line and exit code are read once they end (2026-10-10: one
# after another they took 16 of check.ps1's 35 s in CI)
function Start-Check([string]$what, [string]$script) {
    $out = Join-Path ([IO.Path]::GetTempPath()) "wccf-check-$PID-$([IO.Path]::GetFileNameWithoutExtension($script)).txt"
    $p = Start-Process -FilePath $py -ArgumentList '-I', "`"$(Join-Path $PSScriptRoot $script)`"" -PassThru -NoNewWindow `
        -RedirectStandardOutput $out -RedirectStandardError "$out.err"
    $null = $p.Handle                        # kept open, so the exit code can be read after the end
    [pscustomobject]@{ What = $what; Process = $p; Out = $out }
}
$side = @(
    Start-Check 'the seat desk: never a seat that is in the game' 'test_seat_desk_game.py'
    Start-Check 'the projector box: held until a player is in' 'test_hold_projector.py'
    Start-Check 'the projector relay: one connection to control, every player''s projector fed, a slow one shed' 'test_projector_relay.py'
    Start-Check 'SEND LOGS: packed, sent, kept - and refused when it must be' 'test_send_logs.py'
    Start-Check 'the wccf.online sign-in: a code, approved, kept, never printed' 'test_account.py'
    Start-Check 'the seat desk and the sign-in: optional or needed, a good or refused token, no token logged' 'test_seat_desk_signin.py'
    Start-Check 'the online club: owned cards make the CATALOGUE and a new club''s table, the slot when anything is wrong' 'test_online_club.py'
    Start-Check 'the server''s witness: a finished match tells the website whose it was, with the server''s secret' 'test_witness.py'
    Start-Check 'a server''s own card bank: sign-in, starter 11, a card per match, the club checks, the draw''s rules' 'test_card_bank.py'
    Start-Check 'hosting needs no wccf.online: the desk names the bank, the PC signs in there, its other sign-ins stay home' 'test_open_server.py'
    Start-Check 'the I/O board: the game answered at once while the disk hangs, a held-up answer logged' 'test_io_board.py'
    Start-Check 'this PC''s facts (system.txt): every key, a DXVK DLL found, no names or paths, a stuck query ends' 'test_system_facts.py'
)

& $py -I (Join-Path $PSScriptRoot 'test_english_pictures.py')
if ($LASTEXITCODE) { $failed += 'English pictures: added to the archive, taken back out byte for byte' }

& $py -I (Join-Path $PSScriptRoot 'test_italian_tables.py')
if ($LASTEXITCODE) { $failed += 'the Italian tables: keys, font and codes' }

& (Join-Path $PSScriptRoot 'build\test_wholemsg.exe')
if ($LASTEXITCODE) { $failed += 'whole messages: a batch in pieces waits for its rest, bytes that are no batch are skipped' }
& (Join-Path $PSScriptRoot 'build\test_jvs.exe')
if ($LASTEXITCODE) { $failed += 'the I/O board: the error mark off only on Sega''s bytes, late answers dropped' }
& (Join-Path $PSScriptRoot 'build\test_pictures.exe')
if ($LASTEXITCODE) { $failed += 'the English pictures: only Sega''s exact picture swapped, the fingerprint as english.py''s' }
& (Join-Path $PSScriptRoot 'build\test_patience.exe')
if ($LASTEXITCODE) { $failed += 'patience: Sega''s link limits raised only on their bytes, Windows takes the waiting time' }
& (Join-Path $PSScriptRoot 'build\test_olddriver.exe')
if ($LASTEXITCODE) { $failed += 'the old Intel driver warning: only Intel before 31.0.101.5590, its three texts' }
$errs = $null                             # the warning box's PowerShell script, through PowerShell's own parser
[void][Management.Automation.Language.Parser]::ParseInput((& (Join-Path $PSScriptRoot 'build\test_olddriver.exe') script | Out-String), [ref]$null, [ref]$errs)
if ($LASTEXITCODE -or $errs) { $failed += "the old Intel driver warning: its box's PowerShell script parses ($errs)" }
# the game's window at the size it asked for, wider than the screen (a tablet's projector): the test runs as
# client_Release.exe in a scratch folder, so the real wccfk.dll hooks it as the game
$t = Join-Path ([IO.Path]::GetTempPath()) "wccfk-winsize-$PID"
New-Item -ItemType Directory -Force $t | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'build\test_winsize.exe') (Join-Path $t 'client_Release.exe')
$env:WCCFPANEL_ROLE = 'projector'
& (Join-Path $t 'client_Release.exe') (Join-Path $kit 'programs\wccfk.dll')
if ($LASTEXITCODE) { $failed += 'the game''s window: the size it asked for, its frame whole (the tablet''s projector)' }
$env:WCCFPANEL_ROLE = 'seat1'
& (Join-Path $t 'client_Release.exe') (Join-Path $kit 'programs\wccfk.dll') seat
if ($LASTEXITCODE) { $failed += 'the game''s window: a seat''s left as Windows made it' }
Remove-Item env:WCCFPANEL_ROLE -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
& $py -I (Join-Path $PSScriptRoot 'test_crash_dump.py')
if ($LASTEXITCODE) { $failed += 'a crash leaves its memory snapshots (lean + full) in data\dumps' }

$t = Join-Path ([IO.Path]::GetTempPath()) "wccfpanel-check-$PID"
Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force (Join-Path $t 'data') | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'build\fakegame.exe') $t
$env:WCCFPANEL_ROLE = 'seat1'            # the cabinet's code path (the panel would take a folder named "extracted"
$env:WCCFPANEL_DRYKEYS = '1'             # for the projector); keys logged, never pressed; never maximized
$env:WCCFPANEL_FULLSCREEN = '0'
$env:WCCF_DATA = Join-Path $t 'data'
$env:WCCF_KEYS = Join-Path $t 'data\keys.txt'
$env:WCCFPANEL_MONEYTEST = '1'
$env:WCCFPANEL_RELAYTEST = '1'
$env:WCCFPANEL_DEALTEST = '1'             # the dealt card's odds
$env:WCCFPANEL_SETTEST = '1'              # a panel.txt save keeps auto_logs=0, the GRAPHICS rows and PRESETs
$env:WCCFPANEL_TEXTEST = '1'              # GRAPHICS > TEXTURES on a real device (none on CI: skipped, not a failure)
$env:WCCF_RELAY_PORT = '20941'
$env:WCCF_SKIN = Join-Path $kit 'art\skin.tex'      # the panel's art (play.py passes it; no longer beside the panel)
$relay = Start-Process -FilePath $py -ArgumentList '-I', "`"$(Join-Path $kit 'code\server\relay.py')`"", '60' -PassThru -WindowStyle Hidden
try {
    Start-Sleep -Seconds 1
    $p = Start-Process -FilePath (Join-Path $t 'fakegame.exe') -WorkingDirectory $t -PassThru -Wait -NoNewWindow `
        -ArgumentList "`"$(Join-Path $kit 'programs\wccfpanel.dll')`" wait:12000"
    $log = Get-Content (Join-Path $t 'wccfpanel.log') -ErrorAction SilentlyContinue
    $tests = @($log | Select-String -Pattern ' test: (PASS|FAIL) ')
    $bad = @($tests | Where-Object { $_.Line -match ' test: FAIL ' })
    $done = ($log | Select-String 'money test: \d+ checks') -and ($log | Select-String 'relay test: done')
    $bad | ForEach-Object { Write-Host $_.Line }
    Write-Host "panel self-tests: $($tests.Count) checks, $($bad.Count) failed$(if (-not $done) { ' - DID NOT FINISH' })"
    if ($p.ExitCode -or $bad.Count -or -not $done -or -not $tests.Count) {
        $log | Select-Object -Last 30 | ForEach-Object { Write-Host "  log: $_" }
        $failed += 'panel self-tests'
    }
} finally {
    if (-not $relay.HasExited) { Stop-Process -Id $relay.Id -Force }
    'WCCF_RELAY_PORT', 'WCCF_SKIN', 'WCCFPANEL_ROLE', 'WCCFPANEL_DRYKEYS', 'WCCFPANEL_FULLSCREEN', 'WCCF_DATA', 'WCCF_KEYS', 'WCCFPANEL_MONEYTEST',
    'WCCFPANEL_RELAYTEST', 'WCCFPANEL_DEALTEST', 'WCCFPANEL_SETTEST', 'WCCFPANEL_TEXTEST' | ForEach-Object { Remove-Item "env:$_" -ErrorAction SilentlyContinue }
    Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
}

# the projector's window (2026-10-20): resized, its picture is composed at the new size (shape kept, black bars).
# 640x400 fits any screen: Windows shrinks a window bigger than the screen (CI's: 1440x900 became 1028x749)
$t = Join-Path ([IO.Path]::GetTempPath()) "wccfpanel-proj-$PID"
Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $t | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'build\fakegame.exe') $t
$env:WCCFPANEL_ROLE = 'projector'; $env:WCCFPANEL_DRYKEYS = '1'; $env:WCCF_LOGS = $t
try {
    Start-Process -FilePath (Join-Path $t 'fakegame.exe') -WorkingDirectory $t -Wait -NoNewWindow -RedirectStandardOutput (Join-Path $t 'out.txt') `
        -ArgumentList "`"$(Join-Path $kit 'programs\wccfpanel.dll')`" wait:2000 size:640,400 wait:2000"
    $log = Get-Content (Join-Path $t 'wccfpanel_projector.log') -ErrorAction SilentlyContinue
    if (Select-String -Path (Join-Path $t 'out.txt') -Pattern 'no Direct3D 9 device' -Quiet) { Write-Host 'projector window: skipped - no Direct3D 9 device here' }
    elseif ($log | Select-String 'own swap chain 640x400 ') { Write-Host 'projector window: resized, composed at 640x400' }
    else {
        $log | Select-Object -Last 20 | ForEach-Object { Write-Host "  log: $_" }
        $failed += 'the projector window, resized, shows the picture at its new size'
    }
} finally {
    'WCCFPANEL_ROLE', 'WCCFPANEL_DRYKEYS', 'WCCF_LOGS' | ForEach-Object { Remove-Item "env:$_" -ErrorAction SilentlyContinue }
    Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
}

& $py -I (Join-Path $PSScriptRoot 'test_projector_window.py')
if ($LASTEXITCODE) { $failed += 'the projector window: resize, fullscreen restore and double-click recognition' }

# the online club (2026-10-14): play.py's WCCF_CLUB_CARD reaches the panel - the card its close warning and SETTINGS
# watch, the transfer card beside it, its backups - and switches YOUR CARDS off; without it, the slot card
$t = Join-Path ([IO.Path]::GetTempPath()) "wccfpanel-club-$PID"
Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force (Join-Path $t 'data') | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'build\fakegame.exe') $t
$env:WCCFPANEL_ROLE = 'seat1'; $env:WCCFPANEL_DRYKEYS = '1'; $env:WCCFPANEL_FULLSCREEN = '0'
$env:WCCF_DATA = Join-Path $t 'data'; $env:WCCF_KEYS = Join-Path $t 'data\keys.txt'
$env:WCCF_SKIN = Join-Path $kit 'art\skin.tex'
$club = Join-Path $t 'data\save\online\u7'
try {
    $lines = foreach ($online in $true, $false) {
        if ($online) { $env:WCCF_CLUB_CARD = "$club\club.bin"; $env:WCCF_ACCOUNT_NAME = "Kak$([char]0xE1)7" }   # SETTINGS'
        else { 'WCCF_CLUB_CARD', 'WCCF_ACCOUNT_NAME' | ForEach-Object { Remove-Item "env:$_" -ErrorAction SilentlyContinue } }
        Remove-Item (Join-Path $t 'wccfpanel.log') -ErrorAction SilentlyContinue       # ACCOUNT row: the name, folded
        Start-Process -FilePath (Join-Path $t 'fakegame.exe') -WorkingDirectory $t -Wait -NoNewWindow `
            -ArgumentList "`"$(Join-Path $kit 'programs\wccfpanel.dll')`" wait:3000"
        $log = Get-Content (Join-Path $t 'wccfpanel.log') -ErrorAction SilentlyContinue
        @($log | Select-String 'club card: ')[0].Line
        @($log | Select-String '^account: ')[0].Line
    }
    $slot = Join-Path $t 'data\save'
    $want = @("club card: $club\club.bin (transfer $club\club.new.bin, backups $club\backup\club.bin.*.bak) - the online club: YOUR CARDS off, NEW CARD only for a card wccf.online gave",
              "account: Kaka7",
              "club card: $slot\seat1_club.bin (transfer $slot\seat1_club.new.bin, backups $slot\backup\seat1_club.bin.*.bak)",
              "account: not signed in")
    $ok = 0
    for ($i = 0; $i -lt 4; $i++) {
        if ($lines[$i] -and $lines[$i].EndsWith($want[$i])) { $ok++ } else { Write-Host "  wanted: $($want[$i])`n  got:    $($lines[$i])" }
    }
    Write-Host "panel club card and account: $ok/4 checks passed"
    if ($ok -ne 4) { $failed += 'the panel watches the club card in play (the online club or the slot) and shows the account' }
} finally {
    'WCCF_CLUB_CARD', 'WCCF_ACCOUNT_NAME', 'WCCF_SKIN', 'WCCFPANEL_ROLE', 'WCCFPANEL_DRYKEYS', 'WCCFPANEL_FULLSCREEN', 'WCCF_DATA', 'WCCF_KEYS' |
        ForEach-Object { Remove-Item "env:$_" -ErrorAction SilentlyContinue }
    Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
}

# the card a finished match earned, online (2026-10-14, phase 3): the panel helper adds it to the run's CATALOGUE and
# names it in data\dealt.txt while the game runs - the panel reads the CATALOGUE again and shows that card
$t = Join-Path ([IO.Path]::GetTempPath()) "wccfpanel-deal-$PID"
Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force (Join-Path $t 'data') | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'build\fakegame.exe') $t
function Cat-Line([int]$no, [string]$name, [string]$pos) {     # the panel's catalogue columns (wccfpanel.c load_catalogue)
    ($no, 1, 1, 1, 13, '2001-02', 1, 'REGULAR', 'Normal', 0, "Test $name", $name, 'x', 'x', 'x', $pos, 1, 'Bologna', 5,
     'Italy', 'x', 'x', 'x', 'x', 10, 10, 10, 10, 10, 10, 60) -join "`t"
}
$cat = Join-Path $t 'catalogue_online.tsv'
Set-Content -Encoding ascii $cat ("card_no`tx", (Cat-Line 25 'BRIOSCHI' 'DF'))
$env:WCCFPANEL_ROLE = 'seat1'; $env:WCCFPANEL_DRYKEYS = '1'; $env:WCCFPANEL_FULLSCREEN = '0'
$env:WCCF_DATA = Join-Path $t 'data'; $env:WCCF_KEYS = Join-Path $t 'data\keys.txt'
$env:WCCF_SKIN = Join-Path $kit 'art\skin.tex'; $env:WCCF_CATALOGUE = $cat
$env:WCCF_CLUB_CARD = Join-Path $t 'data\save\online\u7\club.bin'
try {
    $p = Start-Process -FilePath (Join-Path $t 'fakegame.exe') -WorkingDirectory $t -PassThru -NoNewWindow `
        -ArgumentList "`"$(Join-Path $kit 'programs\wccfpanel.dll')`" wait:5000"
    Start-Sleep -Milliseconds 2000                             # the panel up, its catalogue read, dealt.txt looked at
    Add-Content -Encoding ascii $cat (Cat-Line 31 'PAGLIUCA' 'GK')
    Set-Content -Encoding ascii (Join-Path $t 'data\dealt.txt') '1 31'
    $p.WaitForExit()
    $log = Get-Content (Join-Path $t 'wccfpanel.log') -ErrorAction SilentlyContinue
    $ok = @((@($log | Select-String '^browser: catalogue 1 cards').Count -ge 1),    # (each in brackets: a comma binds
            (@($log | Select-String '^browser: catalogue 2 cards').Count -ge 1),    # before -ge in PowerShell)
            (@($log | Select-String '^deal: card 31 PAGLIUCA \(REGULAR\) - given by wccf.online for the match').Count -eq 1))
    Write-Host "panel new card online: $(@($ok | Where-Object { $_ }).Count)/3 checks passed"
    if ($ok -contains $false) {
        $log | Select-String 'browser:|deal:' | ForEach-Object { Write-Host "  log: $($_.Line)" }
        $failed += 'online, the card a match earned: the CATALOGUE read again and the card shown'
    }
} finally {
    'WCCF_CLUB_CARD', 'WCCF_CATALOGUE', 'WCCF_SKIN', 'WCCFPANEL_ROLE', 'WCCFPANEL_DRYKEYS', 'WCCFPANEL_FULLSCREEN', 'WCCF_DATA',
    'WCCF_KEYS' | ForEach-Object { Remove-Item "env:$_" -ErrorAction SilentlyContinue }
    Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
}

& $py -I (Join-Path $PSScriptRoot 'test_link_close.py')
if ($LASTEXITCODE) { $failed += 'the server link watch: LOST for a link lost in play, nothing for the player''s own close' }

foreach ($c in $side) {
    $c.Process.WaitForExit()
    $text = @(Get-Content $c.Out -ErrorAction SilentlyContinue)
    if ($c.Process.ExitCode) {
        $text | Where-Object { $_ -match '^\s*FAIL\s|Traceback|Error:|Exception:' } |
            ForEach-Object { Write-Host "  $_" }  # retain the actual failure, even if later checks fill the last 20 lines
        $text + @(Get-Content "$($c.Out).err" -ErrorAction SilentlyContinue) | Select-Object -Last 20 | ForEach-Object { Write-Host "  $_" }
        $failed += $c.What
    } else {
        $text | Select-Object -Last 1
    }
    Remove-Item $c.Out, "$($c.Out).err" -ErrorAction SilentlyContinue
}

# the keeper last, on a quiet machine: its hung check needs two threads that each get 3/4 of a CPU (2026-10-24: run
# beside the checks above on CI's runner, they did not, and a healthy-looking "hung" control failed the check)
$text = @(& powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'test_keeper.ps1') 2>&1)
if ($LASTEXITCODE) {
    $text | Where-Object { $_ -match '^\s*FAIL\s' } | ForEach-Object { Write-Host "  $_" }
    $failed += 'the keeper: a crashed, hung or deaf server restarted; a host''s only while it hosts'
}
$text | Select-Object -Last 1

if ($failed) { throw "FAILED: $($failed -join ', ')" }
Write-Host 'all checks passed'
