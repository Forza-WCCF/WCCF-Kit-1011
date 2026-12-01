# source\ - how every program is made, and the checks

The source of every compiled program the kit ships, the scripts that build, check and package the kit, and the tests.

| File | What it does |
|---|---|
| `README.txt` | how each program is built, command by command |
| `build.ps1` | builds every program into its place: the C programs (32-bit, Microsoft's compiler) and the launchers (Rust) |
| `check.ps1` | every check that needs no game - CI runs it on every push; run it after any change |
| `spin.c` | not shipped: `test_keeper.ps1`'s hung control - threads that keep a CPU busy (built into `build\zz_spin.exe`) |
| `test_keeper.ps1` | the keeper (`code\server\keeper.ps1`) in Windows PowerShell 5.1 with a scratch folder and made-up names, never the real server: a crashed, hung, deaf or no-one-let-in control restarted, the waits, the pause, the evidence, the projector box; a host's kit only while it hosts (running.json's server launcher, `server.wanted`, a person's stop) |
| `crashme.c` | not shipped: a program that crashes at once, for `test_crash_dump.py` (built into `build\`) |
| `package.ps1` | makes the kit ZIP the way players get it, in `dist\` |
| `test_account.py` | the wccf.online sign-in against a fake website: a code, the approval, the token saved and never printed, reused, replaced when refused, the website down; seat.py's TOKEN suffix |
| `test_card_bank.py` | a server's own card bank driven by the kit's own code (account.py signs in on its page, club.py gets the starter 11 and saves, witness.py reports a match): the card draw's rules, the chain check, a cut match, the rules file, the host's commands, the field positions against `website\wccfgame.php`, hostile requests |
| `test_card_fix.py` | a missing club-card helper file never stops a start |
| `test_open_server.py` | hosting needs no wccf.online: the real seat desk beside the real card bank, a player's PC asks where to sign in (BANK), signs in there and takes a seat the desk checks with the bank; its wccf.online sign-in never sent there; an older desk = wccf.online; a restart keeps the bank; play.py's choice of bank on a server |
| `test_crash_dump.py` | a crash leaves a lean and a full memory snapshot in `data\dumps` (crashme.exe under the real launcher) |
| `test_projector_window.py` | scratch projector window: opens fitted to a pretend work area smaller than it (`WCCFPANEL_FS_RECT`), shape kept, its whole picture letterboxed, Esc after F11 back to that fit; resize composition, F11/Esc restore, real double-clicks and distant clicks; hidden before fullscreen, skips without Direct3D 9 |
| `test_ended.py` | play.py's choice when a game window's launcher ends (a closed cabinet window stops the rest, the projector's alone stops nothing), and when a run went wrong (the automatic report) |
| `test_leftover_run.py` | PLAY with a run still going (#94): the Yes/No box ends it as PLAY.exe stop does, No refuses as before; with stand-in processes (`build\zz_spin.exe`), a cabinet's fatal crash leaves nothing running and the box ends only that kit's programs |
| `test_projector_keeper.py` | the panel helper's rule for the online projector (helpers\panel.py keep_projector): a lost link restarts it after 10 / 30 / 60 s, at most 3 times until a link holds 10 min; a projector whose window the player closed is never brought back |
| `test_projector_restart.py` | play.py's projector restart, OPEN and CLOSE against a scratch running.json and stand-in processes: the card session's start stays, a reused pid is never ended, no second projector beside one that will not end, a projector the player closed is not reopened by the automatic restart; projector and cabinet restarts wait for a stop under the run lock, then leave an ended or replaced run alone; a normal or legacy cabinet restart keeps the projector |
| `test_english_pictures.py` | English writing in the game's pictures: added at the archive's end, taken back out byte for byte (peakx, #29); the "memory" pictures: the fingerprint (FNV-1a 64's published values), the DXT5 writer, the wait line drawn as Sega's kind and size of picture with its mirror, the archive untouched, the folder on and off |
| `test_graphics_card_log.py` | the run log's graphics-card line (debugger.py) prints on a strict cp1252 stream: a card name outside the code page never stops a start |
| `test_graphics_env.py` | SETTINGS > GRAPHICS' NEXT START rows: panel.txt's `msaa=` / `shadows=` / `motion_blur=` reach the hook as `WCCF_MSAA` / `WCCF_SHADOWS` / `WCCF_MOTION_BLUR`, valid values only (no `resolution=`) |
| `test_handoffs.py` | every folder has a HANDOFF.md that names every file in it |
| `test_hold_projector.py` | the seat desk keeps the projector box out of the game until a player is in it |
| `test_icc_reader.py` | the card reader's saving and recovery (a busy file never half-writes the card) |
| `test_imports.py` | every file in `code\` imports the way the launchers run it |
| `test_italian_tables.py` | the Italian keeps every printf and colour code of the English, in the game's font (peakx, #30) |
| `test_link_close.py` | the panel's server link watch: a link lost while the game runs is written LOST (the automatic report), the link the game drops after the player closed it is not (fakegame.exe and a listener on 127.0.0.1:20002) |
| `test_log_archive.py` | the run before last is zipped into the archive, never just deleted |
| `test_old_layout.py` | a kit updated from before kit 6 is tidied: old folders, catalogue moved |
| `test_patch_hook_import.py` | the game's import renamed to `wccfk.dll` and back (the antivirus fix) |
| `test_projector_relay.py` | the projector relay between a fake control and fake projectors: INIT answered by the relay, control reached only once a player is in and with 8 seats, a KEEP_ALIVE per CONTROL_STATE, a request sent once and its reply to all, a late joiner's replay in control's order (INI before frames), a stalled projector shed without slowing the other, a stuck one cut, a bad message cut, control let go with the last projector; bad batches, floods, a control that reads nothing, stale sessions, leave/join and connect races, same-name requests, the replay's order, a new match's INI (2026-10-17 review) |
| `test_relay.py` | a live seat cannot be taken over by another address; the same address on a new port takes its seat at once |
| `test_relay_routing.py` | stale keepalives cannot move a data route or extend its owner's life; monotonic expiry, diagnostics and real local UDP forwarding |
| `test_match_patience.py` | the real cabinet-start path sets the online opponent wait before launching anything, including a restart without SETUP, and restores the original wait for local play |
| `test_io_board.py` | the I/O board stand-in on a real pipe, the test in the game's place: while a write of the outputs file hangs 2 s every answer still goes out at once (the old stand-in held one for 2,003 ms), a key press reaches the answers, a held-up answer with requests waiting is logged SLOW, the last line is written before it ends |
| `test_server_conf.py` | the server's settings file: the random-pairing line (`MATCHING_PARA_FM1`) with a value that pairs any two real clubs and never a DREAM TEAM club with one, an older kit's file (kit 7's FM1=20000 too, also with play.py's `WAIT_PROJECTOR`) replaced without a copy, a hand edit kept |
| `test_internet.py` | hosting from home (`code\helpers\internet.py`) against stand-ins on 127.0.0.1: a UPnP router (forwards, a router that takes only endless leases, a port taken by another PC, every port taken back), a NAT-PMP router, and what the host is told - open, closed with UPnP off, partly, refused, CGNAT three ways, not checked, the server not up |
| `test_host.py` | HOST: the home address picked, the firewall read and its one prompt only when needed (a stand-in answers for PowerShell), the panel's HOST and `PLAY.exe host` start the server then this PC as DREAM TEAM with `hosting.txt`, no network = this PC alone, closing a HOST run ends its server (beside `PLAY.exe server` it does not); USE on a backup: only this card's own, the slot card kept as a backup, bad requests leave the slot; the view lists this card's backups only |
| `test_dream_team.py` | DREAM TEAM: the panel's DREAM TEAM and `remote ADDRESS dream` start it, its programs get `WCCF_DREAM_TEAM=1`, its seat request carries no sign-in even on a signed-in PC, running.json says so, RESTART NOW keeps the cabinet alone only while DREAM TEAM stays DREAM TEAM |
| `test_rotate_logs.py` | a log file held open never stops a start |
| `test_seat_desk_game.py` | the seat desk never gives a seat that is in the game; the RELAY word gets the projector relay's port |
| `test_online_club.py` | the online club: the owned cards make the CATALOGUE (only those, each once), the list kept for when the website is down, refused / unknown / empty answers play with the slot card, a new club's cards laid out on the table, formation finds the online board, play.py's run record and environment carry it |
| `test_seat_desk_signin.py` | the seat desk with the wccf.online sign-in: optional or needed (data\require_signin.txt), a good / refused token, the website down, seat.py signed in, an older desk that does not know TOKEN (seat.py asks again without it), no token in the log |
| `test_seat_lease.py` | the seat lease reconnects and asks for the same seat after a break |
| `test_accept_no_address.py` | a connection with no address (Wine gives none for one reset before it is taken) never stops the seat desk, projector relay or log inbox: each real main() with a fake socket, no network |
| `test_send_logs.py` | SEND LOGS packs and sends, the inbox keeps, and both refuse what they must |
| `test_setup_state.py` | what a start needs; a game an older kit set up is set up once |
| `test_defender.py` | setup's Windows Defender step: only extracted\, seat1\ and misc\ (never a folder above), asked through Windows' prompt with the paths base64-encoded, remembered after Yes, asked again after No, nothing asked without Defender or PowerShell (Wine), undo removes only that game's folders; a stand-in answers for PowerShell |
| `test_system_facts.py` | `code\helpers\system.ps1` run for real on this PC: every key, a stand-in `d3d9.dll` beside the game found, never the PC's or user's name, a folder path, an IP or MAC; a time limit of 0 writes the `error:` line and ends; play.py's `system_facts()` returns at once and the file arrives; no PowerShell is one line, no error |
| `test_setup_kit_english.py` | SETUP on a game another copy of the kit made English: the kit's English or Italian found in client_Release.exe, so SETUP says so instead of "not Rev D" |
| `test_game_junction.py` | a game folder reached through a junction or a short ~1 path, or at a drive root's child (D:\extracted): PLAY still finds its running programs (ping.exe copied in as match_Release.exe) |
| `test_setup_zone.py` | a game copy with Windows' `Zone.Identifier` marks and a `[SYSTEM]` folder: neither is linked into `seat1\`, an earlier one is removed |
| `test_setup_game_files.py` | a game copy cut short (#95): a folder with fewer files, a file cut short, a DLL the programs load missing - each named in a NOTE; a whole, bigger or English copy passes; no program seat 1 never runs is linked, an earlier link to one removed, a file of seat 1's own kept |
| `test_english_no_data.py` | the language buttons with the kit's `data\` renamed: they say it is missing, and English/Italian stop before building when a changed game file has no backup |
| `test_setup_place.py` | the game or kit on the Desktop or under OneDrive: SETUP notes it (never refuses); a plain folder gets no note |
| `test_witness.py` | the server's witness (a card per finished match): who sat where (leases.json, a seat freed a moment ago, one address with two accounts), what goes to the website (a session's start, each match's start, its end), refusals, out of reach and tried again, files to done\ and never sent twice, the secret in no line, no secret = not started |
| `test_take_seat.py` | the seat an online PC takes from the seat desk's answer, and where its projector connects (control, the server's projector relay, or none) |
| `test_wallet_transferred.py` | after a manager transfer the old card shows as transferred |
| `test_club_links.py` | the club card's links reach the CLUB CARD view (from 151, the game's pair order), for the FORMATION board's lines |
| `test_club_view_transfer.py` | after a manager transfer, until the next start swaps the files, the CLUB CARD view and the board's lines are the new club's (NAME.new.bin), not the used-up card's |

| Folder | What is in it |
|---|---|
| `hook\` | the kit's hook in the game (`programs\wccfk.dll`) |
| `panel\` | the panel around the game (`programs\wccfpanel.dll`) |
| `card_table\` | the card-table helper (`programs\FPR_Emu.exe`) |
| `launcher\` | PLAY.exe and SETUP.exe (Rust) |
| `website\` | wccf.online's own card code, for reading (not run by the kit) |
| `build\` | made by build.ps1 - the compiler's leftovers and the test game window; not in git |

## Careful
- Rust (`cargo`) is not installed on Ali's PC: the launchers are built and checked only by CI.
