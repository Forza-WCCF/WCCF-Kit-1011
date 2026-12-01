# code\helpers\ - small helpers the rest of the kit uses

| File | What it does |
|---|---|
| `panel.py` | the panel's helper: does what the in-game panels ask for and cannot do from inside the game - RESTART NOW, the CLUB CARD view, SEND LOGS, the starting volumes, and online each save of the club card to wccf.online - and of the new card a manager transfer puts beside it, so the card its first match earns is shown - then the cards on the table (seat 1 beside WCCF_GAME's folder) for the account's profile, and online brings the projector back when it has lost the server (play.py projector; never one the player closed) and does SETTINGS' OPEN / CLOSE PROJECTOR (a press during a restart waits for it) (play.py starts it) |
| `sound.py` | the game's starting volumes - the projector muted, seat 1 very low - set once each, then left to the Volume Mixer |
| `console.py` | switches off QuickEdit in a console window: a click there would freeze the program writing to it (it froze the server once) |
| `hook.py` | renames the game programs' import of `WINMM.dll` to the kit's own `wccfk.dll`, and back (setup.py, english.py) - the antivirus fix |
| `internet.py` | a server hosted at home, reachable from the internet (HOST and `PLAY.exe server`, 2026-12-01): asks the router to forward the ports this server listens on (UPnP, else NAT-PMP / PCP; recorded in `data\router_ports.json`, taken back at every full stop), asks wccf.online (`source\website\wccfreach.php`) which ones the internet reaches, and says in one line: open with the internet address, what to forward by hand (UPnP off), or CGNAT (the router's internet address is a shared one: the provider is the one to ask). HOST writes it into `data\hosting.txt` for SETTINGS; `PLAY.exe server` into `data\logs\internet.txt`. Never raises, nothing under Wine |
| `lan.py` | HOST (SETTINGS > PLAY ON > HOST, `PLAY.exe host`): this PC's home-network address (never a VPN's or 169.254), and Windows Firewall for the other PCs - allow rules for control_Release.exe and the kit's python.exe / pythonw.exe on the kit's ports only, Cancel's block rules for them taken out, through `defender.py`'s one prompt and only when something is missing; never stops a start |
| `defender.py` | setup's Windows Defender step: with the player's Yes to Windows' own prompt, the game's folders (extracted\, seat1\, misc\ - never one above) are left out of Defender's scans, so its machine learning cannot delete the changed game program as a "trojan" (it did, 2026-11-18); undo puts them back; `data\defender.json` remembers; nothing is asked where Defender is not the antivirus (or under Wine) |
| `system.ps1` | this PC's facts for a report, `data\logs\system.txt` ("key: value" lines, packed by SEND LOGS / SAVE LOGS): Windows and its build, languages, CPU, RAM, each graphics adapter (PCI VEN/DEV, driver version and date, DriverStore package, the primary display's), displays, scale, touch, sound, `d3dx9_40.dll`, DXVK-style `d3d9/dxgi/d3d11.dll` beside the game, free space, OneDrive/Desktop (yes/no), antivirus, Defender exclusions, power; play.py starts it at every start without waiting, it stops itself after 15 s; never the PC's or user's name, serials, addresses or folder paths |

## Careful
- `panel.py` takes `data\` and `PLAY.exe` from `kit_common` - play.py starts it with neither, so that is what runs.
- `hook.py` is a pure byte swap and must stay reversible: `setup.py undo` gives back Sega's exact files.
  `source\test_patch_hook_import.py` covers it.
- `defender.py` never asks Windows anything in a test: `source\test_defender.py` sets its `runner` to a stand-in.
  Its undo touches only the folders of the game being undone (test_setup_state undoes a scratch game).
