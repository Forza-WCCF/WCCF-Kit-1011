/* olddriver.h - Intel graphics drivers that lose the game's Direct3D device on Windows' D3D9-on-12 layer (#89).
 *
 * Older Intel drivers for 12th-gen and later graphics have no Direct3D 9 driver of their own: Windows runs the game
 * through d3d9on12.dll (31.0.101.5445: igd10iumd32.dll, the layer loaded); newer ones have one (32.0.101.7088:
 * igdumdim32.dll, no layer; a VM with an N100's graphics, 2026-11-29).  On that VM, Intel drivers 31.0.101.3677, 5333 and 5445 removed the device ("D3D12: Removing Device.")
 * 15 s into the projector's first demo match and after club creation on the seat; 31.0.101.5590, 32.0.101.5768 and
 * 32.0.101.7088 did not (2026-11-29; the catalogue had no build between 5445 and 5590).  A device on a Direct3D 9
 * driver of Intel's own never uses the layer, so the caller asks only for a device on it.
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

/* the player's message: title, then the text with %ls for the driver's version; the kit's languages in SETUP's order
 * (English; Italian or Japanese when Windows' display language is one of those, see old_driver_words) */
static const wchar_t *const old_driver_text[3][2] = {
    { /* English */
      L"WCCF - update the Intel graphics driver",
      L"This PC's Intel graphics driver (version %ls) is too old for this game: with it the game's picture "
      L"goes black after a few minutes, or after you create a club.\n\nUpdate the Intel graphics driver "
      L"to version 31.0.101.5590 or newer, then start the game again. Download it here:\n" OLD_DRIVER_URL
      L"\n\nOpen Intel's download page now?" },
    { /* Italian */
      L"WCCF - aggiorna il driver grafico Intel",
      L"Il driver grafico Intel di questo PC (versione %ls) \u00e8 troppo vecchio per questo gioco: con questo "
      L"driver l'immagine del gioco diventa nera dopo pochi minuti, oppure dopo la creazione di un club.\n"
      L"\nAggiorna il driver grafico Intel alla versione 31.0.101.5590 o successiva, poi avvia di nuovo "
      L"il gioco. Puoi scaricarlo qui:\n" OLD_DRIVER_URL
      L"\n\nAprire ora la pagina di download di Intel?" },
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
      L"\n\n\u4eca\u3059\u3050 Intel \u306e\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9\u30da\u30fc\u30b8\u3092\u958b\u304d\u307e\u3059\u304b\uff1f" },
};

/* The box's PowerShell (wccfk.c old_driver_box starts it): Windows' own message box, Yes / No, its words from the
 * environment (WCCF_OLD_DRIVER_TITLE, WCCF_OLD_DRIVER_TEXT), so this line holds no text.  Its owner, an invisible
 * form, is on top for its first 2 s only: in front of the maximized seat, then an ordinary window (never above a
 * browser for good).  Yes hands OLD_DRIVER_URL to explorer.exe, which gives it to the default browser and ends: a
 * browser started from here would be a child of the game, debugged by debugger.py and ended with the run.  Its exit
 * code: old_driver_choice. */
static const wchar_t old_driver_cmd[] =
    L"powershell.exe -NoProfile -NonInteractive -Command \"Add-Type -AssemblyName System.Windows.Forms; "
    L"$global:r = 'No'; "
    L"$f = New-Object System.Windows.Forms.Form -Property @{ TopMost = $true; ShowInTaskbar = $false; "
    L"FormBorderStyle = 'None'; Opacity = 0; Size = '1,1'; StartPosition = 'CenterScreen' }; "
    L"$t = New-Object System.Windows.Forms.Timer -Property @{ Interval = 2000 }; "
    L"$t.add_Tick({ $t.Stop(); $f.TopMost = $false }); "
    L"$f.add_Shown({ $f.Activate(); $t.Start(); $global:r = [System.Windows.Forms.MessageBox]::Show($f, "
    L"$env:WCCF_OLD_DRIVER_TEXT, $env:WCCF_OLD_DRIVER_TITLE, 'YesNo', 'Warning'); $f.Close() }); "
    L"[System.Windows.Forms.Application]::Run($f); "
    L"if ([string]$global:r -ne 'Yes') { exit 7 }; "
    L"try { Start-Process -FilePath ($env:SystemRoot + '\\explorer.exe') -ArgumentList '" OLD_DRIVER_URL L"' "
    L"-ErrorAction Stop; exit 6 } catch { exit 8 }\"";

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
