/* test_olddriver.c - olddriver.h on its own (check.ps1 builds and runs it; no game, no graphics card): which Intel
 * drivers get the warning, and the warning's three texts.
 *   cl /nologo /W3 test_olddriver.c && test_olddriver.exe */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "olddriver.h"

static int g_fail = 0, g_n = 0;
#define CHECK(c, what) do { g_n++; if (!(c)) { g_fail++; printf("FAILED: %s (line %d)\n", what, __LINE__); } } while (0)

/* a.b.c.d as D3DADAPTER_IDENTIFIER9.DriverVersion holds it */
static int old(unsigned long vendor, unsigned a, unsigned b, unsigned c, unsigned d)
{
    return old_intel_driver(vendor, (unsigned long)a << 16 | b, (unsigned long)c << 16 | d);
}

int main(int argc, char **argv)
{
    static const wchar_t link[] =
        L"https://www.intel.com/content/www/us/en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html";
    int i;
    CHECK(old(0x8086, 31, 0, 101, 5445), "Intel 31.0.101.5445 (the last bad one on the VM): warned");
    CHECK(old(0x8086, 31, 0, 101, 3677), "Intel 31.0.101.3677 (the player's): warned");
    CHECK(old(0x8086, 31, 0, 101, 5589), "Intel 31.0.101.5589: warned");
    CHECK(old(0x8086, 30, 0, 101, 1340), "Intel 30.0.101.1340 (an older line): warned");
    CHECK(!old(0x8086, 31, 0, 101, 5590), "Intel 31.0.101.5590 (the first good one): not warned");
    CHECK(!old(0x8086, 31, 0, 101, 5592), "Intel 31.0.101.5592: not warned");
    CHECK(!old(0x8086, 32, 0, 101, 5768), "Intel 32.0.101.5768: not warned");
    CHECK(!old(0x8086, 32, 0, 101, 7092), "Intel 32.0.101.7092: not warned");
    CHECK(!old(0x8086, 32, 0, 100, 1), "Intel 32.0.100.1 (a newer first number wins): not warned");
    CHECK(!old(0x10DE, 31, 0, 101, 5445), "NVIDIA with an old-Intel-looking version: never");
    CHECK(!old(0x1002, 1, 0, 0, 0), "AMD: never");
    CHECK(!old(0, 0, 0, 0, 0), "no adapter id: never");
    CHECK(!old(0x8086, 0, 0, 0, 0), "Intel with no driver version (0.0.0.0): never");
    CHECK(!old(0x8086, 31, 1, 0, 0), "Intel 31.1.0.0 (the second number): not warned");
    CHECK(!old(0x8086, 31, 0, 102, 0), "Intel 31.0.102.0 (the third number): not warned");
    CHECK(old(0x8086, 31, 0, 100, 65535), "Intel 31.0.100.65535 (the fourth number never carries): warned");
    CHECK(!old(0x8086, 0x8000, 0, 0x8000, 0), "Intel 32768.0.32768.0 (the top bits, no sign): not warned");

    CHECK(old_driver_words(0x0409) == 0 && old_driver_words(0x0410) == 1 && old_driver_words(0x0810) == 1 &&
          old_driver_words(0x0411) == 2 && old_driver_words(0x0407) == 0, "English, Italian, Japanese as SETUP picks");
    for (i = 0; i < 3; i++) {
        const wchar_t *t = old_driver_text[i][1], *p = wcschr(t, L'%');
        wchar_t msg[1024];
        int n = _snwprintf(msg, 1023, t, L"65535.65535.65535.65535");      /* as wccfk.c, the longest version */
        CHECK(old_driver_text[i][0][0] && old_driver_text[i][2][0] && old_driver_text[i][3][0],
              "each language has a title, Yes and No");
        CHECK(p && p[1] == L'l' && p[2] == L's' && !wcschr(p + 1, L'%'), "one %ls (the version), no other %");
        CHECK(n > 0 && n < 1023 && wcsstr(msg, L"65535.65535.65535.65535") != NULL,
              "each text, formatted with the longest version, fits wccfk.c's buffer and shows the version");
        CHECK(wcsstr(t, link) != NULL, "each text has Intel's download page");
        CHECK(wcsstr(t, L"31.0.101.5590") != NULL, "each text names the first good version");
    }
    for (i = 0; i < 3; i++) {
        static const wchar_t *const ask[3] = { L"Open Intel's download page now?",
                                               L"Aprire ora la pagina di download di Intel?",
                                               L"\u4eca\u3059\u3050 Intel \u306e\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9"
                                               L"\u30da\u30fc\u30b8\u3092\u958b\u304d\u307e\u3059\u304b\uff1f" };
        size_t lt = wcslen(old_driver_text[i][1]), la = wcslen(ask[i]);
        CHECK(lt > la && !wcscmp(old_driver_text[i][1] + lt - la, ask[i]), "each text ends asking to open the page");
    }
    /* the box's PowerShell: Yes / No, its words only from the environment, Yes opens only Intel's page */
    CHECK(!wcscmp(OLD_DRIVER_URL, link), "the box opens the page the texts show");
    CHECK(wcsstr(old_driver_cmd, L"Invoke-CimMethod -ClassName Win32_Process -MethodName Create") != NULL &&
          wcsstr(old_driver_cmd, L"CommandLine = ($env:SystemRoot + '\\explorer.exe https://www.intel.com/content/www/us/"
                                 L"en/download/864990/intel-11th-14th-gen-processor-graphics-windows.html') }") != NULL &&
          !wcsstr(wcsstr(old_driver_cmd, L"https://") + 8, L"https://"),
          "the command opens Intel's page, nothing else - through WMI, never as the game's child");
    CHECK(wcsstr(old_driver_cmd, L"Text = $env:WCCF_OLD_DRIVER_TITLE;") &&
          wcsstr(old_driver_cmd, L"Text = $env:WCCF_OLD_DRIVER_TEXT;") &&
          wcsstr(old_driver_cmd, L"$env:WCCF_OLD_DRIVER_YES, 'Yes'") &&
          wcsstr(old_driver_cmd, L"$env:WCCF_OLD_DRIVER_NO, 'No'"),
          "Yes / No, the words from the environment");
    CHECK(wcsstr(old_driver_cmd, L"TopMost = $true") && !wcsstr(old_driver_cmd, L"TopMost = $false"),
          "on top for as long as it is open");
    CHECK(!wcsstr(old_driver_cmd, L"MessageBox]") && !wcsstr(old_driver_cmd, L"Button") &&
          wcsstr(old_driver_cmd, L"ControlBox = $false") && wcsstr(old_driver_cmd, L"$_.Cancel = $true"),
          "mouse only: no button the keyboard reaches, no close box, a close by key refused");
    CHECK(wcschr(old_driver_cmd, L'"') && wcschr(wcschr(old_driver_cmd, L'"') + 1, L'"') ==
          old_driver_cmd + wcslen(old_driver_cmd) - 1, "the script is one quoted argument, no quote inside");
    CHECK(wcslen(old_driver_cmd) < 32767, "it fits a command line");
    CHECK(!strcmp(old_driver_choice(6), "Yes - Intel's download page opened") &&
          !strncmp(old_driver_choice(7), "No", 2) && !strncmp(old_driver_choice(8), "Yes - but", 9) &&
          !strncmp(old_driver_choice(1), "the box ended", 13),
          "the box's exit codes, as the log says them");
    if (argc > 1 && !strcmp(argv[1], "script")) {      /* check.ps1 parses it with PowerShell's own parser */
        const wchar_t *q = wcschr(old_driver_cmd, L'"') + 1;
        printf("%.*ls\n", (int)(wcslen(q) - 1), q);
        return g_fail ? 1 : 0;
    }
    CHECK(wcsstr(old_driver_text[1][1], L"Aggiorna il driver grafico Intel") != NULL, "the Italian text is Italian");
    CHECK(wcschr(old_driver_text[2][1], 0x30c9) != NULL, "the Japanese text is Japanese");
    printf("olddriver: %d of %d checks passed\n", g_n - g_fail, g_n);
    return g_fail ? 1 : 0;
}
