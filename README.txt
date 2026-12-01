WCCF 2010-11 (Rev D) on a PC - the kit
======================================

WHAT IT IS
  Community-made tools for your own copy of WCCF 2010-11 (Rev D): a launcher, stand-ins for the cabinet's hardware
  and an in-game panel, so the game's server, the projector (the shared big screen) and a player cabinet (seat 1)
  run on one Windows PC. The game itself is not part of the kit. Around seat 1's picture there is a panel with
  the cabinet's buttons, a FORMATION BOARD for your cards (drag to move, drop on another card to swap, right-click
  to take a card off; each card has its player's name under it, and on the pitch a tag with his rating for the spot
  he stands in; the pitch lights up where the card you point at plays well, and your club's links show as lines -
  thin white, thick white, gold - as the game draws them), a CATALOGUE of all 3,909 player cards (search, position, role
  (dh, cb, ...), rarity, country and club filters,
  sort, a slider per stat, a stats pane; a click puts the card on your table), KEYS, where you choose your own keys
  or a game controller's buttons, SETTINGS, and CLUB CARD, your club card and your other clubs.
  The kit holds none of Sega's files. Everything that comes from the game is made by setup from YOUR copy.

NEW IN KIT 9.7
  - Hosting a game for friends on the internet (a tournament): HOST now asks your router to let them in, and
    wccf.online checks that they can reach you. SETTINGS > NOW > SERVER shows the address to give them, or - if they
    cannot - exactly what to forward on your router, or why your internet line cannot host
    (PLAYING ON TWO PCS AT HOME, below).
  - PLAY.exe server does the same, and sets up Windows Firewall once.
  - Updating from kit 9.6: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9.6
  - A black window with the sound still going (the graphics driver lost the game's picture): the kit now notices it
    and a message says what to do - let a match finish first, then start again, and update the graphics driver if
    it comes back. The run's logs are saved by themselves.
  - SETUP notices a game copy that lost files (a cancelled or skipped copy) and names what is missing.
  - seat1\ no longer holds the game's programs seat 1 never starts (Launcher, testmode and the like).
  - Updating from kit 9.5: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9.5
  - Laptops and PCs with Intel graphics from the 12th generation on (Iris Xe, Arc, N100, N200 and the like): with an
    Intel graphics driver older than 31.0.101.5590 the picture turns black a few minutes in, or after you create a
    club, while the music and the buttons go on. Update the Intel graphics driver to 31.0.101.5590 or newer:
    https://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html
    The kit now shows a message at the start when this PC has such a driver, and opens that page if you answer Yes.
  - Two PCs at home: SETTINGS > PLAY ON > HOST makes this PC the server and a player (DREAM TEAM); Windows asks
    once to let the other PCs in, and SETTINGS shows what the other PC chooses and types. No router setup.
    (PLAYING ON TWO PCS AT HOME, below.)
  - CLUB CARD > BACKUPS: your card's three newest backups, with USE to put one back.
  - SETTINGS: SAVE LOGS (a ZIP in your Downloads folder) and AUTO LOGS (OFF / ON).
  - A game still running from the last start: PLAY asks whether to end it, instead of refusing - never a
    game this PC hosts for other players. A crash never closes the projector.
  - PLAY no longer stops at 1/6 with the game folder reached through a junction; SETUP notes a kit or game in
    OneDrive, and skips download marks; an Intel driver that loses the game's picture gets a
    warning; the projector fits a screen smaller than its window (125 % / 150 % scaling).
  - Updating from kit 9.4: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9.4
  - SETUP with English on no longer warns "control_Release.exe is not the Rev D file this kit was tested with": that
    was the kit's own English in the server's program, and SETUP now says so.
  - A damaged file where a game program should be gets a message in SETUP, not a Python error.
  - For hosts on a Linux server: "python code\setup.py GAME server" sets the game up for PLAY.exe server and finishes
    (seat 1 without the folder links a player cabinet needs, which Wine cannot make).
  - Updating from kit 9.3: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9.3
  - Windows Defender can no longer delete your game. It had started calling the kit's changes to the game a trojan
    and deleted seat 1's program, so the game did not start ("seat 1 did not come up"). SETUP now asks once, with
    Windows' own "Do you want to allow this app to make changes?": Yes leaves only the game's folders (extracted,
    seat1 and misc) out of Defender's scans. UNDO SETUP puts them back.
  - For hosts: the keeper also restarts your server when one of its helpers has stopped (the seat desk - without it
    no match earns a card -, the relays, the SEND LOGS inbox), only while nobody is connected; and a new account's
    11 starter cards never hold the same footballer twice.
  - Updating from kit 9.2: SETUP's UPDATE, then yes to set up the game, and Yes to Windows' question. Your clubs,
    keys, settings and sign-in stay.

NEW IN KIT 9.2
  - The FORMATION board keeps every card inside the lines, with its position tag and name on the card itself, so
    cards on close lines no longer hide each other's names. The game plays the spots you chose, as before.
  - For hosts (PLAY.exe server on Linux with Wine): the seat desk, the projector relay and the SEND LOGS inbox no
    longer stop at a stray connection, so finished matches keep earning their players a card.
  - Updating from kit 9.1: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9.1
  - SETTINGS > CONTROLLER IN THE BACKGROUND: your controller keeps playing while another window is in front.
  - After a manager transfer, the FORMATION board and CLUB CARD show your new club at once (they showed the old
    club's lines until the next start).
  - UNDO SETUP takes all the kit's files back out of the game folder again, and a few safety fixes for signing in
    and for servers that take SEND LOGS.
  - Updating from kit 9: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 9
  - More of the game in English: the mode select screen (MODE SELECT, ARCADE, NATIONWIDE, ENTER), the team entry
    badge (ENTRY / NO, ENTRY / OK), the club house title (TEAM MANAGEMENT), ABILITY and SPECIAL in the Meeting
    Room, the radar's six labels on the starting line-up before a match, the placing after a league match (1ST to
    8TH), WRITING beside IC while your club card is written, and GF beside GA in Title Data.
  - No more double spaces in club and manager names: each time PLAY starts, it puts the names typed in the game
    into normal width.
  - Updating from kit 8.5: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 8.5
  - Hosting needs no website: a server you host keeps its own accounts and cards (TCP 20060 - let it in too).
    Players sign in on that server's own page and start with 11 white cards; each finished match earns a card, and
    the club is kept on that server. The community server stays on wccf.online, as before. (ONLINE, below.)
  - Better cards more often, on wccf.online and on every server: 5% better than black, plus 0.25% for each match
    since your last one, and no card you already own while another of its kind is left.
  - The keeper for hosts: "PLAY.exe keeper on" starts your server again when Sega's server program crashes, freezes
    or stops letting players in.
  - All the server's code is in the kit: the card bank, the keeper and wccf.online's own card code (source\website).
  - Updating from kit 8.4: SETUP's UPDATE, then yes to set up the game. Your clubs, keys, settings and sign-in stay.

NEW IN KIT 8.4
  - Online matches: closed sockets stop sending old match keepalives, and an old socket can no longer take over
    a live route on the server. The opponent wait allows a nominal 30 seconds through a short interruption;
    both players need this update. A longer interruption still ends the connection.
  - The projector window resizes with its picture's shape kept. F11 or a double-click fills the monitor it is on;
    Esc, F11 or another double-click restores it. Your cabinet keeps playing while the projector is in front.
  - Separate rapid clicks no longer count as a fullscreen double-click. More socket and traffic-gap evidence
    is kept in the logs if a match loses its opponent.
  - Updating from kit 8.3: SETUP's UPDATE, then yes to set up the game. Your clubs, keys and settings stay.

NEW IN KIT 8.3
  - Online projector: a server with the new relay can show the big screen on every player's PC. SHOW PROJECTOR
    chooses it for your next online start; OPEN / CLOSE PROJECTOR opens or closes it now without stopping your game.
    Closing its window leaves your cabinet playing, on THIS PC too. Hosting needs TCP 20031 open for the relay.
  - SETTINGS > VIEW > GRAPHICS: LOW / ORIGINAL / HIGH / ULTRA presets, sharper textures, an FPS counter, anti-alias,
    shadows and motion blur. LOW helps a slow PC. The cabinet's panel stays sharp on a scaled Windows screen.
  - Online: a short internet drop in the middle of a match no longer ends in "Error 3000 - WCCF CONTROL NOT FOUND".
    The link waits out a drop of up to about 75 seconds instead of being cut (a longer one is still cut).
  - English: the yellow lines under the screen (INSERT CLUB CARD, INSERT COIN(S), PRESS START BUTTON), and a cup your
    club is in says Entered / Requested / Competing instead of "Not available".
  - SETUP says plainly when another copy of the kit already made the game English, and what to do.
  - Updating from kit 8.2: SETUP's UPDATE, then yes to "set up now, and put its English in?". Your clubs, keys and
    settings stay.

NEW IN KIT 8.2
  - English: the six team stats round the hexagon (OFFENCE, TACKLING, SPEED, POWER, CONTROL, DEFENCE) and the
    menu's OK and BACK under Manager License, in lettering made to match Sega's.
  - SETTINGS > GAME TEXT has ITALIANO too, beside ENGLISH and JAPANESE (done at the next start).
  - Updating from kit 8.1: SETUP's UPDATE, then yes to "set up now, and put its English in?". Your clubs, keys and
    settings stay.

NEW IN KIT 8.1
  - Your formation on your wccf.online profile: online and signed in, after each match the kit also sends the cards
    on your table and where each one stands, so your profile shows the formation you play - with your bench and
    your club's links. Only a table of cards your account owns is taken.
  - English: the message after every session no longer breaks "you" across two lines; it and 11 other card warnings
    fit their boxes now.
  - Updating from kit 8: SETUP's UPDATE, then yes to "set up now, and put its English in?". Your clubs, keys and
    settings stay.

NEW IN KIT 8
  - DREAM TEAM: a third choice under SETTINGS > PLAY ON. It plays on the server with your PC's own club card and any
    card from the CATALOGUE, without your wccf.online account - no cards are earned and nothing goes to the website.
    In friendlies the server pairs a DREAM TEAM club only with other DREAM TEAM clubs. (ONLINE, below.)
  - Where each player plays, on the FORMATION BOARD: point at a card and the pitch glows where he plays well, from his
    card's own 16 role ratings; every card on the pitch has a tag with his rating for the spot he stands in ("CB 10"),
    on the game's own lines - FW, MF (the board's darker band) and DF. Drag a card to find the spot that suits him.
  - Each card has its player's name under it, and your club's links show between the cards as the game draws them:
    thin white, thick white, gold.
  - The roles have Sega's own names: ST, PP, WG, SS, BT, OH, CH, DH, SH, WB, SB, CB, STP, SW, LIB and GK. The
    CATALOGUE's search takes them too ("dh", "cb").
  - Fixed: "+ CARD" put its two forwards inside the game's midfield line, so the game played them as midfielders.
  - Hosting a server: friendlies keep DREAM TEAM clubs apart, and a player who switches to DREAM TEAM no longer has
    his first reports sent as his account's.
  - Updating from kit 7: SETUP's UPDATE, then yes to "set up now?". Your clubs, keys and settings stay.

NEW IN KIT 7
  - Online with a wccf.online account. The first time you play online, PLAY shows a short code and opens wccf.online:
    log in there (or register) and approve the code - the game carries on by itself. Online you then play your
    account's own club, a fresh start with 11 white cards; every finished online match earns a card (NEW CARD after
    the locker room), and your club card is kept on wccf.online, so it is the same on any PC. Your other club cards
    keep playing on your PC. (ONLINE, below.)
  - Fixed: the game could stop taking your buttons for the rest of a session after a short freeze of the kit's I/O
    board helper. A freeze now costs only the moment it lasts.
  - Online: a match against another player no longer turns into a CPU match when a router changes the game's port at
    kick-off, and two players signed in from one house both get their cards.
  - English and Italian: the bar under the screen between matches no longer says "please wait" in Japanese, and the
    red notice says what is true: Sega's network is closed. After UPDATE, say yes when SETUP offers to put the
    English in again.
  - Hosting a server: any two free players are paired with each other at random, whatever their clubs' strength.
  - Updating from kit 6: SETUP's UPDATE, then yes to "set up now?". Your clubs, keys and settings stay.

NEW IN KIT 6
  - Your club card is safer: a file held by another program (an antivirus scan, a backup tool) can no longer leave
    a half-written card, and a damaged card no longer stops the game - you get a fresh card and the old one is kept.
  - A long session is no longer closed after 12 hours, even mid-match. Closing the game during a manager transfer
    warns you first. The card-overwrite switch (SW1) has no key unless you give it one in KEYS.
  - Online: a short network blip no longer loses your seat, two PCs can no longer land on one seat, and nobody can
    take over your match from somewhere else.
  - Antivirus: the kit's helper has its own name now (wccfk.dll) instead of posing as a Windows file - that is what
    Windows Defender deleted. Every program of the kit carries its name and version (right-click, Properties).
  - ITALIANO in SETUP's language choice (thanks to peakx), and more English: players' full names in Latin letters
    and the last Japanese lines a player meets.
  - The kit's version is beside the SETTINGS title too.
  - Simpler folders: code\, programs\, art\, languages\ and data\ (your cards, keys, settings, logs - kept).
  - Online: your PC runs only your own game - no projector window any more (the first player used to get it).
  - When something goes wrong online (a crash, Error 3000) the logs reach the server by themselves, with a memory
    snapshot of a crash - so the cause can be found without asking you. Never your club card. (ONLINE, below.)
  - Hosting a server: the server now gets players' messages only whole - the likely cause of "WCCF CONTROL NOT
    FOUND" removed.
  - Updating from 5.x: SETUP's UPDATE, then say yes to "set up now?". Unzipping over the old folder works too: the
    first PLAY sets the game up for the new helper by itself, and the old folders (scripts\, bin\, overlay\,
    english\) are tidied away - your own files in them stay. Your clubs, keys and settings are never touched.

NEW IN KIT 5.5.1
  - Fixed: Kit 5.5 played on this PC even with ONLINE chosen in SETTINGS (and did not see the club card, English
    and card fix choices there). Update with SETUP.exe's UPDATE, or unzip this kit over the old folder.

NEW IN KIT 5.5
  - Free play: the game's own FREE PLAY is on, so you never need a coin - not even on the screen after a cup match.
    The COIN and BACK buttons are gone, and DATA and CARD are full width.
  - When your contract ends, put the card in again after the last match: the game moves your manager to a new card
    and you make a new club. The old card is kept in YOUR CARDS as "transferred".
  - SETUP.exe is a window: your game folder, the game's language (English or Japanese - ENGLISH.exe is gone), and
    UPDATE, which updates the kit for you from now on (your clubs, keys and settings are never touched). PLAY.exe
    tells you when a newer kit is out.
  - Antivirus: overlay\inject.exe and bin\logowin.exe are gone - what Windows Defender blocked on one player's PC.
    The panel now loads from inside the game itself, and the server's logo window is answered by the kit's hook.
  - After each match, a player card is shown as the cabinet's dispenser gave one - only shown, nothing is added to
    your club card.
  - CATALOGUE: search with several words (milan 2004, brazil fw); each card's pane shows the roles it suits best.
    On the FORMATION BOARD a card shows big after the mouse rests on it 3 s.
  - The kit's version (KIT 5.5) is at the top right of the game. SETTINGS > LOGS > SEND LOGS sends your logs (never
    your club card) to the server you play on and shows a code: post the code in Discord with what went wrong.
  - Online: no more two players on one seat after a server restart (the second one was never let in), and the
    shared server notices when it stops letting players in and restarts by itself.
  - Fixed: on a PC left on for more than 24 days, the "You are owed N Player Card(s)" fix did not run.
  - Updating from 5.4: unzip this kit over the old folder, then open SETUP.exe and SET UP / REPAIR (and English if
    you use it). Next time, SETUP's UPDATE does it for you.

NEW IN KIT 5.4
  - Closing the game's window quits the game, cleanly, every time: the game and everything the kit started with it
    (the server, its match engines, the kit's helpers) stop by themselves. Before, the game and its helpers ran on
    hidden in the background. There is no STOP any more. During a match the first close only warns you (it would
    cost your card a bad ending); close again within 8 seconds to quit anyway. A game that crashes stops nothing
    else: the projector keeps running.
  - CLUB CARD: CLEAR BAD ENDINGS (click twice) sets the card's bad endings back to 0 at a restart.
  - CATALOGUE: COUNTRY and CLUB (top right) - pick from a list of every country or club with its number of cards
    (type to narrow it); on the card under the mouse, SAME CLUB and SAME COUNTRY show its clubmates or countrymen.
  - Hosting a server: when the crash guard cannot catch a crash, data\logs\run_server.txt now says why
    ("MSGPARSE guard stepped aside: ...") - please share that line.
  - PLAY, SETUP and ENGLISH are programs (.exe) instead of .bat files; they are used the same way.
    Updating: delete the old PLAY.bat, STOP.bat, SETUP.bat and ENGLISH.bat.

NEW IN KIT 5.3
  - Hosting a server (PLAY.exe server) is sturdier against a crash. The server could drop with "WCCF CONTROL NOT
    FOUND" (Error 3000) on every cabinet at once while players were setting up a match - a bad message from a
    connection. A guard now catches that message-handling crash (in its two forms) and drops the one bad message so
    the server keeps running. On by default when you host. This is ONLY for people who HOST a server; if you just
    join one, you never saw this and need nothing. (Note: Sega's server can crash other ways too; this covers the
    common one. Keep a way to restart it if it ever stops.)

NEW IN KIT 5.1
  - Each club card keeps its own formation board: the table you set up moves with the card. Switch clubs in CLUB
    CARD and the table you left for that club comes back; a club played for the first time gets its squad laid out
    in a 4-4-2 with the substitutes on the bench. The board lives beside the card file (a .board folder) and moves
    with it. A table that belongs to no card is kept in data\save\boards_unknown, never thrown away.
  - YOUR CARDS shows every club you have: when they do not all fit, they are in pages (< PREV, NEXT >, or the
    mouse wheel).

NEW IN KIT 5
  - A ping meter when you play online: bars and "80 ms" at the top right, above the game - green under 100 ms,
    yellow under 200, red above. It is your trip to the server; against another player, theirs adds to it.
  - Switching club cards restarts only your cabinet: the projector keeps running and never has to sync again.
  - English: Prize Money on the fan event and golden age (all titles won) screens is one amount with commas
    ($5,431,900 - it read "$5 million$431900"); Team Training's "They're giving their all out there" (it showed a
    junk number). Choose English again after updating (SETUP.exe, "Game language").
  - Hosting a server (PLAY.exe server): it runs for 32 days instead of 12 hours, and waits for a projector to join
    before its first round.

NEW IN KIT 4
  - Game controllers in KEYS: a USB encoder under real cabinet buttons, an arcade stick or a gamepad.
  - SETTINGS: this PC or online, English or Japanese, restart; VIEW: the CABINET layout or COMPACT (the game larger,
    no cabinet buttons). CLUB CARD: your club as the game reads it, and more than one club (YOUR CARDS).
  - Only two windows (projector and seat 1); the projector starts muted and seat 1 quiet.
  - Your card is saved safely, with backups; closing the game during a match asks first.
  - Each button's whole picture is clickable, rim and shadow too.
  - English: money in dollars, with commas on seat 1 and the projector ($3,982,700); the result screen's stats and
    goal minutes; the projector's "League"; "Contract: 88"; the shop's name.
  - Online with others (SETTINGS > ONLINE and a server's address): each PC that joins gets the next free seat by
    itself, the first one also the projector, and a match between two players goes through the server - nothing
    else to install.

YOU NEED
  - Windows 10 or 11, 64-bit, with the game on an NTFS drive (normal for C: and D:)
  - your own copy of the game, Rev D, as a folder of files: the game folder is the one that holds
    client_Release.exe, control_Release.exe and match_Release.exe. Setup checks that it is Rev D.
  - DirectX 9: Microsoft's "DirectX End-User Runtime (June 2010)". Setup tells you if it is missing.
  Nothing else: Python is inside the kit.

SETUP (once)
  1. Unzip this kit into a folder of its own. Keep the game in a folder of its own too (e.g. D:\Games\WCCF).
     Plain paths are safest: the game has trouble with non-English letters in folder names.
     When you copy the game, files whose names end in Zone.Identifier and a folder named [SYSTEM] can be
     skipped: they are not the game's (Windows may refuse to copy the first, error 0x80070057). Setup ignores them.
  2. Drag the game folder onto SETUP.exe. Or open SETUP.exe, pick the game folder (BROWSE, or drag it into the
     window) and click SET UP / REPAIR.
  3. Setup checks that your copy is Rev D, makes the changes listed under WHAT SETUP CHANGES, then makes the card
     catalogue and the card pictures from your files (about a minute); what it does shows in SETUP's window.
     Running it again checks and repairs.
  SETUP.exe is one window for the rest too: GAME LANGUAGE (see ENGLISH), UNDO SETUP, and UPDATE. Its own words are
  in English, or in Italian or Japanese when Windows is.
  Updating: PLAY.exe says when a newer kit is out (a release, never a test build), and so does SETUP.exe, which marks
  it "(newer)". Close the game, open SETUP.exe: under UPDATE it lists the kit's releases and test builds on GitHub
  ("What's new" opens one's page). Pick one, UPDATE: it is downloaded and put into this folder - data\ (your club,
  your other clubs, settings, keys, catalogue, logs) stays as it is - and the files the old kit had and the new one
  does not are removed. Then SETUP offers to set up the game folder again, and the English with it if you use English.
  A server settings file you edited by hand is kept as .before-kit. By hand, or from Kit 5.4 and older: unzip the new
  kit over the old folder, then open SETUP.exe (it removes the old .bat files and ENGLISH.exe), SET UP / REPAIR, and
  ENGLISH if you use English.

PLAY
  PLAY.exe starts everything in about 30 seconds: the server, the projector's window, seat 1's window with the
  panel, and the key driver. Only two windows open, the projector's and seat 1's: the server and the kit's helpers
  run in the background ("PLAY.exe show" shows the server's console and settings window; "PLAY.exe debug" opens
  every window and keeps full logs).
  Sound: the projector starts muted and seat 1 at 4% of the PC's volume, so the same sounds do not play twice and
  nothing is loud at the start. Windows' Volume Mixer changes either while you play; the next start sets them again.
  The game runs in rounds, like an arcade: an entry window, then the matches. The kit keeps each entry window open
  for 2 minutes (the game's own 40 seconds were too short for a seat that had just started, which then waited a
  whole 12-minute round, the projector meanwhile on "Now Synchronizing"). Put your card in soon after starting
  and you play in the first round. To change the 2 minutes: FIX_REST_ENTRY_TIME in
  local\ctrl_user_option.conf in the game folder (seconds).
  Click seat 1's window, then:
      I       club card in / out (with a new card the game makes your club: manager license, club name)
      Enter   START (play is free: the game's own FREE PLAY is switched on - no coin needed)
      X       decide          C   shoot          arrows   tactics
      F1      test menu       F11 window size
  or click the buttons around the picture. Keys only count while a game window is in front.
  Your own keys: the KEYS button (right of START) lists every cabinet button with a KEY box and a CONTROLLER box.
  Click a KEY box, press the key you want; a key another button already has swaps over. Esc, F10, F11, Alt and the
  Windows keys stay free.
  A game controller: click a CONTROLLER box, then press a button or move the stick or d-pad. It works with a USB
  encoder under real cabinet buttons that shows up as a game controller, an arcade stick or a gamepad; under RESET,
  CONTROLLERS shows what Windows sees and what is pressed right now. Right-click a CONTROLLER box to clear it. Keys
  and controller work together. An encoder that types keys (a "keyboard encoder") goes in the KEY boxes.
  Every change works at once and is kept in data\keys.txt (RESET, or deleting that file, gives the keys above back
  and clears the controller).
  Your club is saved in data\save\seat1_club.bin. Back it up.
  The kit's version (KIT 5.5 ...) is at the top right of the game, under the ping when you play online: give it
  when you report a problem.

SETTINGS (left side, under CARD)
  NOW: the link to the server, your card's session, its bad endings, its last save and backup, the game's text, and
  your wccf.online ACCOUNT with SIGN OUT (click twice; done at the next start).
  NEXT START: THIS PC (everything on this PC), HOST (a game for the PCs on your own network - PLAYING ON TWO PCS AT
  HOME, below), ONLINE with a server's address (the cabinets on this PC play on that server), or DREAM TEAM (online
  with any card - ONLINE, below), and ENGLISH, ITALIANO or JAPANESE (does what
  SETUP.exe's GAME LANGUAGE does, at the next start). They are kept in
  data\panel.txt. RESTART NOW (click it twice) starts the game again with them - not during a match. When the
  server and the language stay the same, only your cabinet restarts and the projector keeps running.
  VIEW, changes at once: LAYOUT CABINET (the cabinet's buttons around the game) or COMPACT (the game larger,
  without them - your keys or controller press them; SETTINGS and CLUB CARD move under CATALOGUE and KEYS).
  Beside it SHOW PROJECTOR (on unless you switch it off): online, this PC shows the projector too, from the next
  online start, when the server has a projector relay (ONLINE, below). THIS PC always shows it. Changing it, then
  RESTART NOW, starts everything again so the projector comes or goes.
  GRAPHICS > beside the VIEW heading opens the video settings. LOW reduces anti-alias, shadows and motion blur;
  ORIGINAL uses the game's own; HIGH and ULTRA sharpen textures and smooth edges; CUSTOM means your own mix.
  TEXTURES and the FPS counter change at once. ANTI-ALIAS, SHADOWS and MOTION BLUR apply at the next start;
  RESTART NOW applies them to the cabinet now, after the locker-room save. A projector already running keeps its
  settings until the next full start (or, online, CLOSE PROJECTOR then OPEN PROJECTOR).
  OPEN / CLOSE PROJECTOR (beside RESTART NOW, online with a projector on this PC; click it twice): CLOSE ends the
  projector now, as its window's X would; OPEN starts a fresh one through the server's relay (about a minute),
  also after you closed it. Your cabinet plays on either way, and SHOW PROJECTOR is not changed.
  LOGS: SEND LOGS (click twice) sends this game's logs to the server you play on (the address under PLAY ON) -
  never your club card, and your Windows user name and PC name are taken out of them. You get a short code: post
  it in Discord with what went wrong.
  SAVE LOGS (beside SEND LOGS, one click) puts the same logs in one ZIP in your Downloads folder instead, nothing
  sent - for playing on this PC, or to send the file yourself to whoever helps you. A game that ends before you can
  open SETTINGS: PLAY.exe logs (in a Command Prompt in the kit's folder) saves the same ZIP.
  CONTROLLER IN THE BACKGROUND (right of SAVE LOGS, on the LOGS row): OFF / ON. ON, the controllers keep pressing
  the game's buttons while another window is in front (a match watched on another screen); the keys still need the
  game window, and neither counts while the panel or the card search box is taking typed keys. OFF, the controllers
  need the game window too, as before. Saved at once in data\panel.txt.
  AUTO LOGS (under LOGS): ON, a game that ends badly - a crash, or online a lost link (Error 3000) - hands over its
  logs by itself (ONLINE, below); OFF, nothing is sent or saved by itself, and SEND LOGS and SAVE LOGS still work.
  Saved at once.

CLUB CARD (left side, under SETTINGS)
  Your club card as the game reads it: club, manager, contract, league, prize money; the card's health (a session
  open or closed, bad endings, its two saved copies, backups); the squad (a name in red is injured). It follows
  each save of the card.
  YOUR CARDS - more than one club: NEW CLUB CARD puts this club aside and a blank card in the slot; put it in (I)
  and the game makes a new club. PLAY THIS CLUB puts that club back in the slot. Click twice; each switch restarts
  your cabinet (about a minute) while the projector keeps running, never during a match, and no card is ever
  deleted. The clubs put aside are in
  data\save\cards.
  CLEAR BAD ENDINGS (under CARD HEALTH, while the card has a bad ending or its last session was cut): click twice,
  and the game restarts with the card's bad endings back to 0 (the old card goes to data\save\backup first). Not
  during a match. Trade rights or money the game already took for them stay as they are.
  BACKUPS (under CARD HEALTH): the card's three newest backups, each with the club it holds, and USE: click twice,
  and the game restarts with that backup in the slot - the card it replaces becomes a backup too, so another USE
  takes it back. Not during a match. Shown also when the card in the slot cannot be read.
  Your online club (ONLINE, below) is kept on wccf.online: YOUR CARDS, NEW CLUB CARD and CLEAR BAD ENDINGS are off
  for it.
  Any other field of the card: python\python.exe code\cards\edit.py data\save\seat1_club.bin --help
  (close the game first; it shows what it would change and writes only with --write).

QUIT
  After a match the card comes out by itself (or press I). Then close seat 1's window (its X, or Alt+F4): the game
  ends, and everything the kit started with it stops too - the projector, the server, its match engines and the
  kit's helpers (data\logs\run_ended.txt says what was stopped). Closing the projector's window stops nothing else:
  seat 1 plays on without it, here and online, and the next round does not wait for it.
  During a match (the game marks a card session open from START to the locker-room save) closing seat 1's window
  would end that match without its save, and the card gets a "bad ending" (trade rights are lost at 2). So the first
  close only shows a warning over the game; close again within 8 seconds to quit anyway.
  A server started with "PLAY.exe server" has no window: "PLAY.exe stop" ends it. A cabinet that played on it from
  this same PC leaves it running for the other players when its window closes.
  A game window that goes by itself (a crash, not a close) stops nothing else: the projector keeps running, and
  seat 1 plays on when the projector's crashes. The log says what happened (data\logs\run_seat1.txt or
  run_projector.txt).
  A game still running from the last start (after a crash): PLAY.exe asks, in a Yes/No box, whether to end it and
  start again (no answer in 2 minutes = No). A game this PC hosts for other players (HOST, PLAY.exe server) is never
  ended that way: close the hosting game's window, or PLAY.exe stop.
  A game that is stuck (no window to close, or it will not close): "PLAY.exe stop force".

PLAYING ON TWO PCS AT HOME (HOST)
  On the PC that hosts: SETTINGS > PLAY ON > HOST, then RESTART NOW (or "PLAY.exe host"). That PC runs the server
  and plays on it as DREAM TEAM (your own club card, any card). The first time, Windows asks once whether it may let
  the other PCs in (answer Yes): the kit allows the server and its own Python on the kit's ports, and takes out any
  block Windows made for them when its "allow access?" question was answered Cancel. Nothing is needed on the router.
  SETTINGS > NOW > SERVER then shows "HOSTING - the other PC: DREAM TEAM, address ...".
  On each other PC: SETTINGS > PLAY ON > DREAM TEAM, type that address, RESTART NOW (or "PLAY.exe remote" with the
  address and "dream"). Both PCs need the same kit.
  Closing the hosting PC's game ends the server too: the other PCs lose it, so finish your matches first.
  Not THIS PC: a PC playing THIS PC runs no seat desk, and a second PC that joins it gets "Satellite ID error".
  Friends over the internet (a tournament): HOST works for them too. At each start the kit asks your router to let
  them in (most routers allow that: UPnP) and wccf.online then tries to reach your server from the internet.
  SETTINGS > NOW > SERVER shows the result:
    "... (internet: friends can join)" - they choose DREAM TEAM (or ONLINE) and type the internet address shown there.
    "internet: NOT REACHABLE" - the line under NEXT START says why and what to do: your router lets no program open
      ports (UPnP is off) - then in the router's settings forward the ports it names to this PC, or switch UPnP on -
      or your internet line has no address of its own (CGNAT), which no router setting can fix: ask your provider
      for a public IP address.
  The router lets them in only while you host: the kit takes it back when your game closes.

ONLINE (play with others on one server)
  One PC hosts: "PLAY.exe server" starts only the server, in the background - no game window opens, and the
  window that started it closes by itself after 30 seconds while the server keeps running ("PLAY.exe stop" ends
  it). That PC must let in TCP ports 20002, 20030, 20050, 20031 and 20060 and UDP 20040; PLAY.exe server does it
  as HOST does (above): Windows Firewall asked once, the router asked to forward them, wccf.online's check - the
  answer is in data\logs\internet.txt. A router that takes no such request: forward them to this PC by hand.
  Logs that players send with SEND LOGS are kept there in data\player_logs. Each player: "PLAY.exe remote" and the server's address (e.g. PLAY.exe remote 192.168.1.20), or ONLINE
  in SETTINGS. Online, each PC runs its own cabinet and its own projector window: the server's projector relay
  (TCP 20031) passes the server's one projector picture to every player's PC. SHOW PROJECTOR off in SETTINGS, or a
  server from before the relay: no projector window on this PC. The server never waits for a projector. A projector
  that loses the server (Error 3000) is closed and opened again by itself, up to three times; one you closed stays
  closed until OPEN PROJECTOR in SETTINGS (data\logs\run_projector_restart.txt says when). Closing
  your projector's window, or your whole game, never stops the other players. The PC that hosts can play too: "PLAY.exe remote"
  with its own local address (ipconfig shows it).
  Hosting - the keeper: Sega's server program can crash, freeze, or stop letting players in. "PLAY.exe keeper on"
  (once) starts it again by itself, as on the community server: every minute while you are logged on to Windows it
  checks the server, and only while this PC hosts (after "PLAY.exe server", until "PLAY.exe stop"). What it did:
  data\keeper\keeper_log.txt, with the logs of each crash in data\keeper\crash_evidence. "PLAY.exe keeper off" ends
  it; "PLAY.exe keeper" says whether it is on. No administrator needed.
  Your account: every server keeps its own accounts and cards. The community server keeps them on wccf.online; a
  server you or a friend host keeps them on that server (below). The first time you play on a server, PLAY shows a
  short code (in its window and in a small Windows box) and opens that server's sign-in page in your browser -
  wccf.online's, or the server's own. Log in there - or register - and approve the code: the game starts by itself,
  and this PC stays signed in (data\account.json for wccf.online, data\accounts\ for each other server; never sent
  with your logs, and never sent to another server). Online you play your account's own club (data\save\online\):
  a new account gets 11 white cards (1 GK, 4 DF, 4 MF, 2 FW), the CATALOGUE lists only the cards your account owns,
  and every finished online match adds one - shown after the locker room (NEW CARD). Your club card goes up to the
  server's bank after each match and comes back at each online start, so it is the same on any PC; on wccf.online
  the cards on your table and where they stand go too, and your profile there shows that formation. Not signed in:
  PLAY plays on this PC instead, with your own club cards, and says why (DREAM TEAM, below, needs no account).
  Hosting - the accounts and cards on your server: "PLAY.exe server" runs the server's own card bank (TCP 20060):
  its accounts, the cards each owns and their club cards are kept in data\bank on that PC - no website is needed.
  Its sign-in page is plain http (not encrypted), so players should use a password they use nowhere else. The rules
  are wccf.online's: 11 white cards to start; a card for each finished match, 5% better than black plus 0.25% for
  each match since the last one, of the rest 70% white and 30% black; never a card already owned while another of
  its kind is left. Change them in data\card_rules.json, e.g. {"better": 800, "luck": 0, "no_twice": false,
  "starter": {"GK": 2, "DF": 4, "MF": 4, "FW": 3}} (better and luck per 10,000, white per 1,000; card_gap: seconds
  between two cards). The host's commands, with the kit's own Python (from the kit's folder):
      python\python.exe code\server\card_bank.py accounts
      python\python.exe code\server\card_bank.py ban NAME          (unban NAME lets it in again)
      python\python.exe code\server\card_bank.py password NAME NEWPASSWORD
  To have your players sign in at a website that runs wccf.online's code instead (source\website\wccfgame.php),
  put its address in data\card_bank.txt; "own" there, or no file, is the server's own bank. The code is all in the
  kit: code\server\card_bank.py (the bank), seat_desk.py, witness.py, and wccf.online's own in source\website.
  DREAM TEAM (SETTINGS > PLAY ON > DREAM TEAM, or "PLAY.exe remote ADDRESS dream"): online on the same server with
  your PC's own club card and any card in the CATALOGUE, without your account - no cards are earned and nothing goes
  to wccf.online. In friendly rounds a DREAM TEAM club meets only other DREAM TEAM clubs, so any-card teams never meet
  the clubs built from the 11 white cards there; league and cup rounds can still pair DREAM TEAM and ONLINE players.
  When an online game ends badly - the game crashed, or its link to the server was lost (Error 3000) - the kit sends
  this PC's logs to that server by itself, the same as SEND LOGS: never your club card, and your Windows user name and
  PC name are blanked out. If the game crashed, a memory snapshot of that moment goes with them, so the cause can be
  found (data\dumps keeps the newest 5 on your PC). If the server cannot be reached then, the next start sends it.
  To switch this off: SETTINGS > AUTO LOGS > OFF (it writes auto_logs=0 in data\panel.txt).
  A game that ends badly, online or on this PC, also leaves the same ZIP in your Downloads folder, and a message
  says its name - at most once in 30 minutes, and not with auto_logs=0.

ENGLISH (optional)
  ENGLISH (in SETUP.exe, GAME LANGUAGE) puts the game into English: about 7,200 lines of screen text, the players'
  names, short and full (Sega's own Latin spelling, e.g. M.DIARRA and Mahamadou DIARRA) and skill names, the CPU
  teams' names, the projector's "Next match" ticker, the dates on seat 1 (e.g. 2026/10/5 on the manager license), money in dollars, and the
  shop's name on the projector's awards ("Local Shop" - also inside the server program, the only change ENGLISH
  makes to it).
  Awards the game saved before English was on keep the names they were saved with (e.g. the CPU's Best Eleven
  team, in Japanese, on the projector's MVP and Best Eleven awards).
  With English on, the panel also writes money as one amount with commas ($3,982,700) on seat 1 and the projector.
  Four rare screens still show it in two pieces ("$2 million$299000"): a fan event, a golden age, a financial
  crisis and the end of a contract.
  It is built on your PC from your own game files and every line is checked; the kit holds only the English text.
  Sega's files are kept in data\english_backup, and JAPANESE puts them back. Close the game first.
  Still Japanese: country and prefecture names (the game finds its weather table by them, and English ones crash
  the server), the network-ranking areas, and writing that is part of a picture (logos, titles, the six team stats
  around the hexagon, OK / BACK - redrawing those stopped the game reading club cards, so it is switched off).
  The English comes from this kit's translation, from Sega's own English that the game files already hold, and
  from Sega's European English of the older WCCF (lines with the same Japanese).

ITALIANO (optional)
  ITALIANO (in SETUP.exe, GAME LANGUAGE) does what ENGLISH does, in Italian: each line is this kit's Italian, else
  Sega's own Italian of the older European WCCF (lines with the same Japanese), else the English - never Japanese.
  The game's font has no accented letters, so they are written with an apostrophe (perche', citta'). Names of players, CPU teams and supporters' nicknames
  stay as in English (the game puts a nickname's adjective first, which Italian cannot follow); money stays in
  dollars. JAPANESE puts Sega's files back, ENGLISH switches to English. The SETTINGS panel in the game has the
  same three under GAME TEXT, done at the next start.

WHAT SETUP CHANGES   (UNDO SETUP in SETUP.exe takes all of it back out)
  game folder     adds winmm.dll (the kit's hook) and winmm_orig.dll (a copy of your Windows' own winmm.dll)
                  (the hook also keeps the server from starting Sega's logowin.exe, which opens a white window
                  over the whole screen; a kit that had put a stand-in in its place puts Sega's back)
                  adds local\client_user_option.conf (projector) and local\ctrl_user_option.conf (server)
  beside it       seat1\   the player cabinet: links to the game folder's files and folders, its own copy of
                           client_Release.exe with 15 changes (checked byte for byte), its own settings
                  misc\FlatPanelReader_Emulator\exe\FPR_Emu.exe   the card-table helper the game starts
  Nothing else on the PC is changed.

GOOD TO KNOW
  - Your club card is saved safely: each save goes to a temporary file first and replaces the card in one step, so
    a crash or a power cut cannot leave a broken card. Before the first save of each session the card is copied to
    data\save\backup (the newest 20 are kept; CLUB CARD lists the newest three with USE, which puts one back).
  - Windows may ask whether control_Release.exe may use the network: either answer works for THIS PC, everything
    stays on this PC. HOST asks Windows itself, so the other PCs get in whatever was answered here.
  - Antivirus programs may dislike bin\winmm.dll (it sits between the game and Windows; it also loads the panel into
    the game). Its source code is in source\.
  - One copy at a time on a PC.
  - If both pictures freeze while the sound goes on, Windows took the graphics device away from the game
    (a display change, Ctrl+Alt+Del, an administrator prompt ...). The game cannot recover from that:
    close its window (or PLAY.exe stop force), then PLAY.exe.
  - Logs are in data\logs ("PLAY.exe debug" keeps more; the card reader's full log grows about 60 MB an hour).
    If a game window closes by itself, its log (run_seat1.txt, run_projector.txt or run_server.txt) says how,
    and for the game's own "invalid parameter" stop it names the function that caused it - share that log.
    The previous run's logs are in data\logs\previous; older runs are zipped in data\logs\archive (about the
    last 200 MB of them, the oldest go first).
    data\logs\system.txt lists this PC's facts for whoever helps you: Windows, the graphics card and its
    driver, the displays, touch, sound, DirectX, free space, the antivirus - never the PC's or your name, no
    folder paths. SEND LOGS and SAVE LOGS include it.
  - Seat 1 used to close itself at the start of some matches: the game draws a text it cannot format (a stray %).
    The panel now catches that one case: the text is shown as it is, the game goes on, and the text is written to
    seat1\wccfpanel.log (beside the game folder) as a "badfmt:" line - please share that line.
  - The arcade printed the player cards you earn from a dispenser. There is none here, so the game counted every
    card as owed ("You are owed N Player Card(s)"). The panel now tells the game nothing is owed.
  - The game is in Japanese; SETUP.exe's ENGLISH translates most of it (see ENGLISH).
  - Windows 11 slows the timers of a program whose window is minimized or covered, and the server's window starts
    minimized: its loop then ran too slowly for the projector's live matches, which stuttered. The kit tells
    Windows not to slow any of the game's programs (data\logs\run_server.txt: "Windows' throttling off").
  - The projector on a second monitor: its window opens at the game's own size, as before. Drag its edges to resize
    it (the picture keeps its shape, with black bars where the window's shape differs), or drag it onto the other
    monitor and press F11 or double-click it: fullscreen on that monitor, without a frame. Esc, F11 or a
    double-click again brings the window back. Your keys still reach seat 1 while the projector is in front.
  - The game draws 30 pictures a second, as the arcade did, and syncs them to the screen only when the main monitor
    runs at exactly 60 Hz. On other refresh rates movement can look slightly uneven; a screen at 60 or 120 Hz shows
    it evenly.

FOLDERS
  programs\  wccfk.dll (the hook), wccfpanel.dll (the panel; the hook loads it into seat 1, and into the projector
             for its money with commas only), FPR_Emu.exe (card-table helper)
  art\       skin.tex (the panel's picture)
  code\      play, setup and english at the top; cards\ (club cards, the catalogue), hardware\ (stand-ins for the
             cabinet: card reader, I/O board, keyboard, scenes, network, the game's launcher), online\ (joining a
             server), server\ (running one for others: seat desk, relays, card bank, keeper), helpers\ (the
             panel's helper, sound, the hook)
  languages\ one folder per language. english\: screen_text.tsv (the translation), sega_rstring.tsv (Sega's
             European English), cpu_names.tsv (team names), exe_text.tsv (the ticker, the dates, money, the
             shop's name), pictures.tsv (writing in the game's pictures); italian\: the Italian, with Sega's
             Italian where the Japanese is the same - text and fingerprints only
  source\    the source of every program in programs\ (C) and of PLAY and SETUP.exe (Rust,
             source\launcher) - source\README.txt: how they were built; website\: wccf.online's own card code
  python\    Python 3.13 (python.org's embeddable build) with Pillow
  data\      made on your PC: settings (panel.txt), your club card (save\, with backup\ and your other clubs in
             cards\, and your online club in online\), your keys (keys.txt), your wccf.online sign-in
             (account.json; other servers' in accounts\), logs, and cache\ (the catalogue and card pictures setup
             makes from your game - made again if deleted); with English or Italian on, english_pictures\ (pictures
             the kit hands the game); hosting: bank\ (your server's accounts and cards) and keeper\ (the keeper)
