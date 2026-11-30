/* olddriver.h - Intel graphics drivers that lose the game's Direct3D device on Windows' D3D9-on-12 layer (#89).
 *
 * Older Intel drivers for 12th-gen and later graphics have no Direct3D 9 driver of their own: Windows runs the game
 * through d3d9on12.dll (31.0.101.5445: igd10iumd32.dll, the layer loaded); newer ones have one (32.0.101.7088:
 * igdumdim32.dll, no layer; a VM with an N100's graphics, 2026-11-29).  On that VM, Intel drivers 31.0.101.3677, 5333
 * and 5445 removed the device ("D3D12: Removing Device.") 15 s into the projector's first demo match and after club
 * creation on the seat; 31.0.101.5590, 32.0.101.5768 and 32.0.101.7088 did not (2026-11-29; the catalogue had no build
 * between 5445 and 5590).  A device on a Direct3D 9 driver of Intel's own never uses the layer, so the caller asks only
 * for a device on it.
 * wccfk.c's hook_CreateDevice uses it; test_olddriver.c checks it on its own. */
#ifndef OLDDRIVER_H
#define OLDDRIVER_H

/* D3DADAPTER_IDENTIFIER9's VendorId and DriverVersion (HighPart = a.b, LowPart = c.d, 16 bits each): an Intel driver
 * before 31.0.101.5590; no version at all (0.0.0.0, a layer that reports none) is not one */
static int old_intel_driver(unsigned long vendor, unsigned long high, unsigned long low)
{
    unsigned long long v = ((unsigned long long)high << 32) | low;
    return vendor == 0x8086 && v != 0 && v < ((31ULL << 48) | (0ULL << 32) | (101ULL << 16) | 5590ULL);
}

/* Intel's download page: in the texts, and the only thing the box opens (its Yes) */
#define OLD_DRIVER_URL L"https://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html"

/* the player's message: title, the text with %ls for the driver's version, the Yes and No buttons; the kit's
 * languages in SETUP's order (English; Italian or Japanese when Windows' display language is one of those, see
 * old_driver_words) */
static const wchar_t *const old_driver_text[3][4] = {
    { /* English */
      L"WCCF - update the Intel graphics driver",
      L"This PC's Intel graphics driver (version %ls) is too old for this game: with it the game's picture "
      L"goes black after a few minutes, or after you create a club.\n\nUpdate the Intel graphics driver "
      L"to version 31.0.101.5590 or newer, then start the game again. Download it here:\n" OLD_DRIVER_URL
      L"\n\nOpen Intel's download page now?",
      L"Yes", L"No" },
    { /* Italian */
      L"WCCF - aggiorna il driver grafico Intel",
      L"Il driver grafico Intel di questo PC (versione %ls) \u00e8 troppo vecchio per questo gioco: con questo "
      L"driver l'immagine del gioco diventa nera dopo pochi minuti, oppure dopo la creazione di un club.\n"
      L"\nAggiorna il driver grafico Intel alla versione 31.0.101.5590 o successiva, poi avvia di nuovo "
      L"il gioco. Puoi scaricarlo qui:\n" OLD_DRIVER_URL
      L"\n\nAprire ora la pagina di download di Intel?",
      L"S\u00ec", L"No" },
    { /* Japanese */
      L"WCCF - Intel \u30b0\u30e9\u30d5\u30a3\u30c3\u30af\u30b9 \u30c9\u30e9\u30a4\u30d0\u30fc\u3092\u66f4"
      L"\u65b0\u3057\u3066\u304f\u3060\u3055\u3044",
      L"\u3053\u306ePC\u306e Intel \u30b0\u30e9\u30d5\u30a3\u30c3\u30af\u30b9 \u30c9\u30e9\u30a4\u30d0\u30fc"
      L"\uff08\u30d0\u30fc\u30b8\u30e7\u30f3 %ls\uff09\u306f\u53e4\u3044\u305f\u3081\u3001\u3053\u306e\u30b2"
      L"\u30fc\u30e0\u3067\u306f\u6570\u5206\u5f8c\u3001\u307e\u305f\u306f\u30af\u30e9\u30d6\u3092\u4f5c"
      L"\u3063\u305f\u5f8c\u306b\u753b\u9762\u304c\u771f\u3063\u9ed2\u306b\u306a\u308a\u307e\u3059\u3002"
      L"\n\nIntel \u30b0\u30e9\u30d5\u30a3\u30c3\u30af\u30b9 \u30c9\u30e9\u30a4\u30d0\u30fc\u3092\u30d0\u30fc"
      L"\u30b8\u30e7\u30f3 31.0.101.5590 \u4ee5\u964d\u306b\u66f4\u65b0\u3057\u3066\u304b\u3089\u3001\u30b2"
      L"\u30fc\u30e0\u3092\u3082\u3046\u4e00\u5ea6\u8d77\u52d5\u3057\u3066\u304f\u3060\u3055\u3044\u3002"
      L"\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9\u306f\u3053\u3061\u3089\uff1a\n" OLD_DRIVER_URL
      L"\n\n\u4eca\u3059\u3050 Intel \u306e\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9\u30da\u30fc\u30b8\u3092\u958b\u304d\u307e\u3059\u304b\uff1f",
      L"\u306f\u3044", L"\u3044\u3044\u3048" },
};

/* The game's picture lost (#96, wccfk.c wccfk_picture_lost): the game never checks Present's result, so a device the
 * driver lost stays lost - a black window while the sound and the buttons go on.  Title, the text (%ls = which window,
 * one of the last two; %08lX = Present's result), the one button; same languages and order as old_driver_text.  A
 * match still plays to its end blind, and closing in the middle is a cut match: so the text says to let it finish. */
static const wchar_t *const picture_lost_text[3][5] = {
    { /* English */
      L"WCCF - the game's picture is lost",
      L"The graphics driver lost the game's picture on the %ls (Direct3D error 0x%08lX). The game cannot bri"
      L"ng it back: its window stays black while the sound goes on.\n\nIf a match is being played, let it fi"
      L"nish first (closing in the middle counts as a cut match), then close the game and start it again wit"
      L"h PLAY.exe.\n\nIf it happens again, update the graphics driver: Windows Update, or the download page"
      L" of your graphics card's maker (Intel, AMD or NVIDIA). This run's logs stay for SAVE LOGS and SEND L"
      L"OGS.",
      L"OK",
      L"player cabinet (seat 1)",
      L"projector" },
    { /* Italian */
      L"WCCF - l'immagine del gioco è persa",
      L"Il driver grafico ha perso l'immagine del gioco sul %ls (errore Direct3D 0x%08lX). Il gioco non pu"
      L"ò recuperarla: la finestra resta nera mentre l'audio continua.\n\nSe è in corso una partit"
      L"a, lasciala finire (chiudere a metà conta come partita interrotta), poi chiudi il gioco e riavv"
      L"ialo con PLAY.exe.\n\nSe succede di nuovo, aggiorna il driver grafico: Windows Update, oppure la pag"
      L"ina di download del produttore della scheda grafica (Intel, AMD o NVIDIA). I log di questa sessione "
      L"restano per SAVE LOGS e SEND LOGS.",
      L"OK",
      L"cabinato del giocatore (seat 1)",
      L"proiettore" },
    { /* Japanese */
      L"WCCF - ゲーム画面が失われました",
      L"グラフィックス ドライバーが%lsのゲー"
      L"ム画面を失いました（Direct3D エラー 0x%08lX"
      L"）。ゲームは画面を元に戻せません"
      L"。音は続きますが、ウィンドウは黒"
      L"いままです。\n\n試合中の場合は、まず"
      L"試合を最後まで終わらせてください"
      L"（途中で閉じると試合の中断になり"
      L"ます）。その後ゲームを閉じ、PLAY.exe で"
      L"もう一度起動してください。\n\n再び起"
      L"こる場合は、グラフィックス ドライ"
      L"バーを更新してください（Windows Update、ま"
      L"たはグラフィックス カードのメーカ"
      L"ー Intel・AMD・NVIDIA のダウンロード ページ"
      L"）。このセッションのログは SAVE LOGS と SEND"
      L" LOGS のために残ります。",
      L"OK",
      L"プレイヤー筐体（seat 1）",
      L"プロジェクター" },
};

/* The box's PowerShell (wccfk.c old_driver_box starts it): a small form of its own, its words from the environment
 * (WCCF_OLD_DRIVER_TITLE, _TEXT, _YES, _NO; an empty one is no button: the lost picture's box has only its No, "OK"),
 * so this line holds no text.  On top for as long as it is open, so the
 * maximized seat never hides it; it closes when answered.  Mouse only: Yes and No are labels, which never take the
 * keyboard, no Accept or Cancel button, no close box, and a close by key (Alt+F4) is refused - keyboard.py gives the
 * game its keys again as soon as the box is gone, so a box closed by Enter's key down handed the game START.  Yes
 * hands OLD_DRIVER_URL to explorer.exe, which gives it to the default browser - started through WMI (Win32_Process
 * Create; Kit 9.5's review): its parent is then Windows' WMI host, never the game, which debugger.py debugs with all
 * its children and ends with the run - an explorer.exe started from here that opened the browser itself would have
 * taken the browser down with the game.  WMI starts it in this user's session, on the desktop, with no administrator
 * (checked 2026-11-29).  Its exit code: old_driver_choice. */
static const wchar_t old_driver_cmd[] =
    L"powershell.exe -NoProfile -NonInteractive -Command \"Add-Type -AssemblyName System.Windows.Forms; "
    L"$global:r = ''; "
    L"$f = New-Object System.Windows.Forms.Form -Property @{ Text = $env:WCCF_OLD_DRIVER_TITLE; TopMost = $true; "
    L"FormBorderStyle = 'FixedDialog'; ControlBox = $false; StartPosition = 'CenterScreen'; "
    L"Font = [System.Drawing.SystemFonts]::MessageBoxFont }; "
    L"$m = New-Object System.Windows.Forms.Label -Property @{ Text = $env:WCCF_OLD_DRIVER_TEXT; AutoSize = $true; "
    L"MaximumSize = '528,0'; Location = '16,16' }; "
    L"$f.Controls.Add($m); $y = $m.Bottom + 16; "
    L"foreach ($b in @(@($env:WCCF_OLD_DRIVER_YES, 'Yes', 344), @($env:WCCF_OLD_DRIVER_NO, 'No', 456))) { "
    L"if (-not $b[0]) { continue }; $l = New-Object System.Windows.Forms.Label -Property @{ Text = $b[0]; Tag = $b[1]; BorderStyle = 'FixedSingle'; "
    L"TextAlign = 'MiddleCenter'; Cursor = 'Hand'; Location = ('{0},{1}' -f $b[2], $y); Size = '88,28' }; "
    L"$l.add_Click({ $global:r = $this.Tag; $f.Close() }); $f.Controls.Add($l) }; "
    L"$f.ClientSize = ('560,{0}' -f ($y + 44)); "
    L"$f.add_FormClosing({ if ($_.CloseReason -eq 'UserClosing' -and $global:r -eq '') { $_.Cancel = $true } }); "
    L"$f.add_Shown({ $f.Activate() }); "
    L"[System.Windows.Forms.Application]::Run($f); "
    L"if ([string]$global:r -ne 'Yes') { exit 7 }; "
    L"try { $c = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -ErrorAction Stop -Arguments "
    L"@{ CommandLine = ($env:SystemRoot + '\\explorer.exe " OLD_DRIVER_URL L"') }; "
    L"if ($c.ReturnValue -eq 0) { exit 6 } else { exit 8 } } catch { exit 8 }\"";

/* old_driver_cmd's exit code, for the log */
static const char *old_driver_choice(unsigned long code)
{
    return code == 6 ? "Yes - Intel's download page opened" : code == 7 ? "No (or the box closed)"
         : code == 8 ? "Yes - but Intel's download page could not be opened" : "the box ended unexpectedly";
}

/* 0 English, 1 Italian, 2 Japanese, from GetUserDefaultUILanguage() - as SETUP.exe picks its words */
static int old_driver_words(unsigned short ui_lang)
{
    return (ui_lang & 0x3ff) == 0x10 ? 1 : (ui_lang & 0x3ff) == 0x11 ? 2 : 0;
}

#endif
