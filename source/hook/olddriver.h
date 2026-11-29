/* olddriver.h - Intel graphics drivers that lose the game's Direct3D device on Windows' D3D9-on-12 layer (#89).
 *
 * Intel's 12th-gen and later graphics have no Direct3D 9 driver: Windows runs the game through d3d9on12.dll.  On a VM
 * with an N100's graphics, Intel drivers 31.0.101.3677, 5333 and 5445 removed the device ("D3D12: Removing Device.")
 * 15 s into the projector's first demo match and after club creation on the seat; 31.0.101.5590, 32.0.101.5768 and
 * 32.0.101.7088 did not (2026-11-29; the catalogue had no build between 5445 and 5590).  Older Intel graphics with a
 * Direct3D 9 driver of their own never load the layer, so the caller asks only when d3d9on12.dll is loaded.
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

/* the player's message: title, then the text with %ls for the driver's version; the kit's languages in SETUP's order
 * (English; Italian or Japanese when Windows' display language is one of those, see old_driver_words) */
static const wchar_t *const old_driver_text[3][2] = {
    { /* English */
      L"WCCF - update the Intel graphics driver",
      L"This PC's Intel graphics driver (version %ls) is too old for this game: with it the game's picture "
      L"goes black after a few minutes, or after you create a club.\n\nUpdate the Intel graphics driver "
      L"to version 31.0.101.5590 or newer, then start the game again. Download it here:\nhttps://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html" },
    { /* Italian */
      L"WCCF - aggiorna il driver grafico Intel",
      L"Il driver grafico Intel di questo PC (versione %ls) \u00e8 troppo vecchio per questo gioco: con questo "
      L"driver l'immagine del gioco diventa nera dopo pochi minuti, oppure dopo la creazione di un club.\n"
      L"\nAggiorna il driver grafico Intel alla versione 31.0.101.5590 o successiva, poi avvia di nuovo "
      L"il gioco. Puoi scaricarlo qui:\nhttps://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html" },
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
      L"\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9\u306f\u3053\u3061\u3089\uff1a\nhttps://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html" },
};

/* 0 English, 1 Italian, 2 Japanese, from GetUserDefaultUILanguage() - as SETUP.exe picks its words */
static int old_driver_words(unsigned short ui_lang)
{
    return (ui_lang & 0x3ff) == 0x10 ? 1 : (ui_lang & 0x3ff) == 0x11 ? 2 : 0;
}

#endif
