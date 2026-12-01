# Changelog

Community tools for WCCF 2010-11 (Rev D): a launcher, stand-ins for the cabinet's hardware and an on-screen panel, so
your own copy's server, projector and player cabinet run on one Windows PC - and online play on a shared server. The
game is not included. Newest first; each date is the day that kit was built.

## Kit 9.7 - 2026-12-01

### Added
- Hosting for friends on the internet (a tournament, say): after HOST (or `PLAY.exe server`) starts the server, the
  kit asks the home router to forward the ports this server listens on (UPnP, else NAT-PMP / PCP), renews that every
  30 minutes while it hosts and takes it back when the run stops; then wccf.online tries to reach the server from the
  internet (it connects back to the asking address only, on the kit's ports). SETTINGS > NOW > SERVER shows the home
  address and the internet one, "friends can join" or "NOT REACHABLE"; then the line under NEXT START says what to do:
  which ports to forward to which PC (a router that refuses, or has UPnP off), a router behind the provider's box
  (double NAT), or a line with no address of its own (CGNAT: ask the provider for a public IP). The host's own game
  never waits for it: SETTINGS shows "checking ..." until the answer comes (#105; `code\helpers\internet.py`,
  `source\website\wccfreach.php`, `code\play.py`, `source\panel\wccfpanel.c`). The router step was tested against a
  stand-in router; a router with UPnP off and the internet check were tested for real.
- `PLAY.exe server` asks Windows Firewall to let players in, once, as HOST does (never on a keeper's restart; nothing
  under Wine); its answer about the internet is in `data\logs\internet.txt` (`code\play.py`).

### Fixed
- SETTINGS cut any line longer than 120 letters without showing it; such a line now ends in ".."
  (`source\panel\wccfpanel.c`).

## Kit 9.6 - 2026-11-30

### Added
- When the graphics driver loses the game's picture (an older Intel driver on Windows' D3D9-on-12 layer, a driver
  reset), the window stays black while the sound goes on: the game never checks for it and never makes its picture
  again. The kit now notices it (the game's Present failing for 5 seconds without a break, on seat 1 or the
  projector) and, once per run, a box in English, Italian or Japanese says what happened: let a match being played
  finish (closing in the middle cuts it), then start again, and update the graphics driver if it comes back. The run
  counts as gone wrong, so its logs are saved by themselves (`data\logs\picture_lost.txt`) (#96;
  `source\panel\wccfpanel.c`, `source\hook\wccfk.c`, `source\hook\olddriver.h`, `code\play.py`).
- Each start's log names which program answers the game's Present and Reset and Windows' compatibility layers on the
  game (#96; `data\logs\hook\`).
- SETUP notices a game copy cut short (a cancelled or skipped copy): it compares each of the game's folders with Rev D
  (the number of files, and their size where the kit's English never writes) and checks the 9 files beside the
  programs that they load, and names in a NOTE what is missing. Setup still goes on; a folder with more files (a mod) passes
  (#95; `code\setup.py`).

### Fixed
- `seat1\` no longer links the game's programs seat 1 never starts: Launcher, Launcher1011, testmode_Release,
  mxGetHwInfo, control_Release, logowin, game.bat and gametest.bat. A link an earlier setup made is removed
  (#95; `code\setup.py`).
- The box after a run that went wrong said "The game ended by itself", also when the player had closed the window
  (a lost server link or picture); it now says "This run went wrong" (`code\play.py`).
- The README had two "NEW IN KIT 9.5" lists; they are one now.

## Kit 9.5 - 2026-11-29

### Added
- With older Intel drivers, Intel graphics from the 12th generation on (Iris Xe, Arc, N100 and the like) have no
  Direct3D 9 driver of their own (newer drivers have one): Windows runs the game through its D3D9-on-12 layer
  (`d3d9on12.dll`), and Intel drivers 31.0.101.5445 and older lose the game's device there ("D3D12: Removing Device."):
  a black picture on the projector a few minutes in and on seat 1 after club creation, while music and buttons go on.
  31.0.101.5590 and newer keep it. When the game's device is on the layer with an Intel driver older than that, a
  message box (English, Italian or Japanese, once per run, from a Windows PowerShell beside the game, so its keys never
  reach the game) now asks the player to update it, shows Intel's download page and offers to open it (Yes / No, with
  the mouse; the choice is logged). Every client start logs one line per device (adapter, driver version, `d3d9on12.dll
  loaded: yes/no`, whether the device is on the layer) in `data\logs\hook\` (`source\hook\wccfk.c`,
  `source\hook\olddriver.h`).
- HOST in SETTINGS > PLAY ON (and `PLAY.exe host`): a game for the PCs on your own network - this PC runs the server
  and plays on it as DREAM TEAM, and the other PCs choose DREAM TEAM with the address SETTINGS shows under NOW >
  SERVER ("HOSTING - the other PC: DREAM TEAM, address ..."). No router setup: Windows Firewall is asked once (one
  "make changes?" prompt) to let the other PCs in, to the server and the kit's own Python only, on the kit's ports;
  block rules Windows made when someone answered Cancel to its "allow access?" question for those programs are taken
  out (a block beats any allow). Closing this PC's game ends the server too. Before, a two-PC game took commands from
  the README, and a PC that joined a PC playing THIS PC got "Satellite ID error": THIS PC runs no seat desk, so the
  second PC took seat 1 and the projector a second time (`code\helpers\lan.py`, `code\play.py`,
  `source\panel\wccfpanel.c`).
- CLUB CARD > BACKUPS: the slot card's three newest backups, each with the club it holds, and USE (click twice): the
  game restarts with that backup in the slot, and the card it replaces becomes a backup too. Before, the README said to
  copy the file by hand, and the panel "restoring one comes later". Also shown when the slot's card cannot be read
  (`code\cards\wallet.py`, `code\cards\view.py`, `source\panel\wccfpanel.c`).
- SETTINGS > AUTO LOGS (OFF / ON): whether a game that ends badly hands over its logs by itself. Until now only a line
  `auto_logs=0` typed into `data\panel.txt` switched it off (`source\panel\wccfpanel.c`).
- SAVE LOGS (SETTINGS > LOGS, beside SEND LOGS) and `PLAY.exe logs`: this game's logs in one ZIP in your Downloads
  folder - never your club card, names on this PC replaced - for playing on this PC or a game that ends before its
  SETTINGS can be opened. After a run that went wrong the ZIP is saved by itself and a box says where (not with AUTO
  LOGS OFF, at most once in 30 minutes). Each start writes `data\logs\system.txt`: Windows, CPU, memory, screens,
  graphics card and driver, free space, antivirus - never the PC's or your name, addresses or folders
  (`code\online\send_logs.py`, `code\helpers\system.ps1`, `code\play.py`, `source\panel\wccfpanel.c`).
- Each game's run log names this PC's graphics cards (`code\hardware\debugger.py`).
- When PLAY finds the game still running from the last start (a crash left it running hidden), a Yes/No box asks
  whether to end it and start again, instead of only "Already running". It waits 2 minutes (no answer = No), its
  default is No, and it is never offered over a server this PC hosts for other players, which is left alone - their
  matches go on (`code\play.py`).

### Fixed
- The projector showed only part of its picture on a screen narrower than its 1600x600 window, such as a 1920x1200
  tablet at 150 % scaling (1280 wide for the projector): Windows cut the window to the screen, the game drew its
  picture at that cut size and the right part was lost, so no resize brought it back. The hook now keeps the
  projector's window at the size the game asked for until its picture is made, and the projector window then opens
  fitted to the screen with the whole picture in it, black bars kept to its shape (`source\hook\wccfk.c`,
  `source\panel\wccfpanel.c`). The seats are unchanged.
- CLUB CARD's BACKUPS row named a manager transfer's backup as the newest: it now counts this card's own backups only
  (`code\cards\view.py`).
- SETTINGS: "CONTROLLER IN THE BACKGROUND" ran into its OFF button beside SAVE LOGS; its words are a little smaller.
- PLAY no longer stops at step 1/6 ("the server did not come up") when the game folder is reached through a junction,
  a short ~1 name or a drive's top folder (`code\kit_common.py`, `code\play.py`).
- SETUP: a game copy's download marks (`*Zone.Identifier`) are never linked into `seat1\` (an older one is removed);
  with the kit's `data` folder missing, the language buttons say so and English/Italian stop before building; a game
  or kit under OneDrive (links resolved) gets a note (never a refusal); `SETUP.exe.old` is removed at PLAY's start
  (`code\setup.py`, `code\english.py`, `source\launcher`).
- The boxes PLAY shows (the end of a run that went wrong, the Yes/No box) stay on top of the game's windows; the end
  of a run's box was started in a way that closed it at once, so it never showed (`code\play.py`).
- The Intel driver warning opens Intel's page through Windows (WMI), so a browser it starts is never part of the game
  and is not closed with it (`source\hook\olddriver.h`).
- A cabinet's crash never stops the projector: the run it leaves is ended by the next PLAY's Yes/No box
  (`code\play.py`).

## Kit 9.4 - 2026-11-19

### Added
- For hosts on a machine that only hosts (a Linux server under Wine): `python code\setup.py GAME server` sets the
  game up for `PLAY.exe server` - seat 1 gets its own program, hook and settings but not the folder and file links a
  player cabinet runs from, which Wine cannot make. Setup used to stop there with "seat1\AI is in the way (not a link)"
  before its last steps (the game folder in the settings, the card catalogue); now it finishes (`code\setup.py`).

### Fixed
- With English on, SETUP warned "control_Release.exe is not the Rev D file this kit was tested with - it may not
  work": English puts the kit's shop name into the server's program, and setup compared it with Sega's. It now
  accepts the server's program when it is exactly English's copy and Sega's own is kept in `data\english_backup`,
  and says so; any other changed file still gets the warning (`code\setup.py`).
- A short or damaged file where a game program should be made SETUP stop with a Python error instead of a message:
  reading its import table now treats anything that is not a whole program as "no hook" (`code\helpers\hook.py`).

## Kit 9.3 - 2026-11-19

### Added
- Windows Defender can no longer delete your game. Its machine learning took the kit's changes to Sega's program for
  a trojan ("Trojan:Win32/Bearfoos.A!ml") and quarantined seat 1's `client_Release.exe`, so PLAY stopped with "seat 1
  did not come up". SETUP now asks once, with Windows' own "Do you want to allow this app to make changes?" prompt,
  to leave only the game's folders - `extracted\`, `seat1\` and `misc\` - out of Defender's scans; Yes is remembered
  (`data\defender.json`), No asks again at the next setup, and UNDO SETUP puts them back. Nothing is asked where
  Defender is not your antivirus (`code\helpers\defender.py`; test: `source\test_defender.py`).

### Fixed
- A server's own card bank could put one footballer in a new account's starter 11 twice, when his cards carry two
  full names ("BELLETTI" and "Juliano BELLETTI"): the game then plays him once, so the club starts with 10. A card is
  now skipped when its full name or its short name is in the 11 already (`code\server\card_bank.py`). wccf.online
  had the same fault and is fixed on the website.
- For hosts: the keeper (`PLAY.exe keeper on`) now also restarts your server when one of its helpers has stopped -
  the seat desk (without it no finished match earns a card), the relays, the SEND LOGS inbox, the witness or the card
  bank - but only while no player is connected, so no match is cut, and at most once in 30 minutes
  (`code\server\keeper.ps1`). Before, it watched only Sega's server program.
- `source\website\wccfgame.php`, the copy of wccf.online's card code, is the website's again (the manager-transfer
  fix, the starter 11 fix and the current list of trusted servers).

## Kit 9.2 - 2026-11-17

### Fixed
- The FORMATION board: a card on the far goal line went over the FORMATION title, one on a touchline under the
  bench, and a card's position tag (above it) or name (below it) hid the name of the player in front or behind when two
  lines stood close. Each card is now drawn inside the lines, with its tag and name on the card itself. Only the
  drawing moves: the table keeps the spot you chose, so the game plays the same formation
  (`source\panel\wccfpanel.c`).
- A server for others (`PLAY.exe server`) on Linux with Wine: the seat desk, the projector relay and the log inbox
  each stopped for good at the first connection that arrived with no address (Wine gives none for a connection reset
  before it is taken - the internet's port scanners do this all day). With the seat desk gone, no finished match
  earned its player a card and club saves were refused; with the relay gone, no projector; with the inbox gone, SEND
  LOGS reached nobody. Each now drops that one connection and serves on (`code\server\seat_desk.py`,
  `projector_relay.py`, `log_inbox.py`; test: `source\test_accept_no_address.py`).

## Kit 9.1 - 2026-11-12

### Added
- SETTINGS > CONTROLLER IN THE BACKGROUND: the controllers keep working while another window is in front - a match
  watched on another screen - and the keys still need the game window. It applies at once; off (the default) both
  count only while the game is in front, as before. `data\panel.txt` keeps it as `pad_background=on`.

### Fixed
- After a manager transfer, the FORMATION board drew the OLD club's lines between your players, and the CLUB CARD
  panel showed the old club (with "transferred"), until the next start - while the game, rightly, drew the new club's
  (a new club has none yet). The panel now follows the new club's card from its first save (`code\helpers\panel.py`).
- UNDO SETUP left the kit's files in the game folder once a start had written its own lines (the seat, the server's
  address) into the two settings files; it now compares them without those lines and takes them back
  (`code\setup.py`).
- Signing in opens only the sign-in page of the server this PC was told to use: an answer naming any other address
  or kind of link opens that server's own page instead (`code\online\account.py`).
- The game hook refuses a message batch whose record runs past the batch's own size, before reading it
  (`source\hook\wholemsg.h`).
- For hosts, SEND LOGS' inbox: an address's hourly limit counts only the uploads it keeps (a refused or cut-off one
  costs nothing, and uploads sent at once from one address cannot pass the limit together), and an upload that
  trickles is cut after 40 minutes, so slow senders cannot hold every slot (`code\server\log_inbox.py`).

## Kit 9 - 2026-11-07

### Changed
- More of the game in English, drawn like Sega's own lettering (the glowing titles by Codex's image tool, measured
  into the boxes of Sega's Japanese; 0 pixels changed outside them): the mode select screen (MODE SELECT, ARCADE,
  NATIONWIDE, ENTER), the team entry badge (ENTRY / NO, ENTRY / OK), the club house title (TEAM MANAGEMENT),
  ABILITY and SPECIAL before the stars in the Meeting Room, the placing on the prize screen after a league match
  (1ST to 8TH), and WRITING beside IC while the club card is written.
- Title Data says GF beside GA: Goals Scored did not fit its box.

### Fixed
- Club and manager names typed in the game were kept in wide letters, so each space showed double
  (`Fut  Bul  95`). Each time PLAY starts, it now puts them into normal width on the club card
  (`code\cards\edit.py`); a club card it cannot read is left as it is.
- The six team stats round the radar on the starting line-up before a match stayed Japanese: the seat draws them
  from its own sheet (`client_game\BGM_PlayerListFormation\BGM_PL_Base_a.dds`, white, and gold for a value at its
  highest), which had no English yet. They now read OFFENCE, CONTROL, SPEED, TACKLING, POWER, DEFENCE as on the
  radar's other screens. The projector folder's copies of that screen got English too
  (`projector\PBGM_Formation\0809_PBGM_Formation.dds`, and its `SCM_Parameta_max.dds`, which was still set to the
  archive way - switched off since it stopped the game reading club cards).

## Kit 8.5 - 2026-10-24

### Added
- Hosting needs no website. A server you host keeps its own accounts and cards: `PLAY.exe server` runs its card
  bank (TCP 20060 - let it in too), with wccf.online's rules - 11 white cards to start, a card for each finished
  match, the club card kept and checked after each match. Players sign in on the server's own page with a name and
  a password. Before, ONLINE asked for a wccf.online sign-in on any server, and only the community server could
  give cards. The host can change the rules (data\card_rules.json) and look after accounts (README, ONLINE).
- The code behind the cards is in the kit: `code\server\card_bank.py`, and wccf.online's own
  (`source\website\wccfgame.php`).
- The keeper for hosts: `PLAY.exe keeper on` starts your server again when Sega's server program crashes, freezes or
  stops letting players in - the community server's keeper (`code\server\keeper.ps1`), only while your PC hosts.

### Changed
- Better cards come more often: 5% better than black (was 2.5%), plus 0.25% for every match since your last one,
  and a card you already own does not come again while another of its kind is left. The same on wccf.online
  already (since 2026-10-23).
- Each server tells your PC where to sign in, and your PC keeps one sign-in and one online club per server: your
  wccf.online sign-in never goes to another server. A server from before this kit: wccf.online, as before.

## Kit 8.4 - 2026-10-20

### Fixed
- Online matches could fall back to the computer when old match sockets kept sending keepalives. The client now
  retires sockets on close, keeps opponent addresses per socket generation, and refreshes only the current match
  socket. The server no longer lets a historical socket's hello move or prolong a live data route.
- The separate opponent wait is extended for online play, including cabinet restarts without SETUP. It remains
  bounded (nominally 30 seconds); local play retains the original value. Startup, version and synchronization
  guards remain in place. Both players need the updated kit: the first one to give up ends the connection for both.
- The projector's fullscreen double-click checks both timing and pointer position. Separate quick clicks and
  a click pair interrupted by a focus or fullscreen change no longer toggle it accidentally.

### Added
- A resizable projector window for a second monitor. The picture keeps its shape with black bars; F11 or a
  double-click fills its monitor without a frame. Esc, F11 or another double-click restores the window. Seat 1
  keeps playing while the projector is in front.
- Timestamped socket, routing, error and traffic-gap diagnostics, plus the game's existing fallback reason and
  progress state, so a lost match can be traced independently of the server ping meter.

## Kit 8.3 - 2026-10-19

### Added
- Online, every player's PC shows the projector again. The server runs a projector relay (TCP 20031, started by
  `PLAY.exe server`; a server must let that port in too): it holds the server's one projector connection and passes
  the big screen to each player's projector, and a player who joins mid-match gets that match's start first. The
  projector starts muted, as on THIS PC. SETTINGS > VIEW > SHOW PROJECTOR (on unless switched off) chooses it for
  this PC; a server from before the relay gives no projector, as before. A slow PC's projector skips frames to
  catch up and never slows anyone else.
- Online, a projector that loses the server comes back by itself. Before, it sat on "Error 3000 - WCCF CONTROL NOT
  FOUND" for good. Now its link waits out a drop of up to about 2 minutes, as the cabinet's does; past that, the kit
  closes that projector and opens a fresh one (after 10, then 30, then 60 seconds; three tries), which shows the
  next phase. Your cabinet is never touched, and a projector whose window you closed stays closed.
- Online, SETTINGS > OPEN / CLOSE PROJECTOR (beside RESTART NOW; click it twice): close the projector now, or open
  a fresh one, also after you closed it or the automatic tries gave up. Your cabinet plays on. RESTART NOW after a
  change to SHOW PROJECTOR starts everything again, so the projector comes or goes at once.

- SETTINGS > VIEW > GRAPHICS, a page of video settings for the game itself (as an emulator has). PRESET sets the
  rows at once: LOW (a slow PC or laptop), ORIGINAL (the game as the arcade), HIGH and ULTRA (a strong graphics card,
  a 4K screen); CUSTOM lights up for any other mix. AT ONCE: TEXTURES GAME / 4x / 8x / 16x (sharper pitch lines at a
  slant) and an FPS counter. NEXT START (RESTART NOW applies them; the projector on this PC at PLAY.exe's next start):
  ANTI-ALIAS GAME / OFF / 2x / 4x / 8x (8x only where the graphics card can, else the next level down), SHADOWS
  GAME / LOW, MOTION BLUR GAME / OFF; anti-alias OFF, shadows LOW and motion blur OFF help a slow PC. The hook changes
  each only on the original code and says so in its log.

### Changed
- Closing the projector's window no longer stops the game, on THIS PC or online: seat 1 plays on, nothing else
  stops and no report is sent. THIS PC's server no longer waits for the projector before a round, so a closed
  projector never holds the next round up. Closing seat 1's window still ends the run on this PC, the projector
  with it - online that is only your PC.
- The seat's window is DPI aware: on a scaled screen (150%, a 4K one at 200%) Windows no longer stretches it, so the
  panel's text stays sharp.

### Fixed
- A cabinet restart waiting behind a stop could start a cabinet after the run had ended, without its server or
  play mode. It now checks the run again after its wait and leaves a stopped or replaced run alone.
- Online: a short internet drop in the middle of a match ended in "Error 3000 - WCCF CONTROL NOT FOUND", and the
  game never came back. Three things gave up on a quiet link: Windows (after ~24 s), the game (30 s without word from
  the server) and the server (~36 s without word from the PC). Now the link waits out a drop of up to about 75
  seconds instead of being cut; a longer drop is still cut, as before (after ~2 minutes). Needs both halves: this
  kit on your PC, and the same on the server.
- English: the yellow lines at the bottom of the screen were still Japanese. INSERT CLUB CARD
  (クラブチームカードを挿入してください) is new lettering made to match Sega's own lines below it; INSERT COIN(S) and
  PRESS START BUTTON are Sega's own English lines, copied from the same picture of your copy as SETUP puts the English in.
- English: the hexagon's white words on View Data (Kit 8.2) had a faint see-through rectangle round each word (at
  most 4% dark, left over from making them); gone.
- SETUP on a game that another copy of the kit made English (a new kit unzipped into a new folder, the old one
  still holding Sega's originals) said "client_Release.exe is not Rev D", as if the game were wrong. It now says
  what happened and what to do: update the old kit folder with UPDATE, or press JAPANESE there first, then set up
  in the new one.
- English: a cup your club IS in said "Not available" (Sega's own European English for five lines of the entry
  screen and the projector's schedule), so cups looked locked. They say Entered (出場確定), Requested (出場申請中) and
  Competing (出場中) now.

## Kit 8.2 - 2026-10-16

### Added
- SETTINGS > GAME TEXT has ITALIANO too (ENGLISH, ITALIANO, JAPANESE), done at the next start as SETUP.exe's GAME
  LANGUAGE does - before, Italian was only in SETUP.exe. NOW's GAME TEXT line says Italian when the game is in
  Italian (it said English).

### Fixed
- English: the six team stats round the hexagon (OFFENCE, TACKLING, SPEED, POWER, CONTROL, DEFENCE - the white ones
  on the menu's View Data and the gold ones) and the menu's button names under Manager License (OK and BACK, beside
  KEY) were still Japanese. Their English lettering was made to match Sega's - an image tool drew it from Sega's
  pictures, then it was measured against them: the same places, sizes and colours, nothing else in the pictures
  changed. The kit's hook gives them to the game as it loads Sega's pictures, so the game's files do not change.
  After UPDATE, say yes when SETUP offers to put the English in again.
- English: TEAM TRAINING's PRESSING was called "Possession" - Sega's own European English for プレス, the training that
  presses to win the ball back (its line under the menu said so). Possession is what CONTROL means on the hexagon.

## Kit 8.1 - 2026-10-16

### Added
- Your formation on your wccf.online profile: online and signed in, after each match the website keeps (the club card
  save it already gets), the kit also sends the cards on your table and where each stands, so your profile shows the
  formation you play on its FORMATION board picture - with the bench, each starter's rating for his spot and your
  club's links. Only a table of cards your account owns is taken; an empty table is never sent, so your profile
  keeps the last one.

### Fixed
- English: the message after every session ("Ejecting your Club Card") broke "you" across two lines - the game wraps
  a line that is wider than its box, even mid-word. It and 11 other card warnings that ran wider than their box are
  written to fit now (the box taken as wide as Sega's own Japanese line); none has more rows than before. After
  UPDATE, say yes when SETUP offers to put the English in again.

## Kit 8 - 2026-10-16

### Added
- DREAM TEAM: SETTINGS' PLAY ON has a third choice, DREAM TEAM (or `PLAY.exe remote ADDRESS dream`). It plays on the
  server with your PC's own club card and any card from the CATALOGUE, without your wccf.online account: no cards are
  earned and nothing goes to the website. In friendly rounds a DREAM TEAM club is paired only with other DREAM TEAM
  clubs, so players with any card never meet players building their club from the 11 white cards there. League and
  cup rounds can still pair DREAM TEAM and ONLINE players (the game pairs those by division place and bracket).
- Positions on the FORMATION BOARD: point at a card (on the pitch, or in the CATALOGUE) and the pitch dims a little
  and glows where he plays well, from his card's own 16 role ratings (pale yellow for a few points, deep orange for
  a 10); each card on the pitch has a tag with his rating for the spot he stands in ("CB 10": the number green for 8
  or more, yellow for 6-7, red below), and it follows a card you drag, so you can find the spot that suits him. The
  lines are the game's own, read out of the game: FW from 25 m past halfway, MF down to 15 m inside your half (the
  board's darker band), DF below, and the game's keeper box - so a tag turns from a midfield role to a defence role
  exactly where the game's own colour does. Which role a spot means inside a line is the kit's reading (FW: ST/PP,
  then SS by the MF line; MF: BT/OH, CH, then DH by the DF line; DF: WB/CB, CB/SB, SW/LIB), the same as on
  wccf.online's squad builder; a spot reads the same as its mirror on the other wing.
- Names and links on the FORMATION BOARD: each card has its player's name under it (on the pitch and on the bench),
  and your club's links are drawn between the cards on the pitch as the game draws them - a thin white line from a
  link of 151, a thick white line from 201, gold at 255. They are read from your club card (the CLUB CARD panel's
  view), so a club that has not built a pair up yet shows no line for it, as in the game.

### Changed
- The roles have Sega's own names now, as the game keeps them (ST striker, PP post player, WG wing, SS shadow
  striker, BT behind the top, OH offensive half, CH centre half, DH defensive half, SH side half, WB wing back,
  SB side back, CB centre back, STP stopper, SW sweeper, LIB libero, GK goalkeeper); the CATALOGUE's pane shows the
  full names. The guessed names before them (CF, TM, OMF, CMF, DMF, SMF, CVR) still work as search words; "sw" now
  finds sweepers (it found liberos).
- Hosting a server: random pairing in a free round now pairs two clubs whose matching values are at most 6500 apart
  (was: any two). Every real club seen so far is within 4,050 of every other, so ONLINE players still meet each other;
  a DREAM TEAM club reports the top value, 16383, so it meets only DREAM TEAM clubs.

### Fixed
- The FORMATION BOARD's "+ CARD" (and a new club laid out by the kit) put its two forwards inside the game's own MF
  line, so the game played them as midfielders. The forwards now stand in the FW line, and the midfield at halfway.
- Hosting a server: a player who switched from ONLINE to DREAM TEAM with RESTART NOW had the DREAM TEAM session's
  first two reports sent to wccf.online as his account's: the server kept counting a seat for two minutes after it
  was freed, even once the same seat was taken again without a sign-in. A seat given again now stops counting the
  account that sat there at once (and a second account at that address is no longer "cannot be told" meanwhile).

## Kit 7 - 2026-10-15

### Added
- Online: a wccf.online sign-in, the way a TV signs in. Before joining a server, PLAY shows a short code (in its
  window and in a small Windows box) and opens wccf.online in your browser; log in there - or register - and approve
  the code, and the game carries on by itself. This PC stays signed in (`data\account.json`; never sent with SEND
  LOGS). It is the first step of linking the website and online play: a wccf.online account to play online.
- Hosting a server: the seat desk checks each PC's sign-in with the website and its log says who sits where. Sign-in
  is optional until the host puts a file `data\require_signin.txt` on the server; then a PC that is not signed in is
  told so, and kit 7 plays on its own PC instead and says why. If the website cannot be reached, signed-in PCs are
  let in anyway. A signed-in kit 7 still joins servers that have not updated (their seat desk does not know sign-ins:
  it asks again without one).
- Online, signed in, you play with your account's own club - a fresh start, separate from the club cards on your PC
  (those keep playing on your PC). A new account gets 11 white cards (1 GK, 4 DF, 4 MF, 2 FW); the CATALOGUE then
  lists only the cards your account owns, and the first time they are laid out on the table so the game's own Club
  Make builds your club from them. The club card is kept in `data\save\online\`. YOUR CARDS, NEW CLUB CARD and CLEAR
  BAD ENDINGS are off for the online club, and no card is shown after a match there yet.
- Every finished online match earns a card. The server sees the match end (the game's own end-of-match message) and
  tells wccf.online; the website draws the card - 2.5% better than black, otherwise 70% white and 30% black - and
  adds it to your account (a card you already own counts as a copy). After the locker room the game shows it - NEW
  CARD - and it is in your CATALOGUE at once. Only servers wccf.online knows give cards (hosting: a secret from the
  website owner in `data\server_name.txt` and `data\server_secret.txt`).
- Your online club card is kept on wccf.online: each save goes up after the match (never mid-match), and each online
  start takes the website's latest - so your club is the same on any PC, and a copy edited on a PC is not taken. A new
  online club starts on a blank card with an id of its own. If the website cannot be reached, you play with your PC's
  copy, and it goes up after the next match.
- Online play needs your wccf.online sign-in and your online club. Without them (not signed in, or the website cannot
  give you your cards the first time), PLAY plays on your PC instead, with your own club cards, and says why - your
  other club cards never go online.
- When your online club's contract ends (after 100 matches, as on the arcade), put the card in again: the game moves
  your manager to a new card and you make a new club on it. wccf.online keeps the new card from its first match, and
  the old club is kept on your PC (`data\save\online\...\transferred\`) - the game will not play it again.
- SETTINGS shows your wccf.online account (ACCOUNT, under NOW) with SIGN OUT: two clicks, done at the next start
  (RESTART NOW or PLAY). The website then no longer accepts that sign-in, and the next online start asks for a new
  code.

### Changed
- Hosting a server: in a round where clubs are free (no league or cup match of their own), any two free players are
  now paired with each other at random, whatever their clubs' strength - the game's own rule paired only close
  strengths and gave the rest computer clubs (`MATCHING_PARA_FM1=20000` in the server's settings, written by SETUP;
  the server takes it at its next start). The game still keeps two players apart for about 10 rounds after they met
  at random, and the league and cups pair as before: to play a friend again, use ARRANGE FIXTURE in a free round.
- The game's red notice "This cabinet is offline. Network features cannot be used." now says what is true: "Sega's
  network is closed. No nationwide play or rankings." (in Italian too). The old words made players on a community
  server think they were not connected. It shows the same on your own PC, so it does not name a server. New words
  need the English (or Italian) put in again: after UPDATE, SETUP offers it.

### Fixed
- The buttons no longer stop working for the rest of a session. If the kit's I/O board stand-in paused for about 4
  seconds (two of the three pauses seen began as it wrote a file; the cause is not certain), the game marked the
  board broken and never read a button again until it was closed - a card session then ended badly. The kit now
  switches that mark off as the game starts, drops the stand-in's late answers (after a shorter pause every press
  stayed late until the game was closed, and later each pause made it later still), and the stand-in answers without
  ever waiting for the disk. Checked in the real game: after a 6-second pause the buttons work at once.
- In English (and Italian), the bar under the screen between matches now says "Please wait for the next match"
  ("Attendi la prossima partita") where it was Japanese. The kit's hook hands the game an English picture as it loads
  Sega's, at Sega's size and with its reflection; no game file is changed for it (the English pictures that were added
  to the game's archive stay off: with them the game gave club cards straight back). After UPDATE, say yes when SETUP
  offers to put the English in again.
- Online: two signed-in players in one house (one internet address) now each get their cards and keep their club
  saves. The server could not tell them apart and sent nothing for either; kit 7 now tells the server which club card
  it plays, and the server matches it with the card in each match. (A server must update too; an older one is asked
  again without the card.)
- Building the kit's programs (`source\build.ps1`) in a folder whose path has a space in it.
- Hosting a server: a match between two players no longer falls back to a CPU match when a player's router gives the
  game a new port as the match starts. The relay took the new port for a stranger and held the seat for 30 seconds,
  so the game gave up ("Network disconnected. Switching to CPU match."). The same address on a new port is now taken
  at once; another address is still refused while the seat is in use.
- Closing the game normally no longer sends its logs to the server as a run that went wrong. As the game ended, the
  panel sometimes saw the server link go and wrote it as lost; now nothing is written once you have closed the
  window. A link lost while you play is still written, and still sends the logs.

## Kit 6 - 2026-10-11

### Changed
- Online: no PC gets the projector any more. The first player to join used to run it as a second window; now every
  PC runs only its own cabinet. The seat desk always answers `PROJECTOR 0` (kit 5's PCs follow that too), and
  `PLAY.exe server` sets the server's `WAIT_PROJECTOR=0` - with 1 it would never start a round with no projector
  connected. A projector box that joins by itself still works; it catches up at the next round. `PLAY.exe local`
  keeps its own projector.
- A start compares the game's copy of the hook (wccfk.dll, in the game and in seat1\) with the kit's own and sets
  the game up once if they differ - a newer kit unzipped over this one by hand no longer starts the old hook.
- Hosting a server: the server program now gets the players' messages only whole. Over the internet a message can
  arrive in pieces, and Sega's code for putting pieces back together is broken - the most likely cause of the server
  crash that cuts every player ("WCCF CONTROL NOT FOUND", Error 3000). The kit's hook (wccfk.dll) now holds the
  pieces and hands the server each message only once all of it is there; bytes that cannot be a message are skipped,
  and nobody is disconnected for them. WCCF_WHOLEMSG=0 turns it off. The crash was not reproduced on purpose, so this
  is the likely cause removed, not a proven fix; the keeper's restart stays the safety net.
- Simpler folders. The kit's Python is in `code\` (was `scripts\`); every program, the panel included, is in
  `programs\` (was `bin\` and `overlay\`); the panel's picture is in `art\`; the English tables are in `languages\english\` (one folder per language); the catalogue and card pictures SETUP
  makes from your game are in `data\cache\`. Updating from an older kit and pressing set up moves your catalogue and
  card pictures over (no waiting for them to be made again) and removes the old kit's leftover files and folders -
  anything of yours in those folders stays. Inside `code\`, the kit's Python is in plain folders with plain names:
  `cards\`, `hardware\`, `online\`, `server\`, `helpers\` (`_keys_seat1.py` is now `hardware\keyboard.py`, and so on).
- Updating from an older kit by unzipping it by hand (or saying no to "set up now?") is fine: the first PLAY sets
  the game up for the new helper by itself, as SETUP would, instead of starting the old one Windows Defender deletes.
- The kit's helper no longer gets deleted by antivirus. It used to sit beside the game pretending to be a Windows
  file (`winmm.dll`), which is how some malware sneaks in - so Windows Defender flagged and deleted it, and the game
  would not start. Now the helper has its own honest name (`wccfk.dll`) and SETUP simply points the game at it (a
  tiny, exact change it can undo). Turning English on or off keeps it. Nothing else about your game is changed.
- Fewer things that look suspicious to antivirus: the panel no longer writes screenshots of the game to disk
  (`wccfpanel_frame.bmp`, `wccfpanel_atlas.bmp`), the scene helper no longer runs `tasklist`, and SETUP now also
  removes the two old files Windows Defender flagged (`overlay\inject.exe`, `bin\logowin.exe`) when you unzip a new
  kit by hand.

### Added
- ITALIANO in SETUP.exe's GAME LANGUAGE (and `english.py on it`): the game in Italian. Each line comes from this kit's
  Italian (`languages\italian\screen_text.tsv`, 4,477 lines), else Sega's own Italian of the older European WCCF
  (`languages\italian\sega_rstring.tsv`, 2,705 lines with the same Japanese), else the kit's English - never
  Japanese. The game's font has no accented letters, so the Italian writes them with an apostrophe (perche',
  citta'). Player and CPU team names are the English ones; money stays in dollars. The SETTINGS panel still offers
  only ENGLISH and JAPANESE.

- Every crash of the game, the server or a match engine leaves two memory snapshots in `data\dumps` (debugger.py):
  a lean one (every thread's stack and the memory it points to - about 1 MB, 90 KB zipped) and a full one (also the
  program's globals - 3.5 MB for the server, 36 MB for a cabinet), the newest 5 of each. The report printed at a
  crash says where; the snapshot holds what is needed to find why. Tested: `source\test_crash_dump.py` crashes a
  program on purpose under the real launcher.
- The cabinet's link to the server is watched all the time (wccfpanel.dll): `data\logs\server_link.txt` gets a dated
  line when it comes up and when it drops - before, nothing recorded the player's side of an Error 3000.
- Online, a run that ended badly (a crash, or the server link lost) sends this PC's logs to that server's log inbox by
  itself, with the newest lean snapshots and a `report.txt` saying why - what SEND LOGS sends: never the club card,
  names on the PC blanked (in a snapshot, with as many underscores, so it still opens). A server out of reach: kept
  as `data\report.pending` and sent at the next join. `auto_logs=0` in `data\panel.txt` turns it off. Tested on a test
  server: a killed seat (sent at once), a dropped server (kept, then sent at the next join).

### Fixed
- A stop no longer loses the end of a cabinet's debug log (`data\logs\_dbg_client_seat1.txt`): the launcher kept it
  in memory and a stop ends the launcher at once - after an Error 3000 the file was empty. It is now written
  whenever the game is not waiting on it, so SEND LOGS carries the cabinet's side too.
- English: the players' full names (the card name, e.g. Mahamadou DIARRA) were still in katakana; they now use
  Sega's own Latin spelling, accents dropped, like the short names. The second katakana full name stays: the game
  looks player partnerships up by it (`partnership.bin`).
- English: the last 22 Japanese lines a player can meet - the win/loss/draw marks on the manager's career record
  (W, L, D), the weekdays Monday to Saturday, and 12 supporter-group words (Heroes, Stars, Samurai, Tigers, ...).
  7,200 lines are now in English; only the debug menus stay Japanese.
- `english.py check` names the screen lines still in Japanese, so a gap shows without a survey.
- Not in this kit yet: the six team stats around the hexagon and OK / BACK redrawn in English (and Italian). The
  redrawing works, but with the redrawn pictures in the game's archive the game gave every club card straight back
  instead of reading it - so it is switched off, and those pictures stay Japanese. The code is kept for a fix
  (`WCCF_PICTURES=1` turns it on to test one).
- The game no longer refuses to start just because the card CATALOGUE has not been built. The catalogue is only the
  panel's card browser; now the game starts and only the catalogue is empty (SETUP rebuilds it).
- The card-overwrite switch (SW1) no longer has a key by default. On Sega's card-recovery screen SW1 means "write
  the backup over your Club Card", and it used to be the `8` key - one stray press could roll your card back. SW1
  and SW2 now have no key unless you set one in KEYS.
- Closing the game during a manager transfer now warns you too. When your contract ends and the game is making your
  new club, closing the window used to close with no warning and cost that new club a bad ending - the warning only
  watched your old card. Now it (and the SETTINGS > RESTART NOW gate) watch both cards.
- The game no longer fails to start because a log file is open. If something is holding a file in the logs folder
  (an antivirus, or you viewing a log), the kit sets that folder aside and starts anyway, instead of failing every
  time until the file is released. (`source\test_rotate_logs.py`.)
- Online: your live match can no longer be hijacked. The match relay now treats a seat as belonging to the address
  that holds it, so a stranger sending "I am seat n" from somewhere else is ignored while you are playing. Before,
  anyone could redirect another player's match to themselves and drop them to a CPU game. (`source\test_relay.py`.)
- Online: a brief network blip no longer loses your seat. The kit now reconnects to the server's seat desk and
  re-claims the same seat; before, one missed reply ended the hold for good and the server freed your seat under
  the running game. (`source\test_seat_lease.py`.)
- Online: two PCs can no longer land on the same seat. If the server's seat desk was slow or gave an odd answer,
  the kit used to start on seat 1 anyway - so a second PC could take seat 1 and one of them never got into the game.
  Now it only plays "as before" when a server genuinely has no seat desk; otherwise it stops with a clear message
  and offers local play. (`source\test_take_seat.py`.)
- A long game is no longer force-closed. Before, any session was killed after 12 hours even in the middle of a
  match, which costs your club card a bad ending. Now a run ends only when you close the game window.
- Your club card can no longer be lost to a busy file. When the card cannot be saved to disk because something else
  (an antivirus scan, a backup tool, a search indexer) is holding the file, the kit now keeps your newest card in
  memory and tries again - the card on disk stays your last good one. Before, it would write the card straight over
  the file as a last resort, which could leave a half-written, unusable card.
- A damaged or wrong-size card file no longer locks you out. The game now still opens with a new blank card (so you
  can use CLUB CARD), and your unreadable file is kept safe as a `.bad` copy so it can be recovered. Before, the game
  would simply fail to start, with nothing on screen to say why.
  (The card reader now has an automated test for both - `source\test_icc_reader.py`.)

## Kit 5.5.1 - 2026-10-10

### Fixed
- A plain PLAY.exe start went online no more: Kit 5.5 played on this PC (its own server and projector) even with
  SETTINGS > NEXT START: ONLINE. play.py used the name PANEL for both data\panel.txt and overlay\wccfpanel.dll, so
  it read the dll as the SETTINGS file - ONLINE, the club card choice, the English change and the card fix were all
  not seen. check.ps1 now checks it.

## Kit 5.5 - 2026-10-10

### Added
- Free play: the game's own FREE PLAY is switched on in seat 1, so no coin is needed anywhere - including the
  two-choice screen after a cup match that PRESS / SHOOT decide, where START's coin did not help. The key driver
  still puts a coin in on START, in case the panel is not loaded.
- When a contract ends, the game's own manager transfer works: put the card in again after the last match, and the
  card reader stand-in puts a blank new card beside it, as if two cards were stacked on the arcade's reader. The game
  moves the manager (name, salary, level, record, titles, division) to the new card and you make a new club in Club
  Make. At the next start the new club is in the slot and the old card goes to YOUR CARDS as "CLUB - transferred"
  (the game will not play it again: no PLAY THIS CLUB for it). The CLUB CARD panel says when a contract has ended.
- SETUP.exe is a window: the game folder (BROWSE, or drag it onto the window or onto SETUP.exe) with SET UP /
  REPAIR and UNDO SETUP; GAME LANGUAGE, ENGLISH or JAPANESE (what ENGLISH.exe did); and UPDATE, the kit's releases
  and test builds on GitHub. UPDATE downloads the one you pick and copies it over the kit folder - data\ (club
  cards, keys, settings, logs) is never written, nothing is copied while the game runs - removes the files the old
  kit had and the new one does not, then offers setup again (and the English, if it is on). The scripts' output shows
  in the window. Its words are English, or Italian or Japanese when Windows is.
- PLAY.exe says when a newer kit is out, and SETUP.exe marks it "(newer)" and says so: a release only, never a test
  build. PLAY asks GitHub while the game starts and waits at most 3 s more for the answer.
- A player card after each match, as the cabinet's dispenser gave one (a test): when a match ends with its
  locker-room save, a window shows a card drawn from the catalogue - 2.5 % a card better than white and black
  (RARE, LEGEND, ALL TIME LEGEND), else 70 % white (REGULAR) and 30 % black (SPECIAL). Only shown: nothing is added
  to the club card. A click on it shuts it; it shuts itself after 20 s.
- CATALOGUE: the search takes several words, and a card must match each one: a name, club, country or season
  (`milan 2004`), a line (`fw`) or a role (`dmf`: cards rated 8 or more in it). `brazil fw`, `italy cb`.
- CATALOGUE: the card's pane lists the three roles the card suits best, out of 10 (`ROLES  DMF 10  CMF 7  CVR 5`):
  the game's own numbers (the player record's first 16 hidden values); the role names are inferred from the players
  rated 10 in each.
- FORMATION BOARD: resting the mouse on a card on the table (the big card) also shows its name, line, total and roles.
- SETTINGS > LOGS: SEND LOGS (click twice) sends this game's logs to the server you play on and shows a short code
  to post in Discord with what went wrong. Never the club card; the Windows user name and PC name are taken out.
- The kit's version (`KIT 5.5`) at the top right of the game, under the ping meter when online -
  `version.txt` in the kit (`kit-5.5`), written when the kit ZIP is made.
- Logs: older runs are no longer deleted. `data\logs\previous` is still the run before; the runs before it are
  zipped into `data\logs\archive` (about the last 200 MB, the oldest go first).
- The kit ZIP holds version.txt (which kit it is) and files.txt (every file it ships), for UPDATE.
- Server: a box that only shows the projector (a stream box) can be kept out of the game until a player is in it -
  put its address in `data\hold_projector.txt`. The seat desk then holds that address off TCP 20002 with a Windows
  firewall rule and lifts it as soon as a player joins; "HOLD" tells the box whether it is held. On the shared server,
  runs where the stream box was the first in let almost no players in afterwards (6 runs); runs a player joined first
  let everyone in (3 runs). Other servers: no file, nothing changes.
- Server: the log inbox (`scripts\_log_inbox.py`, TCP 20050) keeps those logs in `data\player_logs`: at most 8 MB
  an upload, 6 an hour from one address, 1 GB in all (the oldest go). A server must now let in TCP 20050 too.

### Changed
- bin\logowin.exe is gone: The kit's stand-in for Sega's logo window - a program without a window that waited for
  the server to end - was what a player's Windows Defender flagged. The kit's winmm.dll now answers the server's
  start of logowin itself: the message still goes to logowin_messages.txt in the game folder, and nothing runs.
  SETUP puts Sega's logowin.exe back (kept as logowin_sega.exe); an update removes bin\logowin.exe.
- The panel is loaded by the game itself: the kit's winmm.dll, which the game already loads, loads wccfpanel.dll
  3 s after the window is up, for seat 1 and the projector. overlay\inject.exe, which wrote it into the running game
  from outside (VirtualAllocEx + CreateRemoteThread, a method antivirus programs watch for), is gone; an update
  removes it.
- The formation board shows a card big after the mouse rests on it 3 s (was 8 s).
- The BACK button is gone: it pressed nothing, and in the game the blue KEEPER button goes back.
- The COIN button is gone: play is free (above). KEYS still lists COIN, for a key or a real coin switch.

### Removed
- ENGLISH.exe: SETUP.exe's GAME LANGUAGE does the same. SETUP.exe removes it, and the .bat files of kits before 5.4.

### Fixed
- The key driver could end when its input file stayed busy (an antivirus scan, for one): every key and controller
  button dead, the last one held, the game going on by itself. A possible cause of the freeze reported in team
  training and the locker room (not confirmed). It now tries again on its next round; if it ever stops anyway,
  `data\logs\keys_crash.txt` says why.
- On a PC that had been on for more than 24.8 days without a restart, the card dispenser fix ("You are owed N
  Player Card(s)" kept at 0) never ran, nor did the player card after a match: their once-a-second / every-2-s
  timers started from 0 and never came round. They now count from the moment they start.
- Server (seat desk): after a server restart, a game that rejoined by itself kept its old seat while the desk thought
  that seat was free, and gave it to the next player - who was never let in (seen on the shared server: 4 tries in 12
  minutes). The desk now reads who is in the game and never gives a seat, or the projector, that another PC is
  using; the same PC can take its seat back.

## Kit 5.4 - 2026-10-09

### Added
- CLUB CARD: CLEAR BAD ENDINGS (click twice) sets the card's bad endings back to 0 at a restart, after a backup.
  Trade rights or money the game already took stay as they are. If it cannot be done, the kit says so and the game
  starts anyway. `scripts\edit_club_card.py` changes any other field.
- CATALOGUE: COUNTRY and CLUB filters (top right of the catalogue): a list of every country or club, A to Z, with
  its number of cards; typing narrows it, ANY clears it. On the card under the mouse, SAME CLUB and SAME COUNTRY
  show its clubmates or countrymen (a second click clears). The stats pane now shows the card's country too.
- Hosting a server: when the crash guard cannot catch a crash, `data\logs\run_server.txt` now says why
  (`MSGPARSE guard stepped aside: ...`, with what it found) - please share that line.

### Changed
- The README, the GitHub page and SETUP's messages speak of your own copy of the game: the kit does not include the
  game, and no longer names any download of it.
- `PLAY`, `SETUP` and `ENGLISH` are programs (`.exe`, written in Rust: `source\launcher`) instead of `.bat` files,
  used the same way. Updating from an earlier kit: delete the old `.bat` files.
- Quitting is closing the game's window. `STOP` is gone: closing seat 1's (or the projector's) window ends the game
  and everything the kit started with it. During a match the first close only warns (the card would get a bad
  ending); a second close within 8 seconds quits anyway. A hosted server (`PLAY.exe server`, no window) and a stuck
  game: `PLAY.exe stop`. A game window that goes by itself (a crash, not a close) stops nothing else while another
  game window runs: the projector keeps running (`data\logs\run_ended.txt` says so).

### Fixed
- Closing the game's window left the game itself running without a window, and with it the server, its match
  engines and the kit's helpers, hidden, for up to 12 hours. Now everything stops (`data\logs\run_ended.txt`). A
  server started on the same PC with `PLAY.exe server` keeps running for the other players.

### For developers
- The kit is built from this repository's source by GitHub Actions (`.github\workflows\kit.yml`): every push and pull
  request builds every program (`source\build.ps1`), runs the checks that need no game (`source\check.ps1`) and packs
  the kit zip (`source\package.ps1`); a `kit-*` tag drafts a release with it. Git holds the source, not the built
  programs.
- `source\package.ps1` reads the kit zip back and fails unless every program is in it (`PLAY.exe`, `SETUP.exe`,
  `ENGLISH.exe`, `bin\`, `overlay\` and `python\python.exe`). A `kit-5.4` tag makes `WCCF-2010-11-kit-5.4.zip`.
  A run's download on GitHub is that ZIP itself, no longer a ZIP around it, and CI checks the downloaded file too.
- Test builds for players: Actions > Kit > Run workflow with a tag like `kit-5.4-test1` publishes a pre-release with
  the ZIP (a public download).
- A `kit-*` tag's draft release carries its notes (`.github\release-notes.md` and the kit's CHANGELOG section); it is
  refused when CHANGELOG.md's newest heading is not that kit.
  Without pushing a tag: Actions > Kit > Run workflow on main with the tag (`kit-5.4`) under "release" - CI makes
  the tag on main's commit once every check has passed, and drafts the same release.

## Kit 5.3 - 2026-10-08

### Fixed
- Hosting a server: the crash guard added in 5.2 only caught one form of the "WCCF CONTROL NOT FOUND" (Error 3000)
  message-handling crash (an out-of-bounds read). A live crash showed the same bad message can also blow up in a
  memcpy (an out-of-bounds write) a bit deeper in the same code. The guard now catches **any** fault that happens
  while that message-reassembly function is running and drops the one bad message, so the server keeps going. For
  hosts only; players who just join need nothing. (Sega's server can crash in other, unrelated ways too - this
  covers the common message-handling one; keep a way to restart the server if it ever stops.)

## Kit 5.2 - 2026-10-08

### Fixed
- Hosting a server (`PLAY.bat server`) survives a rare crash. The server could drop with "WCCF CONTROL NOT FOUND"
  (Error 3000) on every cabinet at once while players were setting up a match - an out-of-bounds read in its
  message handling. A guard now catches that exact fault, drops the one bad message, and the server keeps running.
  On by default when hosting; players who only join a server never saw this and need nothing.

## Kit 5.1 - 2026-10-08

### Fixed
- The formation board could hold another club's cards after you switched clubs. Each club card now keeps its own
  board: the table you set up moves with the card (a `.board` folder beside the card file). Switch clubs in CLUB
  CARD and the table you left for that club comes back; a club played for the first time gets its squad laid out
  in a 4-4-2 with the substitutes on the bench. A table that belongs to no card is kept in
  `data\save\boards_unknown`, never thrown away.
- YOUR CARDS: with more clubs than fit, the rest could not be chosen. They are now in pages (`< PREV`, `NEXT >`, or
  the mouse wheel).

## Kit 5 - 2026-10-07

### Added
- Ping meter when you play online: bars and "80 ms" at the top right, above the game - green under 100 ms,
  yellow under 200, red above. It is your trip to the server; against another player, theirs adds to it.

### Changed
- Switching club cards (and RESTART NOW, when the server and the language stay the same) restarts only your
  cabinet: the projector keeps running and never has to sync again.
- Hosting a server (`PLAY.bat server`): it runs for 32 days instead of 12 hours, and waits for a projector to join
  before its first round.

### Fixed
- English: Prize Money on the fan event and golden age (all titles won) screens is one amount with commas -
  `$5,431,900`, not `$5 million$431900`.
- English: Team Training's "They're giving 110% out there" showed a junk number; it now reads "They're giving their
  all out there". Run `ENGLISH.bat` again after updating.

## Kit 4 - 2026-10-06

### Added
- Game controllers in KEYS: a USB encoder under real cabinet buttons, an arcade stick or a gamepad.
- SETTINGS: this PC or online, English or Japanese, RESTART NOW; the view CABINET or COMPACT (the game larger, no
  cabinet buttons).
- CLUB CARD: your club as the game reads it, its card health and backups; more than one club (YOUR CARDS).
- Online with others: SETTINGS > ONLINE and a server's address. Each PC that joins gets the next free seat by
  itself, the first one also the projector, and a match between two players goes through the server - nothing
  else to install.

### Changed
- Only two windows (the projector and seat 1); the projector starts muted and seat 1 quiet.
- Your card is saved safely, with backups; STOP asks before cutting a match.
- Each button's whole picture is clickable, rim and shadow too.

### Fixed
- English: money in dollars with commas on seat 1 and the projector (`$3,982,700`); the result screen's stats and
  goal minutes; the projector's "League"; "Contract: 88"; the shop's name ("Local Shop").

## Kit 3 - 2026-10-05

### Added
- KEYS, right of START: pick your own key for every cabinet button; it works at once (saved in `data\keys.txt`).

### Fixed
- Seat 1 closing at the start of a match: the game hit a text it could not format; now it shows the text and goes
  on.
- No more "You are owed N Player Card(s)": a PC has no card dispenser, so the kit tells the game nothing is owed.
- English: the license date reads like 2026/10/5 (it was in Japanese).

## Kits 1 and 2 - 2026-10-05
- The first kits: `SETUP.bat` and `PLAY.bat` start your own copy's server, projector and seat 1 on one PC, with the
  on-screen panel - cabinet buttons, a formation board and a catalogue of all 3,909 cards. No fixed paths: unzip
  anywhere.
- English (`ENGLISH.bat`), a 2-minute entry window and a smoother projector.
