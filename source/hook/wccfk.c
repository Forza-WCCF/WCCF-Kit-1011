/*
 * wccfk.c (was mxhook.c; it still logs "mxhook attached", which setup.py looks for) - WCCF RingEdge
 * hardware-emulation shim.
 *
 * wccfk.dll, the kit's hook for the arcade game client_Release.exe. The game
 * is a 2010-11 Sega RingEdge title; on a real cabinet it talks to cabinet
 * hardware (settings chip, save SRAM, JVS IO board, hwmon) through a set of
 * kernel device drivers that do not exist on a plain PC. This shim is the PC
 * stand-in for that hardware - the same role segatools / TeknoParrot play for
 * other Sega boards.
 *
 * It is loaded ONLY by the game's programs: SETUP renames their import of
 * WINMM.dll to wccfk.dll (code\helpers\hook.py), and this DLL passes the
 * three timer functions on to Windows' own winmm. It touches no other process. What it does:
 *  - logs every device open / file-mapping / DeviceIoControl, passing each
 *    straight through (observation);
 *  - blocks DHCP release/renew on the host NIC (it dropped the player's LAN);
 *  - answers the cabinet's NETWORK-ADDRESS question (2026-10-03): both programs
 *    look up this PC's own addresses (gethostbyname) and demand one in Sega's
 *    arcade network 192.168.46.0/24, else error 8001 "Network address error
 *    (DHCP)" - fatal for the cabinet. The hook presents ONE address,
 *    MXHOOK_NET_IP (default 127.0.0.1), and makes the game's
 *    inet_addr("192.168.46.0") return that address's /24 network, so the check
 *    passes with an address that really exists on this PC. MXHOOK_NET_IP=off
 *    turns this off.
 *
 *  - answers the server's start of logowin.exe itself (no process): see
 *    "logowin" below (2026-10-09; before, the kit put a stand-in exe there);
 *  - loads the kit's overlay (WCCF_PANEL, wccfpanel.dll) once the game's
 *    window is up, for seat 1 and the projector (2026-10-09; before, the
 *    kit's inject.exe wrote it into the game from outside);
 *  - gives the server (control_Release) the players' messages only whole
 *    (2026-10-11): a message in pieces crashed it - see "whole messages";
 *  - lets the link to the server wait out an internet outage (2026-10-16)
 *    instead of ending in Error 3000: see "patience";
 *  - SETTINGS > GRAPHICS' NEXT START rows (2026-10-18): anti-aliasing, the
 *    shadow maps and motion blur, patched in the game before
 *    it draws - see "graphics";
 *  - one line on the game's graphics card, its driver and Windows' D3D9-on-12
 *    layer (older Intel drivers of 12th-gen and later graphics, #89), and a warning to update
 *    an Intel driver that loses the picture there - see hook_CreateDevice.
 *  - keeps the game's window at the size it asked for when Windows cut it
 *    to a smaller screen (2026-11-23): see "window size".
 *
 * Load method : the game's renamed import (wccfk.dll in its folder; no process injection).
 * Hook method : IAT patch of the game module's imports (in-process), by name
 *               or by ordinal (ws2_32 functions are imported by ordinal).
 */

#include <windows.h>
#include <winioctl.h>
#define COBJMACROS
#include <d3d9.h>        /* graphics: the anti-alias check and the CreateDevice wrapper, through the game's own d3d9 - never linked */
#include <stdio.h>
#include <stddef.h>     /* offsetof: the vtable slots, checked against d3d9.h */
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "winmm_fwd.h"   /* forwards the game's 3 timer functions to Windows' own winmm */
#include "jvs.h"         /* the I/O board's guards: the error mark off, late answers dropped (2026-10-15) */
#include "pictures.h"    /* English pictures handed to the game as it loads Sega's (2026-10-15) */
#include "olddriver.h"   /* Intel drivers that lose the device on the D3D9-on-12 layer, the player's warning (#89) */
#pragma comment(lib, "user32.lib")   /* the overlay: EnumWindows, to see the game's window */
#pragma comment(lib, "advapi32.lib") /* RegGetValueA: Windows' compatibility layers on the game's file, in the log (#96) */

/* ---- logging ----------------------------------------------------------- */

static HANDLE           g_log = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION g_lock;
static LONG             g_ready = 0;
static int              g_verbose = 0;   /* set by env MXHOOK_VERBOSE: log every file open */
static int              g_ringedge = 0;  /* set by env MXHOOK_RINGEDGE=1: stand in for the mx devices */

static void open_log(void)
{
    /* one log per process, in the folder named by MXHOOK_LOG_DIR (the kit's play.py sets it); unset = no log */
    char dir[400], path[512];
    DWORD n = GetEnvironmentVariableA("MXHOOK_LOG_DIR", dir, sizeof(dir));
    if (n == 0 || n >= sizeof(dir))
        return;
    _snprintf(path, sizeof(path) - 1, "%s\\mxhook_%lu.log", dir, GetCurrentProcessId());
    path[sizeof(path) - 1] = 0;
    g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

static void logline(const char *fmt, ...)
{
    char    buf[1200];
    int     n;
    DWORD   wr;
    va_list ap;

    va_start(ap, fmt);
    n = _vsnprintf(buf, sizeof(buf) - 3, fmt, ap);
    va_end(ap);
    if (n < 0 || n > (int)sizeof(buf) - 3)
        n = (int)sizeof(buf) - 3;
    buf[n++] = '\r';
    buf[n++] = '\n';

    if (!InterlockedCompareExchange(&g_ready, 0, 0))
        return;
    EnterCriticalSection(&g_lock);
    if (g_log != INVALID_HANDLE_VALUE) {
        WriteFile(g_log, buf, (DWORD)n, &wr, NULL);
        FlushFileBuffers(g_log);           /* crash-safe: the game may fault */
    }
    LeaveCriticalSection(&g_lock);
}

/* case-insensitive substring, no CRT locale */
static int ci_has(const char *hay, const char *needle)
{
    size_t nl = strlen(needle);
    const char *p;
    for (p = hay; *p; p++)
        if (_strnicmp(p, needle, nl) == 0)
            return 1;
    return 0;
}

/* Is this CreateFile name worth logging? Device namespace, or a cabinet token.
 * Ordinary game files (textures, data) are skipped to keep the log readable. */
static int interesting_a(const char *n)
{
    if (!n)
        return 0;
    if (n[0] == '\\' && n[1] == '\\')      /* \\.\dev  \\?\dev  \\server */
        return 1;
    return ci_has(n, "moai")  || ci_has(n, "mx")      || ci_has(n, "5c49e1fe") ||
           ci_has(n, "keychip") || ci_has(n, "memcard") || ci_has(n, "eeprom") ||
           ci_has(n, "busram") || ci_has(n, "sram")    || ci_has(n, "jvs")      ||
           ci_has(n, "columba") || ci_has(n, "superio") || ci_has(n, "parallel");
}

static int interesting_w(LPCWSTR w)
{
    char tmp[600];
    int  i = 0;
    if (!w)
        return 0;
    for (; w[i] && i < 599; i++)
        tmp[i] = (char)(w[i] < 128 ? w[i] : '?');
    tmp[i] = 0;
    return interesting_a(tmp);
}

/* ---- winmm exports ------------------------------------------------------
 * We do NOT re-implement winmm. winmm.def (generated by _make_winmm_def.py)
 * forwards every real winmm export to winmm_orig.dll - a copy of the system
 * 32-bit winmm placed beside the game. So this proxy satisfies ALL importers
 * in the process (the exe's time*, glut32's joy*, DirectSound's wave*, ...),
 * not just the three the main exe uses. Our only added behaviour is DllMain,
 * below, installing the kernel32 IAT hooks. */

/* ---- real kernel32 originals (captured when we patch the IAT) ---------- */

typedef HANDLE (WINAPI *pfn_CreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *pfn_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *pfn_CreateFileMappingA)(HANDLE, LPSECURITY_ATTRIBUTES, DWORD, DWORD, DWORD, LPCSTR);
typedef HANDLE (WINAPI *pfn_OpenFileMappingA)(DWORD, BOOL, LPCSTR);
typedef BOOL   (WINAPI *pfn_DeviceIoControl)(HANDLE, DWORD, LPVOID, DWORD, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);

static pfn_CreateFileW        real_CreateFileW;
static pfn_CreateFileA        real_CreateFileA;
static pfn_CreateFileMappingA real_CreateFileMappingA;
static pfn_OpenFileMappingA   real_OpenFileMappingA;
static pfn_DeviceIoControl    real_DeviceIoControl;

typedef DWORD (WINAPI *pfn_IpAddr)(void *);   /* IpReleaseAddress / IpRenewAddress */
static pfn_IpAddr real_IpReleaseAddress;
static pfn_IpAddr real_IpRenewAddress;

/* ---- hooks: LOG-ONLY, every call passes through to the real function --- */

static HANDLE sram_open(void);
static HANDLE columba_open(void);

static HANDLE WINAPI hook_CreateFileW(LPCWSTR name, DWORD acc, DWORD share,
        LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl)
{
    HANDLE h;
    DWORD  err;
    if (g_ringedge && name && lstrcmpiW(name, L"\\\\.\\mxsram") == 0)
        return sram_open();
    if (g_ringedge && name && lstrcmpiW(name, L"\\\\.\\columba") == 0)
        return columba_open();
    h   = real_CreateFileW(name, acc, share, sa, disp, flags, tmpl);
    err = GetLastError();
    if (g_verbose || interesting_w(name))
        logline("CreateFileW   \"%S\"  access=0x%08lX -> %s  err=%lu  (h=0x%p)",
                name ? name : L"(null)", acc,
                h == INVALID_HANDLE_VALUE ? "FAIL" : "ok", err, h);
    SetLastError(err);          /* logging must not disturb the caller's last-error */
    return h;
}

static int    vcom_for_name(const char *name);     /* virtual serial ports, below */
static HANDLE vcom_open(int i);

/* ---- RingEdge mx devices (2026-10-04) -------------------------------------
 * In real-cabinet mode (IS_RINGEDGE=1) the player cabinet opens Sega's kernel drivers, which do not
 * exist on a PC. MXHOOK_RINGEDGE=1 makes this hook stand in for them, one at a time:
 *  - \\.\mxsram (battery-backed save memory, client amSramInit FUN_008317c0): a real file mxsram.bin in
 *    the working folder (2 MiB). amSramReadInternal / amSramWriteInternal use SetFilePointer + ReadFile /
 *    WriteFile, which work on the file as they are; the hook answers the device questions:
 *    0x9C406000 version (low word must be 1), 0x00070000 disk geometry (24 bytes), 0x9C406004 sector
 *    size (<= 0x800), 0x0007405C length (8 bytes).
 * Every other device the game opens is logged (and fails as before) so the next one can be added. */

#define MXDEV_MAX   16
#define DEV_SRAM    1
#define DEV_COLUMBA 2
#define SRAM_SIZE   (2 * 1024 * 1024)
#define SRAM_SECTOR 512
static struct { HANDLE h; int kind; } g_dev[MXDEV_MAX];

/* \\.\columba reads PHYSICAL memory (ioctl 0x9C406104, in: {address low, address high, unit, length}).
 * The game (amPlatform*, client FUN_00837e50 / FUN_00837f60) scans 0xF0000-0xFFFFF for the "_DMI_"
 * anchor, reads the SMBIOS table it points to, and keeps: type 0 texts 1-2 (BIOS version, date), type 1
 * text 0 (manufacturer), type 11 texts 0-4 (OEM). Texts are counted from 0. amPlatformGetBoardType
 * (FUN_00824070) wants OEM text 2 = "AAL" (RingEdge; "AAM" = RingWide), manufacturer "NEC", and OEM
 * text 4 not "AAL2" (else RingEdge 2); anything else -> unknown board -> a NULL table -> the crash at
 * ArcadeManager::initialize (FUN_007a5560). This is a fake BIOS area built to those rules. */
#define DMI_BASE   0xE0000
#define DMI_SIZE   0x20000
#define DMI_TABLE  0xE0000
#define DMI_ANCHOR 0xF0010
static unsigned char g_dmi[DMI_SIZE];

static int dmi_put(int at, const void *data, int n)
{
    memcpy(g_dmi + at, data, n);
    return at + n;
}

static int dmi_texts(int at, const char *const *texts, int n)
{
    int i;
    for (i = 0; i < n; i++)
        at = dmi_put(at, texts[i], (int)strlen(texts[i]) + 1);
    g_dmi[at++] = 0;                 /* the empty string that ends the set */
    return at;
}

static void dmi_build(void)
{
    static const unsigned char t0[18] = { 0, 18, 0, 0, 1, 2, 0x00, 0xE8, 3, 0x0F, 0, 0, 0, 0, 0, 0, 0, 0 };
    static const char *const s0[] = { "Phoenix Technologies, LTD", "6.00 PG", "06/20/2008" };
    static const unsigned char t1[8]  = { 1, 8, 1, 0, 1, 2, 3, 4 };
    static const char *const s1[] = { "NEC", "RingEdge", "1.00", "AAL0000000000" };
    static const unsigned char t11[5] = { 11, 5, 2, 0, 5 };
    static const char *const s11[] = { "SEGA", "RINGEDGE", "AAL", "0", " " };
    static const unsigned char t127[4] = { 127, 4, 3, 0 };
    int at = DMI_TABLE - DMI_BASE, start = at, len, i;
    unsigned char a[15], sum = 0;
    ZeroMemory(g_dmi, sizeof(g_dmi));
    at = dmi_put(at, t0, sizeof(t0));
    at = dmi_texts(at, s0, 3);
    at = dmi_put(at, t1, sizeof(t1));
    at = dmi_texts(at, s1, 4);
    at = dmi_put(at, t11, sizeof(t11));
    at = dmi_texts(at, s11, 5);
    at = dmi_put(at, t127, sizeof(t127));
    g_dmi[at++] = 0;
    g_dmi[at++] = 0;
    len = at - start;
    memcpy(a, "_DMI_", 5);
    a[5] = 0;
    a[6] = (unsigned char)len;
    a[7] = (unsigned char)(len >> 8);
    a[8] = (unsigned char)(DMI_TABLE & 0xFF);
    a[9] = (unsigned char)((DMI_TABLE >> 8) & 0xFF);
    a[10] = (unsigned char)((DMI_TABLE >> 16) & 0xFF);
    a[11] = 0;
    a[12] = 4;                       /* number of structures */
    a[13] = 0;
    a[14] = 0x25;                    /* SMBIOS 2.5 */
    for (i = 0; i < 15; i++)
        sum += a[i];
    a[5] = (unsigned char)(0 - sum);
    dmi_put(DMI_ANCHOR - DMI_BASE, a, 15);
}

static int mxdev_kind(HANDLE h)
{
    int i;
    if (!h || h == INVALID_HANDLE_VALUE)
        return 0;
    for (i = 0; i < MXDEV_MAX; i++)
        if (g_dev[i].h == h)
            return g_dev[i].kind;
    return 0;
}

static void mxdev_add(HANDLE h, int kind)
{
    int i;
    for (i = 0; i < MXDEV_MAX; i++)
        if (!g_dev[i].h) {
            g_dev[i].h = h;
            g_dev[i].kind = kind;
            return;
        }
}

static void mxdev_forget(HANDLE h)
{
    int i;
    for (i = 0; i < MXDEV_MAX; i++)
        if (g_dev[i].h == h)
            g_dev[i].h = NULL;
}

static HANDLE sram_open(void)
{
    LARGE_INTEGER size;
    HANDLE h = real_CreateFileA("mxsram.bin", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        logline("mxsram: cannot open mxsram.bin (err %lu)", GetLastError());
        return h;
    }
    if (GetFileSizeEx(h, &size) && size.QuadPart < SRAM_SIZE) {
        LARGE_INTEGER end;
        end.QuadPart = SRAM_SIZE;
        SetFilePointerEx(h, end, NULL, FILE_BEGIN);
        SetEndOfFile(h);
        end.QuadPart = 0;
        SetFilePointerEx(h, end, NULL, FILE_BEGIN);
        logline("mxsram: new mxsram.bin, %d bytes of zeros", SRAM_SIZE);
    }
    mxdev_add(h, DEV_SRAM);
    logline("mxsram: \\\\.\\mxsram -> mxsram.bin (h=0x%p)", h);
    SetLastError(0);
    return h;
}

static HANDLE columba_open(void)
{
    HANDLE h = real_CreateFileA("NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                NULL, OPEN_EXISTING, 0, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        dmi_build();
        mxdev_add(h, DEV_COLUMBA);
    }
    logline("columba: \\\\.\\columba -> fake BIOS area 0x%05X-0x%05X, SMBIOS table at 0x%05X, anchor at 0x%05X (h=0x%p)",
            DMI_BASE, DMI_BASE + DMI_SIZE - 1, DMI_TABLE, DMI_ANCHOR, h);
    SetLastError(0);
    return h;
}

/* Answers a device question; returns 1 if handled (result in *ok), 0 to pass through. */
static int mxdev_ioctl(HANDLE h, DWORD code, LPVOID ib, DWORD is, LPVOID ob, DWORD os, LPDWORD ret, BOOL *ok)
{
    int kind = mxdev_kind(h);
    DWORD n = 0;
    if (!kind)
        return 0;
    *ok = FALSE;
    if (kind == DEV_COLUMBA) {
        DWORD addr, i;
        if (code != 0x9C406104 || is < 16 || !ib || !ob) {
            logline("columba: unhandled ioctl 0x%08lX (in %lu out %lu)", code, is, os);
            SetLastError(ERROR_INVALID_FUNCTION);
            return 1;
        }
        addr = ((DWORD *)ib)[0];
        for (i = 0; i < os; i++) {
            DWORD p = addr + i;
            ((unsigned char *)ob)[i] = (p >= DMI_BASE && p < DMI_BASE + DMI_SIZE) ? g_dmi[p - DMI_BASE] : 0;
        }
        logline("columba: read %lu bytes at physical 0x%05lX", os, addr);
        n = os;
    } else if (kind == DEV_SRAM) {
        if (code == 0x9C406000 && os >= 4) {
            *(DWORD *)ob = 1;
            n = 4;
        } else if (code == 0x00070000 && os >= sizeof(DISK_GEOMETRY)) {
            DISK_GEOMETRY *g = (DISK_GEOMETRY *)ob;
            ZeroMemory(g, sizeof(*g));
            g->Cylinders.QuadPart = 1;
            g->MediaType = FixedMedia;
            g->TracksPerCylinder = 1;
            g->SectorsPerTrack = SRAM_SIZE / SRAM_SECTOR;
            g->BytesPerSector = SRAM_SECTOR;
            n = sizeof(DISK_GEOMETRY);
        } else if (code == 0x9C406004 && os >= 4) {
            *(DWORD *)ob = SRAM_SECTOR;
            n = 4;
        } else if (code == 0x0007405C && os >= 8) {
            ((LARGE_INTEGER *)ob)->QuadPart = SRAM_SIZE;
            n = 8;
        } else {
            logline("mxsram: unhandled ioctl 0x%08lX (out %lu)", code, os);
            SetLastError(ERROR_INVALID_FUNCTION);
            return 1;
        }
    }
    if (ret)
        *ret = n;
    *ok = TRUE;
    return 1;
}

static HANDLE WINAPI hook_CreateFileA(LPCSTR name, DWORD acc, DWORD share,
        LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl)
{
    HANDLE h;
    DWORD  err;
    int    vi = vcom_for_name(name);
    if (vi >= 0)
        return vcom_open(vi);
    h   = real_CreateFileA(name, acc, share, sa, disp, flags, tmpl);
    err = GetLastError();
    if (g_verbose || interesting_a(name))
        logline("CreateFileA   \"%s\"  access=0x%08lX -> %s  err=%lu  (h=0x%p)",
                name ? name : "(null)", acc,
                h == INVALID_HANDLE_VALUE ? "FAIL" : "ok", err, h);
    SetLastError(err);          /* logging must not disturb the caller's last-error */
    return h;
}

static HANDLE WINAPI hook_CreateFileMappingA(HANDLE fh, LPSECURITY_ATTRIBUTES sa,
        DWORD prot, DWORD hi, DWORD lo, LPCSTR name)
{
    HANDLE h   = real_CreateFileMappingA(fh, sa, prot, hi, lo, name);
    DWORD  err = GetLastError();
    logline("CreateFileMappingA  \"%s\"  size=%lu -> 0x%p  err=%lu",
            name ? name : "(anon)", lo, h, err);
    SetLastError(err);          /* game checks ERROR_ALREADY_EXISTS here */
    return h;
}

static HANDLE WINAPI hook_OpenFileMappingA(DWORD acc, BOOL inherit, LPCSTR name)
{
    HANDLE h   = real_OpenFileMappingA(acc, inherit, name);
    DWORD  err = GetLastError();
    logline("OpenFileMappingA    \"%s\"  -> %s  err=%lu  (h=0x%p)",
            name ? name : "(null)", h ? "FOUND" : "NOT FOUND", err, h);
    SetLastError(err);
    return h;
}

static int mxdev_ioctl(HANDLE h, DWORD code, LPVOID ib, DWORD is, LPVOID ob, DWORD os, LPDWORD ret, BOOL *ok);

static BOOL WINAPI hook_DeviceIoControl(HANDLE h, DWORD code, LPVOID ib, DWORD is,
        LPVOID ob, DWORD os, LPDWORD ret, LPOVERLAPPED ov)
{
    BOOL  r;
    DWORD err;
    if (g_ringedge && mxdev_ioctl(h, code, ib, is, ob, os, ret, &r)) {
        err = GetLastError();
        logline("DeviceIoControl     h=0x%p  ioctl=0x%08lX  inSz=%lu outSz=%lu -> %s (emulated)",
                h, code, is, os, r ? "ok" : "FAIL");
        SetLastError(err);
        return r;
    }
    r   = real_DeviceIoControl(h, code, ib, is, ob, os, ret, ov);
    err = GetLastError();
    logline("DeviceIoControl     h=0x%p  ioctl=0x%08lX  inSz=%lu outSz=%lu -> %s  err=%lu",
            h, code, is, os, r ? "ok" : "FAIL", err);
    SetLastError(err);
    return r;
}

/* ---- iphlpapi stubs ----------------------------------------------------
 * On boot the game does a DHCP release/renew (IpReleaseAddress + IpRenewAddress) on a host NIC
 * it enumerates - normal for a cabinet that owns its network, but on this PC it DROPS the real
 * LAN (the "cable keeps disconnecting"). These stubs return NO_ERROR without touching any adapter,
 * so the game believes it configured its network and the host connection is never disturbed. */
static DWORD WINAPI hook_IpReleaseAddress(void *info)
{
    (void)info;
    logline("IpReleaseAddress  BLOCKED (would release the host DHCP lease) -> NO_ERROR");
    return 0;   /* NO_ERROR */
}
static DWORD WINAPI hook_IpRenewAddress(void *info)
{
    (void)info;
    logline("IpRenewAddress    BLOCKED (would renew the host DHCP lease) -> NO_ERROR");
    return 0;   /* NO_ERROR */
}

/* ---- the cabinet's network address --------------------------------------
 * client FUN_004584c0 / control FUN_00409a80: gethostname -> gethostbyname, then for each address
 * test (addr & inet_addr("255.255.255.0")) == inet_addr("192.168.46.0"); every address before a match
 * sets error 8001. We answer gethostbyname(<this PC>) with ONE address (MXHOOK_NET_IP) and
 * inet_addr("192.168.46.0") with that address's /24 network. Nothing else is changed. */

typedef struct hostent *(WINAPI *pfn_gethostbyname)(const char *);
typedef unsigned long   (WINAPI *pfn_inet_addr)(const char *);
typedef int             (WINAPI *pfn_gethostname)(char *, int);
static pfn_gethostbyname real_gethostbyname;
static pfn_inet_addr     real_inet_addr;

static int            g_net_on = 0;
static char           g_net_ip[32];
static struct in_addr g_net_addr;
static char          *g_net_list[2];
static char          *g_net_alias[1];
static char           g_net_name[256];
static struct hostent g_net_host;

static int parse_ipv4(const char *s, struct in_addr *out)
{
    unsigned a, b, c, d;
    char tail;
    if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &tail) != 4 || a > 255 || b > 255 || c > 255 || d > 255)
        return 0;
    out->S_un.S_un_b.s_b1 = (u_char)a;
    out->S_un.S_un_b.s_b2 = (u_char)b;
    out->S_un.S_un_b.s_b3 = (u_char)c;
    out->S_un.S_un_b.s_b4 = (u_char)d;
    return 1;
}

static void net_setup(void)
{
    char v[64];
    DWORD n = GetEnvironmentVariableA("MXHOOK_NET_IP", v, sizeof(v));
    if (n == 0 || n >= sizeof(v))
        lstrcpyA(v, "127.0.0.1");
    if (lstrcmpiA(v, "off") == 0) {
        logline("network address: OFF (MXHOOK_NET_IP=off) - the game sees this PC's real addresses");
        return;
    }
    if (!parse_ipv4(v, &g_net_addr)) {
        logline("network address: MXHOOK_NET_IP=\"%s\" is not an IPv4 address - OFF", v);
        return;
    }
    lstrcpynA(g_net_ip, v, sizeof(g_net_ip));
    g_net_list[0] = (char *)&g_net_addr;
    g_net_list[1] = NULL;
    g_net_alias[0] = NULL;
    g_net_host.h_name = g_net_name;
    g_net_host.h_aliases = g_net_alias;
    g_net_host.h_addrtype = AF_INET;
    g_net_host.h_length = 4;
    g_net_host.h_addr_list = g_net_list;
    g_net_on = 1;
}

static int is_this_pc(const char *name)
{
    char me[256];
    pfn_gethostname gh;
    HMODULE ws = GetModuleHandleA("ws2_32.dll");
    if (!name || !*name)
        return 1;
    gh = ws ? (pfn_gethostname)GetProcAddress(ws, "gethostname") : NULL;
    if (!gh || gh(me, sizeof(me)) != 0)
        return 0;
    if (lstrcmpiA(name, me) != 0)
        return 0;
    lstrcpynA(g_net_name, me, sizeof(g_net_name));
    return 1;
}

static struct hostent *WINAPI hook_gethostbyname(const char *name)
{
    if (g_net_on && is_this_pc(name)) {
        logline("gethostbyname(\"%s\") -> %s only  (MXHOOK_NET_IP; the real list is not shown to the game)",
                name ? name : "", g_net_ip);
        return &g_net_host;
    }
    return real_gethostbyname(name);
}

static unsigned long WINAPI hook_inet_addr(const char *cp)
{
    if (g_net_on && cp && lstrcmpA(cp, "192.168.46.0") == 0) {
        unsigned long net = g_net_addr.S_un.S_addr & 0x00FFFFFFUL;   /* first three octets, network order */
        logline("inet_addr(\"192.168.46.0\") -> %u.%u.%u.0  (the arcade network = MXHOOK_NET_IP's /24)",
                g_net_addr.S_un.S_un_b.s_b1, g_net_addr.S_un.S_un_b.s_b2, g_net_addr.S_un.S_un_b.s_b3);
        return net;
    }
    return real_inet_addr(cp);
}

/* ---- IAT patch (operates on our own host process, in-memory) ----------- */

/* ---- virtual serial ports (2026-10-04) ----------------------------------
 * The player cabinet's Club Team Card reader is a serial device: client FUN_004d5820 opens "COM1"
 * (COM3 on a real cabinet), 115200 8N1, then polls ClearCommError for bytes and reads exactly those.
 * MXHOOK_COM = "COM1=\\.\pipe\wccf_icc_seat1" (several separated by ';') makes CreateFileA of that
 * port open the named pipe instead; a stand-in reader (code/hardware/card_reader.py) is the pipe's server.
 * On such a handle the comm functions succeed, ClearCommError reports the bytes waiting in the pipe,
 * and ReadFile waits at most the port's timeouts (capped at 1 s) and never for more than is there.
 * Without MXHOOK_COM nothing here is installed. */

#define MAX_VCOM 4
typedef struct {
    char         com[16];
    char         pipe[200];
    HANDLE       h;
    DCB          dcb;
    COMMTIMEOUTS to;
    int          jvs;        /* the I/O board ("mxjvs"): overlapped I/O and the JVS sense line */
    int          addressed;  /* JVS: the game sent "set address" (F1) since its last reset (F0 D9) */
} vcom_t;
/* CORRECTION (2026-10-04, .work/jvs_init_debug.md): on "\\.\mxjvs" (JVS mode 2) the game sends every
 * command as DeviceIoControl 0x9C402000, which this hook does not serve. FUN_008387b0 / FUN_00838850
 * below are the MODE 0 helpers, used on "COM4" - seat 1's exe is patched to mode 0 for that reason.
 * The I/O board (2026-10-04): client amJvstDriverSetup FUN_008398c0 opens "\\.\mxjvs" OVERLAPPED;
 * FUN_008387b0 / FUN_00838850 write and read with an OVERLAPPED and wait 150 ms on its event, and
 * assume a completed read delivered every byte asked for. With MXHOOK_COM "mxjvs=\\.\pipe\..." the
 * board stand-in (code/hardware/io_board.py) serves it; these requests are completed at once (event set) or,
 * if the bytes do not come within ~120 ms, left "pending" so the game's own 150 ms timeout applies.
 * The SENSE line comes from GetCommModemStatus (FUN_00839730: DSR 0x20, RLSD 0x80 -> 0..3); the node
 * setup (code around 0x0082DA0A / 0x0082DB9F) reads 2 = no board, 3 = a board without an address,
 * 1 = all boards addressed. So: no bits until the game has sent F1 (set address), then DSR. */
static vcom_t g_vcom[MAX_VCOM];
static int    g_nvcom = 0;

typedef BOOL (WINAPI *pfn_GetCommState)(HANDLE, LPDCB);
typedef BOOL (WINAPI *pfn_SetupComm)(HANDLE, DWORD, DWORD);
typedef BOOL (WINAPI *pfn_PurgeComm)(HANDLE, DWORD);
typedef BOOL (WINAPI *pfn_GetCommTimeouts)(HANDLE, LPCOMMTIMEOUTS);
typedef BOOL (WINAPI *pfn_GetCommModemStatus)(HANDLE, LPDWORD);
typedef BOOL (WINAPI *pfn_ClearCommError)(HANDLE, LPDWORD, LPCOMSTAT);
typedef BOOL (WINAPI *pfn_ReadFile)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
typedef BOOL (WINAPI *pfn_WriteFile)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
typedef BOOL (WINAPI *pfn_GetOverlappedResult)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
typedef BOOL (WINAPI *pfn_CancelIo)(HANDLE);
typedef BOOL (WINAPI *pfn_CloseHandle)(HANDLE);
static pfn_WriteFile           real_WriteFile;
static pfn_GetOverlappedResult real_GetOverlappedResult;
static pfn_CancelIo            real_CancelIo;
static pfn_GetCommState       real_GetCommState, real_SetCommState;
static pfn_SetupComm          real_SetupComm;
static pfn_PurgeComm          real_PurgeComm;
static pfn_GetCommTimeouts    real_GetCommTimeouts, real_SetCommTimeouts;
static pfn_GetCommModemStatus real_GetCommModemStatus;
static pfn_ClearCommError     real_ClearCommError;
static pfn_ReadFile           real_ReadFile;
static pfn_CloseHandle        real_CloseHandle;

static void vcom_setup(void)
{
    char  all[1024], *item, *next;
    DWORD n = GetEnvironmentVariableA("MXHOOK_COM", all, sizeof(all));
    if (n == 0 || n >= sizeof(all))
        return;
    for (item = all; item && *item && g_nvcom < MAX_VCOM; item = next) {
        char *eq;
        next = strchr(item, ';');
        if (next)
            *next++ = 0;
        eq = strchr(item, '=');
        if (!eq || eq == item || eq - item >= (int)sizeof(g_vcom[0].com))
            continue;
        *eq = 0;
        lstrcpynA(g_vcom[g_nvcom].com, item, sizeof(g_vcom[0].com));
        lstrcpynA(g_vcom[g_nvcom].pipe, eq + 1, sizeof(g_vcom[0].pipe));
        /* the I/O board: "mxjvs", or any port served by the JVS stand-in's pipe. In JVS mode 0 (seat 1's
         * patch 0x004D91C9 push 1 -> push 0) the game opens the board as "COM4" (FUN_0082d5b0). */
        {
            char low[sizeof(g_vcom[0].pipe)];
            lstrcpynA(low, eq + 1, sizeof(low));
            _strlwr(low);
            g_vcom[g_nvcom].jvs = (lstrcmpiA(item, "mxjvs") == 0) || strstr(low, "jvs") != NULL;
        }
        g_nvcom++;
    }
}

static int vcom_for_name(const char *name)
{
    int i;
    if (!name)
        return -1;
    if (_strnicmp(name, "\\\\.\\", 4) == 0)
        name += 4;
    for (i = 0; i < g_nvcom; i++)
        if (lstrcmpiA(name, g_vcom[i].com) == 0)
            return i;
    return -1;
}

static int vcom_for_handle(HANDLE h)
{
    int i;
    if (!h || h == INVALID_HANDLE_VALUE)
        return -1;
    for (i = 0; i < g_nvcom; i++)
        if (g_vcom[i].h == h)
            return i;
    return -1;
}

static DWORD vcom_waiting(HANDLE h)
{
    DWORD avail = 0;
    if (!PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL))
        avail = 0;
    return avail;
}

static HANDLE vcom_open(int i)
{
    HANDLE h = real_CreateFileA(g_vcom[i].pipe, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    DWORD  err = GetLastError();
    if (h != INVALID_HANDLE_VALUE) {
        DWORD mode = PIPE_READMODE_BYTE;
        SetNamedPipeHandleState(h, &mode, NULL, NULL);
        ZeroMemory(&g_vcom[i].dcb, sizeof(DCB));
        g_vcom[i].dcb.DCBlength = sizeof(DCB);
        g_vcom[i].dcb.BaudRate = 115200;
        g_vcom[i].dcb.ByteSize = 8;
        g_vcom[i].dcb.fBinary = 1;
        ZeroMemory(&g_vcom[i].to, sizeof(COMMTIMEOUTS));
        g_vcom[i].h = h;
    }
    logline("virtual port %s -> pipe %s : %s (err %lu)", g_vcom[i].com, g_vcom[i].pipe,
            h == INVALID_HANDLE_VALUE ? "NO READER (pipe not there)" : "connected", err);
    SetLastError(h == INVALID_HANDLE_VALUE ? ERROR_FILE_NOT_FOUND : 0);
    return h;
}

static BOOL WINAPI hook_GetCommState(HANDLE h, LPDCB d)
{
    int i = vcom_for_handle(h);
    if (i < 0)
        return real_GetCommState(h, d);
    *d = g_vcom[i].dcb;
    return TRUE;
}

static BOOL WINAPI hook_SetCommState(HANDLE h, LPDCB d)
{
    int i = vcom_for_handle(h);
    if (i < 0)
        return real_SetCommState(h, d);
    g_vcom[i].dcb = *d;
    logline("virtual port %s: SetCommState %lu baud, %d bits, parity %d, stop %d", g_vcom[i].com,
            d->BaudRate, d->ByteSize, d->Parity, d->StopBits);
    return TRUE;
}

static BOOL WINAPI hook_SetupComm(HANDLE h, DWORD in, DWORD out)
{
    return vcom_for_handle(h) < 0 ? real_SetupComm(h, in, out) : TRUE;
}

static BOOL WINAPI hook_PurgeComm(HANDLE h, DWORD flags)
{
    char  junk[256];
    DWORD got;
    if (vcom_for_handle(h) < 0)
        return real_PurgeComm(h, flags);
    if (flags & PURGE_RXCLEAR)
        while (vcom_waiting(h) > 0 && real_ReadFile(h, junk, min(vcom_waiting(h), sizeof(junk)), &got, NULL) && got)
            ;
    return TRUE;
}

static BOOL WINAPI hook_GetCommTimeouts(HANDLE h, LPCOMMTIMEOUTS t)
{
    int i = vcom_for_handle(h);
    if (i < 0)
        return real_GetCommTimeouts(h, t);
    *t = g_vcom[i].to;
    return TRUE;
}

static BOOL WINAPI hook_SetCommTimeouts(HANDLE h, LPCOMMTIMEOUTS t)
{
    int i = vcom_for_handle(h);
    if (i < 0)
        return real_SetCommTimeouts(h, t);
    g_vcom[i].to = *t;
    return TRUE;
}

static BOOL WINAPI hook_GetCommModemStatus(HANDLE h, LPDWORD s)
{
    int i = vcom_for_handle(h);
    if (i < 0)
        return real_GetCommModemStatus(h, s);
    if (g_vcom[i].jvs)
        *s = g_vcom[i].addressed ? MS_DSR_ON : 0;    /* sense: 1 = addressed, 3 = board waiting */
    else
        *s = MS_CTS_ON | MS_DSR_ON;
    return TRUE;
}

/* A request on a virtual port is finished at once: the OVERLAPPED says done and its event is set. */
static BOOL vcom_complete(LPOVERLAPPED ov, LPDWORD got, DWORD n)
{
    if (got)
        *got = n;
    if (ov) {
        ov->Internal = 0;                /* STATUS_SUCCESS */
        ov->InternalHigh = n;
        if (ov->hEvent)
            SetEvent(ov->hEvent);
    }
    return TRUE;
}

/* JVS: watch what the game sends for reset (F0 D9) and set address (F1 n), to drive the sense line. */
static void jvs_watch(int i, const unsigned char *p, DWORD n)
{
    DWORD k;
    for (k = 0; k + 1 < n; k++) {
        if (p[k] == 0xF0 && p[k + 1] == 0xD9 && g_vcom[i].addressed) {
            g_vcom[i].addressed = 0;
            logline("JVS: reset seen - sense = board waiting for an address");
        } else if (p[k] == 0xF1 && !g_vcom[i].addressed) {
            g_vcom[i].addressed = 1;
            logline("JVS: set address %u seen - sense = all addressed", p[k + 1]);
        }
    }
}

static LONG g_jvs_drops = 0, g_jvs_dropped = 0;

static BOOL WINAPI hook_WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD put, LPOVERLAPPED ov)
{
    int   i = vcom_for_handle(h);
    DWORD done = 0, late;
    BOOL  r;
    if (i < 0)
        return real_WriteFile(h, buf, n, put, ov);
    if (g_vcom[i].jvs) {
        jvs_watch(i, (const unsigned char *)buf, n);
        /* a new request: anything still waiting answers a poll the game gave up on (jvs.h) - never hand it to this one */
        if ((late = jvs_drop(h, real_ReadFile)) > 0) {
            LONG k = InterlockedIncrement(&g_jvs_drops);
            InterlockedExchangeAdd(&g_jvs_dropped, (LONG)late);
            if (k <= 5 || k % 100 == 0)
                logline("JVS: %lu byte(s) of late answers dropped before a new poll (%ld times so far, %ld bytes in all)",
                        late, k, g_jvs_dropped);
        }
    }
    r = real_WriteFile(h, buf, n, &done, NULL);     /* the pipe is synchronous */
    if (!r)
        return FALSE;
    return vcom_complete(ov, put, done);
}

static BOOL WINAPI hook_GetOverlappedResult(HANDLE h, LPOVERLAPPED ov, LPDWORD got, BOOL wait)
{
    if (vcom_for_handle(h) < 0)
        return real_GetOverlappedResult(h, ov, got, wait);
    if (got)
        *got = (DWORD)ov->InternalHigh;
    return TRUE;
}

static BOOL WINAPI hook_CancelIo(HANDLE h)
{
    return vcom_for_handle(h) < 0 ? real_CancelIo(h) : TRUE;
}

static BOOL WINAPI hook_ClearCommError(HANDLE h, LPDWORD errs, LPCOMSTAT st)
{
    if (vcom_for_handle(h) < 0)
        return real_ClearCommError(h, errs, st);
    if (errs)
        *errs = 0;
    if (st) {
        ZeroMemory(st, sizeof(COMSTAT));
        st->cbInQue = vcom_waiting(h);
    }
    return TRUE;
}

static BOOL WINAPI hook_ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED ov)
{
    int   i = vcom_for_handle(h);
    DWORD limit, waited = 0, avail, done = 0;
    if (i < 0)
        return real_ReadFile(h, buf, n, got, ov);
    if (ov) {
        /* overlapped (the I/O board): wait for ALL n bytes; if they do not come, leave it "pending" */
        while ((avail = vcom_waiting(h)) < n && waited < 120) {
            Sleep(1);
            waited++;
        }
        if (avail < n) {
            SetLastError(ERROR_IO_PENDING);
            return FALSE;
        }
        if (!real_ReadFile(h, buf, n, &done, NULL))
            return FALSE;
        return vcom_complete(ov, got, done);
    }
    limit = g_vcom[i].to.ReadTotalTimeoutConstant + g_vcom[i].to.ReadTotalTimeoutMultiplier * n;
    if (g_vcom[i].to.ReadIntervalTimeout == MAXDWORD && limit == 0)
        limit = 0;                       /* "return at once with what is there" */
    else if (limit == 0 || limit > 1000)
        limit = 1000;                    /* a real port would block; never hang the game */
    while ((avail = vcom_waiting(h)) == 0 && waited < limit) {
        Sleep(1);
        waited++;
    }
    if (avail == 0) {
        if (got)
            *got = 0;
        return TRUE;
    }
    if (!real_ReadFile(h, buf, min(n, avail), &done, NULL))
        return FALSE;
    if (got)
        *got = done;
    return TRUE;
}

static BOOL WINAPI hook_CloseHandle(HANDLE h)
{
    int i = vcom_for_handle(h);
    if (i >= 0) {
        logline("virtual port %s closed", g_vcom[i].com);
        g_vcom[i].h = NULL;
    }
    if (g_ringedge)
        mxdev_forget(h);
    return real_CloseHandle(h);
}

/* fn != NULL: match the import by name; fn == NULL: match it by ordinal `ord`. */
static void *patch_iat_any(HMODULE mod, const char *dll, const char *fn, WORD ord, void *newfn)
{
    BYTE                     *base = (BYTE *)mod;
    IMAGE_DOS_HEADER         *dos  = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS         *nt;
    IMAGE_DATA_DIRECTORY      d;
    IMAGE_IMPORT_DESCRIPTOR  *imp;

    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return NULL;
    nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    d  = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!d.VirtualAddress)
        return NULL;
    imp = (IMAGE_IMPORT_DESCRIPTOR *)(base + d.VirtualAddress);

    for (; imp->Name; imp++) {
        const char       *dn = (const char *)(base + imp->Name);
        IMAGE_THUNK_DATA *oft, *ft;
        if (lstrcmpiA(dn, dll) != 0)
            continue;
        if (!imp->OriginalFirstThunk)      /* need the name/ordinal table to match */
            continue;
        oft = (IMAGE_THUNK_DATA *)(base + imp->OriginalFirstThunk);
        ft  = (IMAGE_THUNK_DATA *)(base + imp->FirstThunk);
        for (; oft->u1.AddressOfData; oft++, ft++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            void  *orig;
            DWORD  prot;
            if (oft->u1.Ordinal & IMAGE_ORDINAL_FLAG) {
                if (fn || IMAGE_ORDINAL(oft->u1.Ordinal) != ord)
                    continue;
            } else {
                if (!fn)
                    continue;
                ibn = (IMAGE_IMPORT_BY_NAME *)(base + oft->u1.AddressOfData);
                if (lstrcmpA((const char *)ibn->Name, fn) != 0)
                    continue;
            }
            orig = (void *)ft->u1.Function;
            if (!VirtualProtect(&ft->u1.Function, sizeof(void *), PAGE_READWRITE, &prot))
                return NULL;
            ft->u1.Function = (ULONG_PTR)newfn;
            VirtualProtect(&ft->u1.Function, sizeof(void *), prot, &prot);
            return orig;
        }
    }
    return NULL;
}

static void *patch_iat(HMODULE mod, const char *dll, const char *fn, void *newfn)
{
    return patch_iat_any(mod, dll, fn, 0, newfn);
}

/* Hook a kernel32 import; the original is returned even if the exe does not import it (then the hook
 * is simply not installed), so a real_ pointer is never NULL. *installed counts the hooks that took. */
static void *hook_k32(HMODULE exe, const char *fn, void *newfn, int *installed)
{
    void *orig = patch_iat(exe, "kernel32.dll", fn, newfn);
    if (orig)
        (*installed)++;
    else
        orig = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), fn);
    return orig;
}

static void install_vcom_hooks(HMODULE exe)
{
    int n = 0, i;
    vcom_setup();
    if (g_nvcom == 0)
        return;
    real_GetCommState       = (pfn_GetCommState)       hook_k32(exe, "GetCommState",       hook_GetCommState, &n);
    real_SetCommState       = (pfn_GetCommState)       hook_k32(exe, "SetCommState",       hook_SetCommState, &n);
    real_SetupComm          = (pfn_SetupComm)          hook_k32(exe, "SetupComm",          hook_SetupComm, &n);
    real_PurgeComm          = (pfn_PurgeComm)          hook_k32(exe, "PurgeComm",          hook_PurgeComm, &n);
    real_GetCommTimeouts    = (pfn_GetCommTimeouts)    hook_k32(exe, "GetCommTimeouts",    hook_GetCommTimeouts, &n);
    real_SetCommTimeouts    = (pfn_GetCommTimeouts)    hook_k32(exe, "SetCommTimeouts",    hook_SetCommTimeouts, &n);
    real_GetCommModemStatus = (pfn_GetCommModemStatus) hook_k32(exe, "GetCommModemStatus", hook_GetCommModemStatus, &n);
    real_ClearCommError     = (pfn_ClearCommError)     hook_k32(exe, "ClearCommError",     hook_ClearCommError, &n);
    real_ReadFile           = (pfn_ReadFile)           hook_k32(exe, "ReadFile",           hook_ReadFile, &n);
    real_WriteFile          = (pfn_WriteFile)          hook_k32(exe, "WriteFile",          hook_WriteFile, &n);
    real_GetOverlappedResult = (pfn_GetOverlappedResult) hook_k32(exe, "GetOverlappedResult", hook_GetOverlappedResult, &n);
    real_CancelIo           = (pfn_CancelIo)           hook_k32(exe, "CancelIo",           hook_CancelIo, &n);
    real_CloseHandle        = (pfn_CloseHandle)        hook_k32(exe, "CloseHandle",        hook_CloseHandle, &n);
    for (i = 0; i < g_nvcom; i++)
        logline("virtual port %s -> %s%s (serial hooks installed: %d of 13)", g_vcom[i].com, g_vcom[i].pipe,
                g_vcom[i].jvs ? " [JVS I/O board]" : "", n);
}

/* ---- logowin.exe (2026-10-09) -------------------------------------------
 * control_Release starts Sega's logowin.exe for its logo and error screens
 * (FUN_00453bd0: CreateProcessA("logowin.exe", "logowin.exe error=..." or
 * "... warning=.. sega=.. allnet=.. mainid=.. keychipid=..")) - a white,
 * always-on-top window over the whole screen. It only ever asks whether it
 * still runs (GetExitCodeProcess == STILL_ACTIVE, FUN_00453f70) and, to end
 * it, posts WM_CLOSE to the window "logowin" or calls TerminateProcess
 * (FUN_00453ef0). So no program is started: the message goes to
 * logowin_messages.txt in the current folder (the game's), as the kit's
 * stand-in logowin.exe wrote it, and the server gets a handle to its own
 * process with query rights only - "still running", as the stand-in was until
 * the server ended, and a TerminateProcess on it fails harmlessly. The
 * stand-in, a windowless exe that waited on its parent, was what antivirus
 * programs flagged. Any other CreateProcessA (match_Release, FPR_Emu) passes. */

typedef BOOL (WINAPI *pfn_CreateProcessA)(LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD,
                                          LPVOID, LPCSTR, LPSTARTUPINFOA, LPPROCESS_INFORMATION);
static pfn_CreateProcessA real_CreateProcessA;

static int is_logowin(LPCSTR app, LPCSTR cmd)
{
    const char *p = app ? app : cmd, *base;
    if (!p)
        return 0;
    base = strrchr(p, '\\');
    base = base ? base + 1 : p;
    return _strnicmp(base, "logowin.exe", 11) == 0 && (base[11] == 0 || base[11] == ' ' || base[11] == '"');
}

static BOOL WINAPI hook_CreateProcessA(LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
                                       BOOL inherit, DWORD flags, LPVOID env, LPCSTR dir, LPSTARTUPINFOA si,
                                       LPPROCESS_INFORMATION pi)
{
    HANDLE me = GetCurrentProcess(), h = NULL, t = NULL;
    SYSTEMTIME st;
    FILE *f;
    if (!is_logowin(app, cmd))
        return real_CreateProcessA(app, cmd, pa, ta, inherit, flags, env, dir, si, pi);
    GetLocalTime(&st);
    f = fopen("logowin_messages.txt", "a");
    if (f) {
        fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d  started by pid %lu  %s  (not run: the kit's hook)\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                (unsigned long)GetCurrentProcessId(), cmd ? cmd : app);
        fclose(f);
    }
    logline("logowin: not started (%s)", cmd ? cmd : app);
    if (!pi || !DuplicateHandle(me, me, me, &h, PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, 0)
            || !DuplicateHandle(me, me, me, &t, PROCESS_QUERY_LIMITED_INFORMATION, FALSE, 0)) {
        if (h)
            CloseHandle(h);
        SetLastError(ERROR_FILE_NOT_FOUND);
        return FALSE;            /* the server's own "could not start it" path: nothing shows either way */
    }
    pi->hProcess = h;
    pi->hThread = t;             /* the server closes it at once */
    pi->dwProcessId = 0;
    pi->dwThreadId = 0;
    return TRUE;
}

/* ---- whole messages for the server (2026-10-11) -------------------------
 * control_Release only, the players' connections only (the ones it accepts on port 20002): recv gives the server
 * whole batches and nothing else - see wholemsg.h for why (a batch in pieces crashed the server, cutting every
 * player). A batch whose rest has not come yet: "nothing more right now" (WSAEWOULDBLOCK) - the server's own
 * FUN_004123e0 simply waits on that, and as the hook has read everything that was there, the socket's read event
 * comes again with the rest. Bytes that cannot be a batch are skipped; nobody is disconnected for them.
 * WCCF_WHOLEMSG=0 turns it off. */

#include "wholemsg.h"
#include "patience.h"   /* the link waits out an internet outage (2026-10-16) - "patience" below */
#pragma comment(lib, "ws2_32.lib")

#define WM_PORT  20002                  /* the players' port: CONTROL port in the kit's settings */
#define WM_SOCKS 64
#define WM_CAP   (WM_MAX_BATCH * 2)     /* never full: an unfinished batch is under WM_MAX_BATCH, and it is read
                                           only when no whole one is waiting */

typedef SOCKET (WINAPI *pfn_accept)(SOCKET, struct sockaddr *, int *);
typedef int    (WINAPI *pfn_recv)(SOCKET, char *, int, int);
typedef int    (WINAPI *pfn_closesocket)(SOCKET);
static pfn_accept      real_accept;
static pfn_recv        real_recv;
static pfn_closesocket real_closesocket;
static void            patience_tcp(SOCKET s);          /* below, with the rest of "patience" */

#define WM_IDS   24                     /* message names followed per connection (the witness's match flow) */

typedef struct {
    SOCKET         s;
    char           who[24];
    unsigned char *buf;                 /* read from the player, not given to the server yet; NULL = a free slot */
    unsigned       have;
    unsigned long  given, waits, skipped, largest;
    char           ids[WM_IDS][17];     /* each message name this player sent, and when it last came (witness_flow) */
    DWORD          id_seen[WM_IDS];
} wm_sock;

static wm_sock          g_wm[WM_SOCKS];
static CRITICAL_SECTION g_wm_lock;

/* ---- the witness (2026-10-14, kit 7 phase 3: a card per finished match) ---------------------------------------
 * With WCCF_WITNESS_DIR set (play.py, a server with a wccf.online secret), each club data a cabinet sends at a
 * session's start (ENTRY SVR), at each match's start (TEAM DATA - a match played on from the locker room sends only
 * this, seen 2026-10-14) and after a match (TEAM DATA RSLT: the locker room - a finished match) is kept there as a file
 * STAMP-N-KIND-ADDRESS_PORT.bin, KIND entry, team or rslt, written as .part and then renamed so it is only ever seen
 * whole. server\witness.py tells the website whose it was. Never a reason for the server to fail: an error is said. */
static char g_witness_dir[MAX_PATH];     /* "" = not kept */
static LONG g_witness_seq;

/* The match flow (2026-10-14: it showed that a match played on from the locker room sends NOTICE_CONTINUE, then TEAM
 * DATA, and no ENTRY SVR): each message name a player sends is said when it first comes, and again when it comes after
 * 10 s or more without it - so the flow of a match shows, and the 3-second chatter is said once. */
static void witness_flow(wm_sock *w, const unsigned char *id, unsigned len)
{
    char name[17];
    DWORD now = GetTickCount();
    int i, quiet;
    lstrcpynA(name, (const char *)id, sizeof(name));          /* at most 16 characters: the name's field */
    for (i = 0; i < WM_IDS && w->ids[i][0]; i++)
        if (!strcmp(w->ids[i], name))
            break;
    if (i == WM_IDS)
        return;                                                /* the table is full: nothing more is said */
    quiet = w->ids[i][0] && now - w->id_seen[i] < 10000;
    lstrcpyA(w->ids[i], name);
    w->id_seen[i] = now;
    if (!quiet)
        logline("match flow: %s, %u bytes from %s", name, len, w->who);
}

static void witness_batches(wm_sock *w, const unsigned char *p, unsigned n)
{
    wm_walk wk = {0, 0};
    const unsigned char *id, *body;
    unsigned len;
    while (g_witness_dir[0] && wm_next(p, n, &wk, &id, &body, &len)) {
        const char *kind = !strncmp((const char *)id, "TEAM DATA RSLT", 16) ? "rslt"
                         : !strncmp((const char *)id, "ENTRY SVR", 16) ? "entry"
                         : !strncmp((const char *)id, "TEAM DATA", 16) ? "team" : NULL;
        char path[MAX_PATH], part[MAX_PATH + 8], addr[24];
        SYSTEMTIME t;
        FILE *f;
        int i, ok = 0;
        if (!kind) {
            witness_flow(w, id, len);
            continue;
        }
        lstrcpynA(addr, w->who, sizeof(addr));
        for (i = 0; addr[i]; i++)
            if (addr[i] == ':')
                addr[i] = '_';
        GetLocalTime(&t);
        _snprintf(path, MAX_PATH - 1, "%s\\%04u%02u%02u-%02u%02u%02u-%ld-%s-%s.bin", g_witness_dir, t.wYear, t.wMonth,
                  t.wDay, t.wHour, t.wMinute, t.wSecond, InterlockedIncrement(&g_witness_seq), kind, addr);
        path[MAX_PATH - 1] = 0;
        _snprintf(part, sizeof(part) - 1, "%s.part", path);
        part[sizeof(part) - 1] = 0;
        if ((f = fopen(part, "wb")) != NULL) {
            ok = fwrite(body, 1, len, f) == len;
            ok = fclose(f) == 0 && ok;
            ok = ok && MoveFileExA(part, path, MOVEFILE_REPLACE_EXISTING);
            if (!ok)
                DeleteFileA(part);
        }
        logline("witness: %s, %u bytes from %s%s", kind, len, w->who, ok ? "" : " - NOT kept (the file could not be written)");
    }
}

static wm_sock *wm_find(SOCKET s)
{
    wm_sock *w = NULL;
    int i;
    EnterCriticalSection(&g_wm_lock);
    for (i = 0; i < WM_SOCKS && !w; i++)
        if (g_wm[i].buf && g_wm[i].s == s)
            w = &g_wm[i];
    LeaveCriticalSection(&g_wm_lock);
    return w;
}

static SOCKET WINAPI hook_accept(SOCKET ls, struct sockaddr *addr, int *alen)
{
    SOCKET s = real_accept(ls, addr, alen);
    struct sockaddr_in me;
    int n = sizeof(me), i;
    unsigned char *b;
    if (s == INVALID_SOCKET || getsockname(ls, (struct sockaddr *)&me, &n) != 0 || me.sin_family != AF_INET
            || ntohs(me.sin_port) != WM_PORT)
        return s;
    patience_tcp(s);
    b = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, WM_CAP);
    EnterCriticalSection(&g_wm_lock);
    for (i = 0; b && i < WM_SOCKS && g_wm[i].buf; i++)
        ;
    if (b && i < WM_SOCKS) {
        ZeroMemory(&g_wm[i], sizeof(g_wm[i]));
        g_wm[i].s = s;
        if (addr && alen && *alen >= (int)sizeof(struct sockaddr_in) && addr->sa_family == AF_INET)
            _snprintf(g_wm[i].who, sizeof(g_wm[i].who) - 1, "%s:%u", inet_ntoa(((struct sockaddr_in *)addr)->sin_addr),
                      ntohs(((struct sockaddr_in *)addr)->sin_port));
        else
            lstrcpyA(g_wm[i].who, "a player");
        g_wm[i].buf = b;
        b = NULL;
    }
    LeaveCriticalSection(&g_wm_lock);
    if (b) {
        HeapFree(GetProcessHeap(), 0, b);
        logline("whole messages: no room to follow one more connection - it is read as before");
    }
    return s;
}

static int WINAPI hook_recv(SOCKET s, char *buf, int len, int flags)
{
    wm_sock *w = (flags == 0 && len >= WM_MAX_BATCH) ? wm_find(s) : NULL;  /* the server's call: recv(s, b, 0x80000, 0) */
    unsigned n, skip;
    int r, err;
    if (!w)
        return real_recv(s, buf, len, flags);
    for (;;) {
        n = wm_whole(w->buf, w->have, (unsigned)len, &skip);
        if (skip) {
            w->skipped += skip;
            logline("whole messages: %s: %u byte(s) that cannot be a message skipped - the player stays connected",
                    w->who, skip);
            w->have -= skip;
            memmove(w->buf, w->buf + skip, w->have);
        }
        if (n) {
            witness_batches(w, w->buf, n);
            memcpy(buf, w->buf, n);
            w->have -= n;
            memmove(w->buf, w->buf + n, w->have);
            w->given++;
            if (n > w->largest)
                w->largest = n;
            return (int)n;
        }
        r = real_recv(s, (char *)w->buf + w->have, (int)(WM_CAP - w->have), 0);
        if (r > 0) {
            w->have += (unsigned)r;
            continue;
        }
        if (r == 0) {                   /* the player's side closed: an unfinished batch goes with it, as before */
            w->have = 0;
            return 0;
        }
        err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK && w->have)
            w->waits++;                 /* a batch in pieces: held until its rest comes */
        else if (err != WSAEWOULDBLOCK)
            w->have = 0;
        WSASetLastError(err);
        return SOCKET_ERROR;
    }
}

static int WINAPI hook_closesocket(SOCKET s)
{
    wm_sock *w = wm_find(s);
    if (w) {
        logline("whole messages: %s closed - %lu times given whole batches, %lu times a batch waited for its rest, "
                "%lu byte(s) skipped, largest %lu bytes", w->who, w->given, w->waits, w->skipped, w->largest);
        EnterCriticalSection(&g_wm_lock);
        HeapFree(GetProcessHeap(), 0, w->buf);
        w->buf = NULL;
        LeaveCriticalSection(&g_wm_lock);
    }
    return real_closesocket(s);
}

static void install_wholemsg(HMODULE exe)
{
    char v[8], me[MAX_PATH], *base;
    DWORD n = GetEnvironmentVariableA("WCCF_WHOLEMSG", v, sizeof(v));
    me[0] = 0;
    GetModuleFileNameA(NULL, me, MAX_PATH);
    base = strrchr(me, '\\');
    base = base ? base + 1 : me;
    if (lstrcmpiA(base, "control_Release.exe") != 0)
        return;
    if (n == 1 && v[0] == '0') {
        logline("whole messages: OFF (WCCF_WHOLEMSG=0) - the server reads the players' batches as Sega wrote it");
        return;
    }
    InitializeCriticalSection(&g_wm_lock);
    /* ws2_32 ordinals: 3 closesocket, 1 accept, 16 recv - in this order, so a recv is followed only once the other
     * two are in place (a hook that cannot follow a connection reads it as before) */
    real_closesocket = (pfn_closesocket)patch_iat_any(exe, "ws2_32.dll", NULL, 3, hook_closesocket);
    real_accept = real_closesocket ? (pfn_accept)patch_iat_any(exe, "ws2_32.dll", NULL, 1, hook_accept) : NULL;
    real_recv = real_accept ? (pfn_recv)patch_iat_any(exe, "ws2_32.dll", NULL, 16, hook_recv) : NULL;
    logline("whole messages: %s (closesocket=%d accept=%d recv=%d) - the server gets the players' batches on port %d "
            "only whole", real_recv ? "ON" : "NOT installed", real_closesocket != 0, real_accept != 0, real_recv != 0,
            WM_PORT);
    n = GetEnvironmentVariableA("WCCF_WITNESS_DIR", g_witness_dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH || !real_recv)
        g_witness_dir[0] = 0;
    else
        CreateDirectoryA(g_witness_dir, NULL);
    logline("witness: %s%s", g_witness_dir[0] ? "the club data before and after each match kept in " : "off",
            g_witness_dir);
}

/* ---- patience (2026-10-16, patience.h) -------------------------------------------------------------------------
 * The game's link to the server waits out an internet outage instead of ending in Error 3000: Windows keeps resending
 * for PATIENCE_TCP_S on both ends (the server's side in hook_accept, the game's as it connects), and Sega's two "quiet
 * for too long" limits are raised in memory - only on Sega's exact bytes, never the files on disk. */
typedef int (WINAPI *pfn_connect)(SOCKET, const struct sockaddr *, int);
static pfn_connect real_connect;

static void patience_tcp(SOCKET s)
{
    static LONG said;
    DWORD secs = PATIENCE_TCP_S;
    if (setsockopt(s, IPPROTO_TCP, TCP_MAXRT, (const char *)&secs, sizeof(secs)) != 0)
        logline("patience: Windows refused the link's waiting time (error %d) - its own (~24 s) stays", WSAGetLastError());
    else if (InterlockedExchange(&said, 1) == 0)
        logline("patience: the link to the server keeps resending for %d s (Windows' own: ~24 s)", PATIENCE_TCP_S);
}

static int WINAPI hook_connect(SOCKET s, const struct sockaddr *name, int len)
{
    u_short port = name && len >= (int)sizeof(struct sockaddr_in) && name->sa_family == AF_INET
                   ? ntohs(((const struct sockaddr_in *)name)->sin_port) : 0;
    if (port == WM_PORT || port == 20031)   /* 20031: the online projector's link, the server's projector relay */
        patience_tcp(s);
    return real_connect(s, name, len);
}

static void install_patience(HMODULE exe)
{
    char me[MAX_PATH], *base;
    unsigned char *a, *b;
    DWORD prot;
    int server, r;
    me[0] = 0;
    GetModuleFileNameA(NULL, me, MAX_PATH);
    base = strrchr(me, '\\');
    base = base ? base + 1 : me;
    server = lstrcmpiA(base, "control_Release.exe") == 0;
    if (!server && lstrcmpiA(base, "client_Release.exe") != 0)
        return;
    if (!server) {      /* ws2_32 ordinal 4: connect (the game imports it by ordinal) */
        real_connect = (pfn_connect)patch_iat_any(exe, "ws2_32.dll", NULL, 4, hook_connect);
        if (!real_connect)
            logline("patience: the game's connect NOT followed - Windows' own waiting time (~24 s) stays");
    }
    if (exe != (HMODULE)(UINT_PTR)0x00400000) {
        logline("patience: Sega's limits left as they are - the program is not at its usual address");
        return;
    }
    a = (unsigned char *)(UINT_PTR)(server ? PAT_SERVER_1 : PAT_GAME_AT);
    b = (unsigned char *)(UINT_PTR)(server ? PAT_SERVER_2 : PAT_GAME_AT);
    if (!VirtualProtect(a, (SIZE_T)(b - a) + 6, PAGE_EXECUTE_READWRITE, &prot)) {
        logline("patience: Sega's limits left as they are - their code could not be opened (error %lu)", GetLastError());
        return;
    }
    r = server ? patience_server(a, b) : patience_game(a);
    VirtualProtect(a, (SIZE_T)(b - a) + 6, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), a, (SIZE_T)(b - a) + 6);
    if (server)
        logline(r == 1 ? "patience: a quiet seat is kept %d ticks (~2 min; Sega's: 12, ~36 s), TRUNCATION one tick before"
                : r == 2 ? "patience: a quiet seat is already kept %d ticks"
                : "patience: the seat limit left as it is (not the bytes this kit knows - not Rev D?); wanted %d ticks",
                PATIENCE_SERVER_TICKS);
    else
        logline(r == 1 ? "patience: the game waits %d s for the server before Error 3000 (Sega's: 30 s)"
                : r == 2 ? "patience: the game already waits %d s for the server"
                : "patience: the game's limit left as it is (not the bytes this kit knows - not Rev D?); wanted %d s",
                PATIENCE_GAME_MS / 1000);
    if (server)
        return;
    a = (unsigned char *)(UINT_PTR)PAT_PROJECTOR_AT;     /* the projector's own timer (2026-10-17) */
    if (!VirtualProtect(a, 9, PAGE_EXECUTE_READWRITE, &prot)) {
        logline("patience: the projector's limit left as it is - its code could not be opened (error %lu)", GetLastError());
        return;
    }
    r = patience_projector(a);
    VirtualProtect(a, 9, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), a, 9);
    logline(r == 1 ? "patience: the projector waits %d s for the server before Error 3000 (the original: 30 s)"
            : r == 2 ? "patience: the projector already waits %d s for the server"
            : "patience: the projector's limit left as it is (not the bytes this kit knows - not Rev D?); wanted %d s",
            PATIENCE_GAME_MS / 1000);
}

/* The I/O board's error mark off in the game itself (jvs.h): only in client_Release.exe, at its usual base, and only on
 * Sega's exact bytes - in any other program the two places hold other code and nothing is touched. */
static int is_client(void)               /* this program is client_Release.exe (a seat or the projector) */
{
    char me[MAX_PATH], *base;
    me[0] = 0;
    GetModuleFileNameA(NULL, me, MAX_PATH);
    base = strrchr(me, '\\');
    base = base ? base + 1 : me;
    return lstrcmpiA(base, "client_Release.exe") == 0;
}

static void install_jvs_unlatch(HMODULE exe)
{
    DWORD prot;
    int r;
    if (!is_client())
        return;
    if (exe != (HMODULE)(UINT_PTR)0x00400000) {
        logline("JVS: the board's error mark left as it is - the game is not at its usual address");
        return;
    }
    if (!VirtualProtect((void *)(UINT_PTR)JVS_MARK_1, JVS_MARK_2 + 4 - JVS_MARK_1, PAGE_EXECUTE_READWRITE, &prot)) {
        logline("JVS: the board's error mark left as it is - its code could not be opened (error %lu)", GetLastError());
        return;
    }
    r = jvs_unlatch((unsigned char *)(UINT_PTR)JVS_MARK_1, (unsigned char *)(UINT_PTR)JVS_MARK_2);
    VirtualProtect((void *)(UINT_PTR)JVS_MARK_1, JVS_MARK_2 + 4 - JVS_MARK_1, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), (void *)(UINT_PTR)JVS_MARK_1, JVS_MARK_2 + 4 - JVS_MARK_1);
    logline("JVS: %s", r == 1 ? "failed polls can no longer switch the buttons off (Sega's error mark at 0x007A61DA and "
                                "0x007A61E6 off)" : r == 2 ? "the board's error mark was already off" :
                                "the board's error mark left as it is - not the bytes this kit knows (not Rev D?)");
}

/* The English pictures (pictures.h): D3DX's own call, 15 arguments, the picture file's bytes and size second and third */
typedef long (WINAPI *pfn_TexFromMem)(void *, const void *, UINT, UINT, UINT, UINT, DWORD, DWORD, DWORD, DWORD, DWORD,
                                      DWORD, void *, void *, void **);
static pfn_TexFromMem real_TexFromMem;
static pic_t g_pics[PIC_MAX];
static int   g_npics;
static LONG  g_pics_given;

static long WINAPI hook_TexFromMem(void *dev, const void *src, UINT size, UINT w, UINT h, UINT mips, DWORD usage,
                                   DWORD fmt, DWORD pool, DWORD filter, DWORD mipfilter, DWORD key, void *info,
                                   void *pal, void **tex)
{
    const pic_t *p = pic_find(g_pics, g_npics, src, size);
    long hr;
    if (p) {
        hr = real_TexFromMem(dev, p->eng, p->eng_size, w, h, mips, usage, fmt, pool, filter, mipfilter, key, info,
                             pal, tex);
        if (hr == 0) {
            if (InterlockedIncrement(&g_pics_given) <= 20)
                logline("pictures: %s given in place of Sega's", p->name);
            return hr;
        }
        logline("pictures: %s refused by D3DX (0x%08lX) - Sega's picture used", p->name, (unsigned long)hr);
    }
    return real_TexFromMem(dev, src, size, w, h, mips, usage, fmt, pool, filter, mipfilter, key, info, pal, tex);
}

static void install_pictures(HMODULE exe)
{
    char dir[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("WCCF_PICTURES_DIR", dir, sizeof(dir));
    if (n == 0 || n >= sizeof(dir))
        return;
    g_npics = pic_load(dir, g_pics, PIC_MAX);
    if (g_npics)
        real_TexFromMem = (pfn_TexFromMem)patch_iat(exe, "d3dx9_40.dll", "D3DXCreateTextureFromFileInMemoryEx",
                                                    hook_TexFromMem);
    logline("pictures: %d English picture(s) in %s - %s", g_npics, dir, !g_npics ? "the game's own pictures" :
            real_TexFromMem ? "given as the game loads Sega's" : "NOT used (this program loads no pictures that way)");
}

/* ---- graphics (2026-10-18) -----------------------------------------------
 * SETTINGS > GRAPHICS, NEXT START: play.py turns data\panel.txt's msaa= /
 * shadows= / motion_blur= into WCCF_MSAA / WCCF_SHADOWS / WCCF_MOTION_BLUR
 * (valid values only; unset = the game's own, nothing touched).  Only in
 * client_Release.exe at its usual base, and each patch only on the original
 * bytes of the instructions it changes, so a seat, the projector and any
 * other exe each take what fits them.  One log line per patch, done or refused.
 * Static reading of the 2010-11 client: research\graphics-1011-20261018\RE.md.
 *  - anti-alias: the default rendering pass (0x4BD650) asks 4x on a seat and 2x
 *    on the projector ("mov eax, 4" 0x4BD906, "mov eax, 2" 0x4BD913, chosen by
 *    SATELLITE_NO); 0 is the plain path every other pass runs.  0x7604A0 turns
 *    the ask into the D3D type ("mov eax, 4" 0x7604B3), used only by the main
 *    pass's MSAA target, colour and depth alike: 8 there = 8x.  The game never
 *    checks a D3D result, so 2x / 4x / 8x are asked of the card first
 *    (CheckDeviceMultiSampleType at the game's Direct3DCreate9, the formats it
 *    uses) and stepped down to what it can do.  off / 2 / 4 / 8 apply to the
 *    seat and the projector alike.
 *  - no resolution: a seat's 3D pass other than 960x600 (0x401742 /
 *    0x40177F) crops the 2D, laid out in the pass's pixels - a 720x450 pass
 *    showed its top-left only (live, 2026-10-18).
 *  - shadows=low: sub_87A4F0 clamps a shadow map to 2048 ("cmp [ebp+8], 800h;
 *    jbe; mov [ebp+8], 800h" 0x87A4F7); 512 caps them (the scene asks 1024).
 *    The scene's settings sync (sub_4C03F0) rebuilds the maps whenever its ask
 *    ([edi+0Ch]) is not the pass's size (+8Ch via 0x87A4D0 at 0x4C0404, then
 *    "cmp [edi+0Ch], eax" 0x4C0409): with the cap alone the two never agree
 *    and each sync re-ran 0x87A4F0 / 0x87A490 -> 0x87ED00 -> 0x87A520, the
 *    maps freed and made again.  That call comes to shadow_size_cmp, which caps
 *    the ask as the setter does before it compares (review, 2026-10-18).
 *  - motion_blur=off: the main pass sets its motion blur with "push 1" at
 *    0x4BD9E8 before sub_87D870 (the other branch already pushes 0). */

typedef IDirect3D9 *(WINAPI *pfn_Direct3DCreate9)(UINT);
static pfn_Direct3DCreate9 real_Direct3DCreate9;
static int g_msaa_want = 0;              /* WCCF_MSAA 2, 4 or 8 (off needs no card check) */

/* the len bytes at `at` read `want` (the original instructions): `put` goes in their place */
static int patch_code(DWORD at, const BYTE *want, const BYTE *put, int len)
{
    DWORD prot;
    if (IsBadReadPtr((void *)(UINT_PTR)at, len) || memcmp((void *)(UINT_PTR)at, want, len) != 0)
        return 0;
    if (!VirtualProtect((void *)(UINT_PTR)at, len, PAGE_EXECUTE_READWRITE, &prot))
        return 0;
    memcpy((void *)(UINT_PTR)at, put, len);
    VirtualProtect((void *)(UINT_PTR)at, len, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), (void *)(UINT_PTR)at, len);
    return 1;
}

#define SHADOW_LOW 0x200                 /* shadows=low: the cap, in the setter and in the sync's compare */

/* in place of "call 0x87A4D0; cmp [edi+0Ch], eax" at 0x4C0404 (ecx = the pass, edi = the scene's settings): the
 * same flags for the setnz after it, with the ask capped at SHADOW_LOW; eax = the pass's size as before, edx is
 * dead there (next written at 0x4C0447) */
static __declspec(naked) void shadow_size_cmp(void)
{
    __asm {
        mov eax, [ecx+8Ch]
        mov edx, [edi+0Ch]
        cmp edx, SHADOW_LOW
        jbe capped
        mov edx, SHADOW_LOW
    capped:
        cmp edx, eax
        ret
    }
}

/* the MSAA ask: n for both the seat and the projector (0 = none; 8 rides on 4 plus the type below) */
static const BYTE GFX_ASK[18] = { 0xB8, 0x04, 0x00, 0x00, 0x00, 0x39, 0x1D, 0xBC, 0xD4, 0xB0, 0x00, 0x75, 0x05,
                                  0xB8, 0x02, 0x00, 0x00, 0x00 };      /* 0x4BD906: mov eax,4; cmp; jnz; mov eax,2 */
static int msaa_ask(int n)
{
    BYTE put[sizeof GFX_ASK];
    memcpy(put, GFX_ASK, sizeof put);
    put[1] = put[14] = (BYTE)n;
    return patch_code(0x4BD906, GFX_ASK, put, sizeof put);
}

static int msaa_can(IDirect3D9 *d3d, int n)
{
    static const D3DFORMAT fmt[3] = { D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D24S8 };
    int i;
    for (i = 0; i < 3; i++)
        if (FAILED(IDirect3D9_CheckDeviceMultiSampleType(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, fmt[i], TRUE,
                                                         (D3DMULTISAMPLE_TYPE)n, NULL)))
            return 0;
    return 1;
}

static void msaa_apply(IDirect3D9 *d3d)
{
    static const BYTE type4[6] = { 0xB8, 0x04, 0x00, 0x00, 0x00, 0xC3 }, type8[6] = { 0xB8, 0x08, 0x00, 0x00, 0x00, 0xC3 };
    static LONG once = 0;
    int n = g_msaa_want;
    if (InterlockedExchange(&once, 1))
        return;
    while (n >= 2 && !msaa_can(d3d, n))
        n /= 2;
    if (n < 2)
        n = 0;
    if (!msaa_ask(n == 8 ? 4 : n)) {
        logline("graphics: anti-alias %dx refused - not the original code at 0x4BD906, the game's own", g_msaa_want);
        return;
    }
    if (n == 8 && !patch_code(0x7604B3, type4, type8, sizeof type4)) {      /* only once the ask is ours */
        logline("graphics: anti-alias 8x refused - not the original code at 0x7604B3, 4x instead");
        n = 4;
    }
    logline("graphics: anti-alias %s (asked %dx%s; the game's own: 4x on a seat, 2x on the projector)",
            n == 8 ? "8x" : n == 4 ? "4x" : n == 2 ? "2x" : "off", g_msaa_want,
            n == g_msaa_want ? "" : " - the graphics card cannot, the next level down");
}

/* Older Intel drivers for 12th-gen and later graphics have no Direct3D 9 driver of their own: Windows runs Direct3D 9
 * there through its D3D9-on-12 layer (d3d9on12.dll, loaded by d3d9.dll; #89, an N100 player's logs); 32.0.101.7088 has
 * one (igdumdim32.dll, no layer; a VM, 2026-11-29).  Intel drivers up to 31.0.101.5445 lose the game's device there
 * ("D3D12: Removing Device.") a few minutes in; 31.0.101.5590 and later do not (#89, a VM with an N100's graphics,
 * 2026-11-29).
 * So the game's IDirect3D9::CreateDevice (vtable slot 16) is wrapped to write one line per device (the adapter, the
 * driver and its version, the layer yes / no, the flags, CreateDevice's result) and, when the new device is on the
 * layer (it answers IDirect3DDevice9On12) with such an Intel driver, to tell the player to update it
 * (old_driver_warning). */
#define SLOT_CREATEDEVICE (offsetof(IDirect3D9Vtbl, CreateDevice) / sizeof(void *))
typedef char slot_createdevice_is_16[SLOT_CREATEDEVICE == 16 ? 1 : -1];      /* d3d9.h's IDirect3D9 */

typedef HRESULT (WINAPI *pfn_CreateDevice)(IDirect3D9 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *,
                                           IDirect3DDevice9 **);
static pfn_CreateDevice real_CreateDevice;

/* An Intel driver that loses the device on the layer (olddriver.h): the player is told while the picture still draws,
 * in a box of its own (the game goes on), once per run - seat 1 and the projector both make devices.  The first of the
 * game's programs to make the named event shows it; each keeps its handle, so the event lasts until the run ends.
 * The box is a PowerShell of its own (olddriver.h old_driver_cmd), never a window of the game's: debugger.py ends the
 * run when the game has no window left, keyboard.py presses the game's keys while a game window is in front (Enter on
 * the box would be START), the panel takes the game's biggest window.  Its words go in its environment. */
struct box_wait { HANDLE proc; const char *what; };
static DWORD WINAPI old_driver_answer(LPVOID arg)         /* the player's answer, in the log once the box ends */
{
    struct box_wait *w = (struct box_wait *)arg;
    DWORD code = 0;
    WaitForSingleObject(w->proc, INFINITE);
    GetExitCodeProcess(w->proc, &code);
    if (!strcmp(w->what, "the old Intel driver warning"))
        logline("graphics: %s: %s (exit code %lu)", w->what, old_driver_choice(code), code);
    else
        logline("graphics: %s: %s (exit code %lu)", w->what, code == 7 ? "closed with OK" : "ended unexpectedly", code);
    CloseHandle(w->proc);
    HeapFree(GetProcessHeap(), 0, w);
    return 0;
}

/* 0, or why the box could not start; what = the box, for the log line of its answer */
static DWORD old_driver_box(const wchar_t *const words[4], const wchar_t *text, const char *what)
{
    static const wchar_t ps[] = L"\\WindowsPowerShell\\v1.0\\powershell.exe";
    wchar_t exe[MAX_PATH], cmd[sizeof old_driver_cmd / sizeof old_driver_cmd[0]];     /* CreateProcessW writes in it */
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    UINT n = GetSystemDirectoryW(exe, MAX_PATH);       /* a full path: never a powershell.exe in the game's folder */
    HANDLE t;
    DWORD err = 0;
    if (!n || n + sizeof ps / sizeof ps[0] > MAX_PATH)
        return ERROR_PATH_NOT_FOUND;
    memcpy(exe + n, ps, sizeof ps);
    memcpy(cmd, old_driver_cmd, sizeof cmd);
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_TITLE", words[0]);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_TEXT", text);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_YES", words[2]);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_NO", words[3]);
    if (CreateProcessW(exe, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        struct box_wait *w = (struct box_wait *)HeapAlloc(GetProcessHeap(), 0, sizeof *w);
        CloseHandle(pi.hThread);
        if (w) {
            w->proc = pi.hProcess;
            w->what = what;
        }
        if (w && (t = CreateThread(NULL, 0, old_driver_answer, w, 0, NULL)) != NULL)
            CloseHandle(t);
        else {
            CloseHandle(pi.hProcess);                  /* the box still shows; only its answer goes unlogged */
            if (w)
                HeapFree(GetProcessHeap(), 0, w);
        }
    } else
        err = GetLastError() ? GetLastError() : ERROR_GEN_FAILURE;
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_TITLE", NULL);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_TEXT", NULL);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_YES", NULL);
    SetEnvironmentVariableW(L"WCCF_OLD_DRIVER_NO", NULL);
    return err;
}

static void old_driver_warning(const D3DADAPTER_IDENTIFIER9 *id)
{
    static LONG once = 0;
    unsigned a = HIWORD(id->DriverVersion.HighPart), b = LOWORD(id->DriverVersion.HighPart),
             c = HIWORD(id->DriverVersion.LowPart), d = LOWORD(id->DriverVersion.LowPart);
    int words = old_driver_words(GetUserDefaultUILanguage());
    wchar_t ver[48], msg[1024];
    HANDLE ev;
    DWORD err;
    if (InterlockedExchange(&once, 1))
        return;
    ev = CreateEventA(NULL, TRUE, FALSE, "Local\\wccfk_old_intel_driver");     /* never closed: see above */
    if (ev && GetLastError() == ERROR_ALREADY_EXISTS) {
        logline("graphics: Intel driver %u.%u.%u.%u is older than 31.0.101.5590 on the D3D9-on-12 layer - the "
                "warning was shown by another of the game's programs this run", a, b, c, d);
        return;
    }
    _snwprintf(ver, 47, L"%u.%u.%u.%u", a, b, c, d);
    ver[47] = 0;
    _snwprintf(msg, 1023, old_driver_text[words][1], ver);
    msg[1023] = 0;
    err = old_driver_box(old_driver_text[words], msg, "the old Intel driver warning");
    if (err)
        logline("graphics: Intel driver %u.%u.%u.%u is older than 31.0.101.5590 on the D3D9-on-12 layer - the picture "
                "goes black a few minutes in (#89); the warning could not start (powershell.exe, error %lu)",
                a, b, c, d, err);
    else
        logline("graphics: Intel driver %u.%u.%u.%u is older than 31.0.101.5590 on the D3D9-on-12 layer - the picture "
                "goes black a few minutes in (#89); the player is told to update it (a message box from "
                "powershell.exe)",
                a, b, c, d);
}

/* The game's picture lost (#96).  The game never checks what Present returns (FUN_007605c0, FUN_00760710) and never
 * makes its device again: once the driver loses it (an old Intel driver on the D3D9-on-12 layer, "D3D12: Removing
 * Device."; a driver reset) the window stays black while the sound, the buttons and the matches go on, and nothing
 * told the player.  The panel (wccfpanel.dll), whose Present hook sees each frame's result on the seat and on the
 * projector, calls this once Present has failed for a few seconds without a break.  It logs it, adds a line to the
 * kit's data\logs\picture_lost.txt (play.py went_wrong: the run went wrong, so its logs are saved), and tells the
 * player once per run in the same kind of box as the old driver's warning (picture_lost_text), with one button. */
static int is_projector(void);
#define PICTURE_LOST_FILE "picture_lost.txt"

__declspec(dllexport) void __cdecl wccfk_picture_lost(unsigned long hr, unsigned long ms)
{
    static LONG once = 0;
    int words = old_driver_words(GetUserDefaultUILanguage()), proj = is_projector();
    const char *who = proj ? "the projector" : "seat 1";
    const wchar_t *box[4];
    char path[MAX_PATH], line[200];
    wchar_t msg[1500];
    SYSTEMTIME st;
    HANDLE f, ev;
    DWORD n, put, err;
    int len;
    if (InterlockedExchange(&once, 1))
        return;
    logline("graphics: the game's picture is LOST on %s - Present failed for %lu ms without a break (0x%08lX); the game "
            "never makes its device again (#96)", who, ms, hr);
    n = GetEnvironmentVariableA("WCCF_LOGS", path, MAX_PATH - 24);
    if (n && n < MAX_PATH - 24) {
        lstrcatA(path, "\\" PICTURE_LOST_FILE);
        f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            GetLocalTime(&st);
            len = _snprintf(line, sizeof line, "%02u:%02u:%02u %s: the picture is LOST - Present failed for %lu ms "
                            "(0x%08lX)\r\n", st.wHour, st.wMinute, st.wSecond, who, ms, hr);
            if (len > 0 && len < (int)sizeof line)
                WriteFile(f, line, (DWORD)len, &put, NULL);
            CloseHandle(f);
        }
    }
    ev = CreateEventA(NULL, TRUE, FALSE, "Local\\wccfk_picture_lost");      /* never closed: one box per run */
    if (ev && GetLastError() == ERROR_ALREADY_EXISTS) {
        logline("graphics: the lost picture's message was shown by another of the game's programs this run");
        return;
    }
    _snwprintf(msg, 1499, picture_lost_text[words][1], picture_lost_text[words][proj ? 4 : 3], hr);
    msg[1499] = 0;
    box[0] = picture_lost_text[words][0];
    box[1] = NULL;
    box[2] = L"";                                     /* no Yes: its one button is the No, "OK" */
    box[3] = picture_lost_text[words][2];
    err = old_driver_box(box, msg, "the lost picture's message");
    if (err)
        logline("graphics: the lost picture's message could not start (powershell.exe, error %lu)", err);
    else
        logline("graphics: the player is told the picture is lost (a message box from powershell.exe)");
}

/* where a Direct3D function lives (#96: on the N100 PC Reset went through apphelp.dll, Windows' compatibility
 * shims): "module+offset", and where a jump at its start goes */
static void where_is(const void *p, char *out, int cap)
{
    HMODULE m = NULL;
    char path[MAX_PATH], to[MAX_PATH + 32];
    const char *nm = "(no module)";
    const BYTE *b = (const BYTE *)p;
    const void *j = NULL;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)p, &m) && GetModuleFileNameA(m, path, MAX_PATH))
        nm = strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path;
    to[0] = 0;
    if (!IsBadReadPtr(b, 6)) {
        if (b[0] == 0xE9)
            j = b + 5 + *(const LONG *)(b + 1);
        else if (b[0] == 0xFF && b[1] == 0x25 && !IsBadReadPtr(*(void *const *)(b + 2), 4))
            j = **(void *const *const *)(b + 2);
    }
    if (j) {
        HMODULE jm = NULL;
        char jp[MAX_PATH];
        const char *jn = "(no module)";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)j, &jm) && GetModuleFileNameA(jm, jp, MAX_PATH))
            jn = strrchr(jp, '\\') ? strrchr(jp, '\\') + 1 : jp;
        _snprintf(to, sizeof to - 1, ", its start jumps into %s", jn);
        to[sizeof to - 1] = 0;
    }
    _snprintf(out, cap - 1, "%s+0x%lX%s", nm, (unsigned long)(b - (const BYTE *)m), to);
    out[cap - 1] = 0;
}

/* Windows' compatibility layers on this program (#96): the ones it was started with (__COMPAT_LAYER: play.py gives
 * seat 1 HighDpiAware) and any the Properties tab or Windows' Program Compatibility Assistant set for its file */
static void log_compat_layers(void)
{
    static const char key[] = "Software\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Layers";
    char env[256], exe[MAX_PATH], v[512];
    DWORD n = GetEnvironmentVariableA("__COMPAT_LAYER", env, sizeof env), sz;
    int i;
    logline("graphics: compatibility layers this program was started with (__COMPAT_LAYER): %s",
            n && n < sizeof env ? env : "none");
    if (!GetModuleFileNameA(NULL, exe, MAX_PATH))
        return;
    for (i = 0; i < 2; i++) {
        sz = sizeof v;
        if (RegGetValueA(i ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, key, exe, RRF_RT_REG_SZ, NULL, v, &sz) ==
            ERROR_SUCCESS)
            logline("graphics: Windows' compatibility layers set for this file (%s): %s", i ? "all users" : "this user", v);
    }
}

#ifdef WCCF_GPU_TEST
/* TEST BUILDS ONLY (build with /DWCCF_GPU_TEST - never shipped; #96, #87): GPUTEST_D3D9ON12=1 sends the game's and the
 * panel's Direct3D 9 through Windows' D3D9-on-12 layer (Direct3DCreate9On12), as an Intel driver without a Direct3D 9
 * driver of its own does, on any graphics card; GPUTEST_REMOVE_DEVICE=N removes the game's Direct3D 12 device N
 * seconds after it is made (ID3D12Device5::RemoveDevice: "D3D12: Removing Device.", the N100's black picture). */
#include <initguid.h>
#include <d3d12.h>
#include <d3d9on12.h>
static DWORD WINAPI remove_device_later(LPVOID d12)
{
    char e[16];
    DWORD n = GetEnvironmentVariableA("GPUTEST_REMOVE_DEVICE", e, sizeof e);
    Sleep((n && n < sizeof e ? (DWORD)atoi(e) : 0) * 1000);
    logline("graphics: TEST - removing the game's Direct3D 12 device now (ID3D12Device5::RemoveDevice)");
    ID3D12Device5_RemoveDevice((ID3D12Device5 *)d12);
    return 0;
}

static void test_remove_later(IDirect3DDevice9 *dev)
{
    static LONG once = 0;
    IDirect3DDevice9On12 *on12 = NULL;
    ID3D12Device5 *d12 = NULL;
    HANDLE t;
    char e[16];
    if (!GetEnvironmentVariableA("GPUTEST_REMOVE_DEVICE", e, sizeof e) || InterlockedExchange(&once, 1))
        return;
    if (FAILED(IDirect3DDevice9_QueryInterface(dev, &IID_IDirect3DDevice9On12, (void **)&on12)) ||
        FAILED(IDirect3DDevice9On12_GetD3D12Device(on12, &IID_ID3D12Device5, (void **)&d12))) {
        logline("graphics: TEST - no Direct3D 12 device to remove (not on the layer, or no ID3D12Device5)");
        if (on12)
            IDirect3DDevice9On12_Release(on12);
        return;
    }
    IDirect3DDevice9On12_Release(on12);
    logline("graphics: TEST - the game's Direct3D 12 device is removed in %s s", e);
    if ((t = CreateThread(NULL, 0, remove_device_later, d12, 0, NULL)) != NULL)     /* d12's reference: kept */
        CloseHandle(t);
}
#endif

/* d3d9on12.h's IID_IDirect3DDevice9On12, here so the build needs neither d3d12.h nor dxguid.lib */
static const GUID iid_device9on12 = { 0xe7fda234, 0xb589, 0x4049, { 0x94, 0x0d, 0x88, 0x78, 0x97, 0x75, 0x31, 0xc8 } };

static HRESULT WINAPI hook_CreateDevice(IDirect3D9 *d3d, UINT adapter, D3DDEVTYPE type, HWND wnd, DWORD flags,
                                        D3DPRESENT_PARAMETERS *pp, IDirect3DDevice9 **dev)
{
    static LONG said = 0;
    D3DADAPTER_IDENTIFIER9 id;
    HRESULT hr;
    void *q = NULL;
    int id_ok, on12 = 0;
    ZeroMemory(&id, sizeof id);
    id_ok = SUCCEEDED(IDirect3D9_GetAdapterIdentifier(d3d, adapter, 0, &id));
    hr = real_CreateDevice(d3d, adapter, type, wnd, flags, pp, dev);
    /* this device, not the process: a hybrid PC's native device may share the process with the layer */
    if (SUCCEEDED(hr) && dev && *dev && SUCCEEDED(IDirect3DDevice9_QueryInterface(*dev, &iid_device9on12, &q))) {
        on12 = 1;
        ((IUnknown *)q)->lpVtbl->Release((IUnknown *)q);
    }
    if (SUCCEEDED(hr) && dev && *dev && said == 0) {           /* the game's device: who answers its Present / Reset */
        char pr[MAX_PATH + 64], rs[MAX_PATH + 64];
        void **vt = *(void ***)*dev;
        where_is(vt[17], pr, sizeof pr);
        where_is(vt[16], rs, sizeof rs);
        log_compat_layers();
        logline("graphics: the device's Present is %s; its Reset is %s", pr, rs);
    }
#ifdef WCCF_GPU_TEST
    if (on12 && said == 0)
        test_remove_later(*dev);
#endif
    if (InterlockedIncrement(&said) <= 4)                      /* the game's device, the panel's throwaway one */
        logline("graphics: device on \"%.120s\" vendor %04lX device %04lX driver %.60s %u.%u.%u.%u, d3d9on12.dll loaded: %s, "
                "on D3D9-on-12 (the device answers IDirect3DDevice9On12): %s, flags 0x%lX, CreateDevice hr=0x%08lX",
                id_ok ? id.Description : "(no adapter identifier)", (unsigned long)id.VendorId,
                (unsigned long)id.DeviceId, id.Driver, HIWORD(id.DriverVersion.HighPart),
                LOWORD(id.DriverVersion.HighPart), HIWORD(id.DriverVersion.LowPart), LOWORD(id.DriverVersion.LowPart),
                GetModuleHandleA("d3d9on12.dll") ? "yes" : "no", FAILED(hr) ? "-" : on12 ? "yes" : "no",
                (unsigned long)flags, (unsigned long)hr);
    if (on12 && id_ok &&
        old_intel_driver(id.VendorId, (unsigned long)id.DriverVersion.HighPart, id.DriverVersion.LowPart))
        old_driver_warning(&id);
    return hr;
}

/* slot 16 of the IDirect3D9 vtable (shared by every IDirect3D9 of that d3d9.dll), once; under the log's lock, so two
 * threads in Direct3DCreate9 patch it once, and real_CreateDevice is set before the slot points at the wrapper */
static void hook_create_device(IDirect3D9 *d3d)
{
    void **vt = *(void ***)d3d;
    DWORD prot;
    EnterCriticalSection(&g_lock);
    if (real_CreateDevice || vt[SLOT_CREATEDEVICE] == (void *)hook_CreateDevice)
        ;
    else if (!VirtualProtect(&vt[SLOT_CREATEDEVICE], sizeof(void *), PAGE_READWRITE, &prot))
        logline("graphics: CreateDevice not wrapped - its table is not writable");
    else {
        real_CreateDevice = (pfn_CreateDevice)vt[SLOT_CREATEDEVICE];
        InterlockedExchangePointer(&vt[SLOT_CREATEDEVICE], (void *)hook_CreateDevice);    /* a full barrier */
        VirtualProtect(&vt[SLOT_CREATEDEVICE], sizeof(void *), prot, &prot);
    }
    LeaveCriticalSection(&g_lock);
}

static int env_is(const char *name, const char *v);

static IDirect3D9 *WINAPI hook_Direct3DCreate9(UINT sdk)
{
    IDirect3D9 *d3d;
#ifdef WCCF_GPU_TEST
    if (env_is("GPUTEST_D3D9ON12", "1")) {
        typedef IDirect3D9 *(WINAPI *pfn_create9on12)(UINT, D3D9ON12_ARGS *, UINT);
        pfn_create9on12 c = (pfn_create9on12)GetProcAddress(GetModuleHandleA("d3d9.dll"), "Direct3DCreate9On12");
        D3D9ON12_ARGS a;
        ZeroMemory(&a, sizeof a);
        a.Enable9On12 = TRUE;
        d3d = c ? c(sdk, &a, 1) : NULL;
        logline("graphics: TEST - Direct3D 9 through the D3D9-on-12 layer (GPUTEST_D3D9ON12=1): %s",
                d3d ? "made" : "Direct3DCreate9On12 failed");
    } else
#endif
    d3d = real_Direct3DCreate9(sdk);
    if (d3d)
        hook_create_device(d3d);
    if (d3d && g_msaa_want)                                    /* msaa_apply with 0 would patch anti-alias off */
        msaa_apply(d3d);
    return d3d;
}

static int env_is(const char *name, const char *v)     /* the variable is set, and to v */
{
    char e[16];
    DWORD n = GetEnvironmentVariableA(name, e, sizeof(e));
    return n > 0 && n < sizeof(e) && lstrcmpiA(e, v) == 0;
}

static void install_graphics(HMODULE exe)
{
    static const BYTE shadow[16] = { 0x81, 0x7D, 0x08, 0x00, 0x08, 0x00, 0x00, 0x76, 0x07,
                                     0xC7, 0x45, 0x08, 0x00, 0x08, 0x00, 0x00 };   /* 0x87A4F7: cap 2048 */
    static const BYTE sync[8] = { 0xE8, 0xC7, 0xA0, 0x3B, 0x00, 0x39, 0x47, 0x0C };   /* 0x4C0404: call 0x87A4D0; cmp */
    static const BYTE blur[12] = { 0x38, 0x5C, 0x24, 0x54, 0x74, 0x03, 0x53, 0xEB, 0x02, 0x6A, 0x01, 0xE8 };  /* 0x4BD9DF */
    BYTE put[16];
    char v[8];
    DWORD n = GetEnvironmentVariableA("WCCF_MSAA", v, sizeof(v));
    if (!is_client())
        return;
    /* every start: the CreateDevice wrapper above (the adapter line, the old Intel driver warning) */
    if (!(real_Direct3DCreate9 = (pfn_Direct3DCreate9)patch_iat(exe, "d3d9.dll", "Direct3DCreate9", hook_Direct3DCreate9)))
        logline("graphics: this program does not import Direct3DCreate9 - no device line, no anti-alias check");
    if (exe != (HMODULE)(UINT_PTR)0x00400000) {
        logline("graphics: the game is not at its usual address - every GRAPHICS change left out");
        return;
    }
    if (n > 0 && n < sizeof(v)) {
        if (!lstrcmpiA(v, "off"))
            logline("graphics: anti-alias off %s", msaa_ask(0) ? "(the seat and the projector)"
                                                               : "refused - not the original code at 0x4BD906");
        else if ((g_msaa_want = atoi(v)) != 2 && g_msaa_want != 4 && g_msaa_want != 8) {
            g_msaa_want = 0;
            logline("graphics: WCCF_MSAA=%s is not off, 2, 4 or 8 - the game's own", v);
        } else if (!real_Direct3DCreate9)
            logline("graphics: anti-alias %dx refused - this program does not import Direct3DCreate9", g_msaa_want);
    }
    if (env_is("WCCF_SHADOWS", "low")) {
        BYTE call[8] = { 0xE8, 0, 0, 0, 0, 0x90, 0x90, 0x90 };          /* call shadow_size_cmp; nop x3 */
        DWORD rel = (DWORD)(UINT_PTR)shadow_size_cmp - (0x4C0404 + 5);
        memcpy(call + 1, &rel, 4);
        memcpy(put, shadow, sizeof shadow);
        put[4] = (BYTE)(SHADOW_LOW >> 8); put[13] = put[4];               /* 0x800 -> 0x200 */
        if (!patch_code(0x87A4F7, shadow, put, sizeof shadow))
            logline("graphics: shadows low refused - not the original code at 0x87A4F7");
        else if (!patch_code(0x4C0404, sync, call, sizeof sync)) {     /* a cap the sync never agrees with: none */
            patch_code(0x87A4F7, put, shadow, sizeof shadow);
            logline("graphics: shadows low refused - not the original code at 0x4C0404 (the cap taken back out)");
        } else
            logline("graphics: shadows low (shadow maps capped at %d, the scene's sync compares the capped size)", SHADOW_LOW);
    }
    if (env_is("WCCF_MOTION_BLUR", "off")) {
        memcpy(put, blur, sizeof blur);
        put[10] = 0x00;                                                   /* push 1 -> push 0 */
        logline("graphics: motion blur off %s", patch_code(0x4BD9DF, blur, put, sizeof blur)
                ? "(the match scene's main pass)" : "refused - not the original code at 0x4BD9DF");
    }
}

/* ---- window size (2026-11-23): the game's window at the size it asked for --------------------------------------
 * The game makes its window (0x91D430: CreateWindowExA, its client framed by AdjustWindowRect) and, windowed, lets
 * Direct3D take the back-buffer's size from that client (BackBufferWidth/Height 0, 0x760E89).  Windows makes a window
 * with a title bar no bigger than the screen.  The projector is not DPI aware (play.py), so on a 1920x1200 tablet at
 * 150 % its screen is 1280x800: the 1600x600 window came out ~1284x600, and the game, laying out its 1600-wide
 * picture, drew only its left part ("it seems half projector, I've tried to resize").  So the window is put back at
 * the size asked, past Windows' cut (SWP_NOSENDCHANGING), before the game makes its device; once the device exists
 * the panel fits the window to the screen (proj_frame) and letterboxes the whole frame in it.  The projector only: a
 * seat is DPI aware (play.py) and its F11 restore would come back wider than the screen.  A window Windows left
 * alone is not touched. */
static int is_projector(void)            /* wccfpanel.c's is_projector: WCCFPANEL_ROLE, else the game's folder */
{
    char e[16], exe[MAX_PATH], game[MAX_PATH], full[MAX_PATH], *sl, *dir;
    DWORD n;
    size_t k;
    if (GetEnvironmentVariableA("WCCFPANEL_ROLE", e, sizeof e) > 0) return !lstrcmpiA(e, "projector");
    if (!GetModuleFileNameA(NULL, exe, MAX_PATH) || !(sl = strrchr(exe, '\\'))) return 0;
    *sl = 0;
    dir = strrchr(exe, '\\');
    if (!lstrcmpiA(dir ? dir + 1 : exe, "extracted")) return 1;
    n = GetEnvironmentVariableA("WCCF_GAME", game, MAX_PATH);
    if (n == 0 || n >= MAX_PATH || !GetFullPathNameA(game, MAX_PATH, full, NULL)) return 0;
    k = strlen(full);
    while (k > 3 && full[k - 1] == '\\') full[--k] = 0;
    return !lstrcmpiA(full, exe);
}

typedef HWND (WINAPI *pfn_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static pfn_CreateWindowExA real_CreateWindowExA;

static HWND WINAPI hook_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD style, int x, int y, int w, int h,
                                        HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND wnd = real_CreateWindowExA(ex, cls, name, style, x, y, w, h, parent, menu, inst, param);
    RECT r;
    if (wnd && !parent && !(style & WS_CHILD) && w > 0 && h > 0 && GetWindowRect(wnd, &r) &&
        (r.right - r.left < w || r.bottom - r.top < h)) {
        RECT a;
        BOOL ok = SetWindowPos(wnd, NULL, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING) &&
                  GetWindowRect(wnd, &a) && a.right - a.left == w && a.bottom - a.top == h;
        logline("window size: Windows made the game's window %ldx%ld, smaller than the screen allows for its %dx%d - %s",
                r.right - r.left, r.bottom - r.top, w, h,
                ok ? "put back, so the game draws its whole picture" : "NOT put back (the game draws a cut picture)");
    }
    return wnd;
}

static void install_hooks(void)
{
    HMODULE exe = GetModuleHandleW(NULL);

    real_CreateFileW        = (pfn_CreateFileW)        patch_iat(exe, "kernel32.dll", "CreateFileW",        hook_CreateFileW);
    real_CreateFileA        = (pfn_CreateFileA)        patch_iat(exe, "kernel32.dll", "CreateFileA",        hook_CreateFileA);
    real_CreateFileMappingA = (pfn_CreateFileMappingA) patch_iat(exe, "kernel32.dll", "CreateFileMappingA", hook_CreateFileMappingA);
    real_OpenFileMappingA   = (pfn_OpenFileMappingA)   patch_iat(exe, "kernel32.dll", "OpenFileMappingA",   hook_OpenFileMappingA);
    real_DeviceIoControl    = (pfn_DeviceIoControl)    patch_iat(exe, "kernel32.dll", "DeviceIoControl",    hook_DeviceIoControl);
    real_IpReleaseAddress   = (pfn_IpAddr) patch_iat(exe, "iphlpapi.dll", "IpReleaseAddress", hook_IpReleaseAddress);
    real_IpRenewAddress     = (pfn_IpAddr) patch_iat(exe, "iphlpapi.dll", "IpRenewAddress",   hook_IpRenewAddress);
    real_CreateProcessA     = (pfn_CreateProcessA) patch_iat(exe, "kernel32.dll", "CreateProcessA", hook_CreateProcessA);

    logline("==== mxhook attached (pid %lu) ====", GetCurrentProcessId());
    {
        char v[8];
        DWORD n = GetEnvironmentVariableA("MXHOOK_RINGEDGE", v, sizeof(v));
        g_ringedge = (n == 1 && v[0] == '1');
    }
    install_vcom_hooks(exe);
    install_jvs_unlatch(exe);
    install_pictures(exe);
    install_graphics(exe);
    if (is_client() && is_projector()) {     /* the projector's window kept at its size (window size, above) */
        real_CreateWindowExA = (pfn_CreateWindowExA)patch_iat(exe, "user32.dll", "CreateWindowExA", hook_CreateWindowExA);
        logline("window size: CreateWindowExA hook %s", real_CreateWindowExA ? "installed (the projector)" : "NOT installed - import not found");
    }
    if (g_ringedge && !real_CloseHandle) {
        int n = 0;
        real_CloseHandle = (pfn_CloseHandle)hook_k32(exe, "CloseHandle", hook_CloseHandle, &n);
    }
    logline("RingEdge devices (MXHOOK_RINGEDGE): %s", g_ringedge ? "ON - mxsram" : "off");
    net_setup();
    if (g_net_on) {   /* ws2_32 ordinals: 52 gethostbyname, 11 inet_addr (both exes import them by ordinal) */
        real_gethostbyname = (pfn_gethostbyname) patch_iat_any(exe, "ws2_32.dll", NULL, 52, hook_gethostbyname);
        real_inet_addr     = (pfn_inet_addr)     patch_iat_any(exe, "ws2_32.dll", NULL, 11, hook_inet_addr);
        if (!real_gethostbyname || !real_inet_addr) {
            g_net_on = 0;   /* half a hook would be worse than none */
            logline("network address: hook NOT installed (gethostbyname=%d inet_addr=%d) - OFF",
                    real_gethostbyname != 0, real_inet_addr != 0);
        } else {
            logline("network address: this PC is presented to the game as %s (MXHOOK_NET_IP)", g_net_ip);
        }
    }
    install_wholemsg(exe);
    install_patience(exe);
    logline("hooks installed: CreateFileW=%d CreateFileA=%d CreateFileMappingA=%d OpenFileMappingA=%d DeviceIoControl=%d  IpRelease=%d IpRenew=%d  CreateProcessA=%d  gethostbyname=%d inet_addr=%d",
            real_CreateFileW != 0, real_CreateFileA != 0, real_CreateFileMappingA != 0,
            real_OpenFileMappingA != 0, real_DeviceIoControl != 0,
            real_IpReleaseAddress != 0, real_IpRenewAddress != 0, real_CreateProcessA != 0,
            g_net_on && real_gethostbyname != 0, g_net_on && real_inet_addr != 0);
}

/* ---- the kit's overlay (2026-10-09) -------------------------------------
 * WCCF_PANEL = the kit's programs\wccfpanel.dll. play.py names it only for
 * seat 1 and the projector (never the server). 3 s after this game shows a
 * window - when play.py used to inject it - this process loads it itself, a
 * plain LoadLibrary. Before, overlay\inject.exe wrote the path into the game
 * and started a thread there (VirtualAllocEx + CreateRemoteThread), which
 * antivirus programs flag. No window in 120 s: not loaded, the game runs on. */

static char g_panel[MAX_PATH];

static BOOL CALLBACK panel_window(HWND h, LPARAM found)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(h)) {
        *(int *)found = 1;
        return FALSE;
    }
    return TRUE;
}

static DWORD WINAPI panel_thread(LPVOID arg)
{
    int found = 0, tries;
    (void)arg;
    for (tries = 0; tries < 240 && !found; tries++) {
        Sleep(500);
        EnumWindows(panel_window, (LPARAM)&found);
    }
    if (!found) {
        logline("overlay: no window of this game in 120 s - %s not loaded", g_panel);
        return 0;
    }
    Sleep(3000);
    if (LoadLibraryA(g_panel)) {
        logline("overlay: %s loaded", g_panel);
#ifdef WCCF_GPU_TEST
        if (env_is("GPUTEST_D3D9ON12", "1") && real_Direct3DCreate9)     /* its throwaway device on the layer as well */
            patch_iat(GetModuleHandleA(g_panel), "d3d9.dll", "Direct3DCreate9", hook_Direct3DCreate9);
#endif
    } else
        logline("overlay: %s did NOT load (error %lu)", g_panel, GetLastError());
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    DWORD n;
    HANDLE t;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        InitializeCriticalSection(&g_lock);
        open_log();
        InterlockedExchange(&g_ready, 1);
        g_verbose = (GetEnvironmentVariableA("MXHOOK_VERBOSE", NULL, 0) > 0);
        install_hooks();
        /* the thread starts once the loader is done with every DLL: LoadLibrary is safe there, never here */
        n = GetEnvironmentVariableA("WCCF_PANEL", g_panel, MAX_PATH);
        if (n > 0 && n < MAX_PATH && (t = CreateThread(NULL, 0, panel_thread, NULL, 0, NULL)) != NULL)
            CloseHandle(t);
    }
    return TRUE;
}
