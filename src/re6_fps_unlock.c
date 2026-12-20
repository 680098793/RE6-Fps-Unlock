/*
 * RE6FpsUnlock v1.2 - configurable frame-rate cap for Resident Evil 6 (Steam, BH6.exe v1.1.0.0 / 32-bit).
 *
 * Shipped as a dinput8.dll proxy (BH6.exe statically imports DINPUT8.dll).
 * It forwards all six DINPUT8 exports to the system DLL and redirects the game's
 * "VARIABLE" frame-rate constant from the original 120 FPS to the limit read
 * from RE6FpsUnlock.ini beside this DLL (FPSLimit, integer 30..1000, or 0 for
 * the 1000 FPS unlimited sentinel; default 500). The game's 30 and 60 options
 * stay intact and the saved config still says FrameRate=VARIABLE.
 *
 * Core idea and patch sites: ThirteenAG/WidescreenFixesPack,
 * source/ResidentEvil6.FusionFix/FrameRate.ixx (GPL-3.0 upstream). This is an
 * independent minimal C implementation, not a build of Fusion Fix.
 *
 * Design note (v2): instead of hooking the Graphics-menu apply routine, the
 * getter and menu-init hook derive VARIABLE from the live cap (cap == g_fpsCap).
 * The menu apply routine is left completely original, which keeps switching to
 * 30/60 FPS stable.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Freestanding runtime helpers: linked with -nostdlib because the installed
   WinLibs gcc is x64-only apart from its -m32 code generator. */
void *memcpy(void *d, const void *s, size_t n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, size_t n) { unsigned char *a = d; while (n--) *a++ = (unsigned char)c; return d; }
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *x = a, *y = b; while (n--) { if (*x != *y) return *x - *y; ++x; ++y; } return 0; }
size_t strlen(const char *s) { const char *p = s; while (*p) ++p; return (size_t)(p - s); }
wchar_t *wcscpy(wchar_t *d, const wchar_t *s) { wchar_t *r = d; while ((*d++ = *s++) != 0) {} return r; }
wchar_t *wcscat(wchar_t *d, const wchar_t *s) { wchar_t *p = d; while (*p) ++p; wcscpy(p, s); return d; }
static LONG cas32(volatile LONG *p, LONG newv, LONG oldv) { return __sync_val_compare_and_swap(p, oldv, newv); }

/* ---- BH6.exe v1.1.0.0 RVAs (verified unique against SHA-256 B8BC...EB35) ---- */
#define RVA_GETTER          0x00134130u
#define RVA_SETTER          0x00134170u
#define RVA_MENU_INIT       0x005DB947u
#define RVA_MENU_APPLY      0x005DBE7Fu   /* preflight only: this routine stays original */
#define RVA_MAINPTR_GLOBAL  0x0146E1B4u
#define RVA_ORIGINAL_120    0x011146C4u

/* disp32 operands of the four references to the shared 120.0f constant */
static const uint32_t g_ref_disp_rvas[4] = { 0x0114CDFu, 0x009583AFu, 0x00AE17C7u, 0x005DBEA1u };
#define FPS_DEFAULT          500
#define FPS_MIN              30
#define FPS_MAX              1000
#define FPS_UNLIMITED        1000   /* engine "unlimited" sentinel used by Fusion Fix */
#define CONFIG_VARIABLE      120
#define CONFIG_BUFFER_SIZE   4096

/* g_fpsCap is read directly by the four redirected game instructions. */
volatile float g_fpsCap = (float)FPS_DEFAULT;
static char g_cfg_buffer[CONFIG_BUFFER_SIZE];
static uintptr_t g_base = 0;
static volatile LONG g_patched = 0;
static HINSTANCE g_self = NULL;
static HMODULE g_real_dinput8 = NULL;
static WCHAR g_logpath[MAX_PATH] = L"";
static WCHAR g_cfgpath[MAX_PATH] = L"";

static void log_str(const char *s)
{
    if (!g_logpath[0]) return;
    HANDLE h = CreateFileW(g_logpath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    SetFilePointer(h, 0, NULL, FILE_END);
    DWORD wrote;
    WriteFile(h, s, (DWORD)strlen(s), &wrote, NULL);
    CloseHandle(h);
}

static void log_kv_hex(const char *key, uintptr_t v)
{
    char buf[128]; static const char hex[] = "0123456789ABCDEF";
    size_t n = strlen(key); if (n > 80) n = 80;
    memcpy(buf, key, n); size_t p = n;
    buf[p++] = '0'; buf[p++] = 'x';
    int started = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        unsigned d = (unsigned)((v >> shift) & 0xF);
        if (d || started || shift == 0) { started = 1; buf[p++] = hex[d]; }
    }
    buf[p++] = '\n'; buf[p] = 0;
    log_str(buf);
}

static void log_cfg_value(const char *prefix, unsigned value, const char *suffix)
{
    char buf[192];
    size_t p = 0;
    while (*prefix && p < 100) buf[p++] = *prefix++;
    char digits[12];
    int n = 0;
    do { digits[n++] = (char)('0' + (value % 10u)); value /= 10u; } while (value && n < 10);
    while (n > 0 && p < sizeof(buf) - 2) buf[p++] = digits[--n];
    while (*suffix && p < sizeof(buf) - 2) buf[p++] = *suffix++;
    buf[p++] = '\n'; buf[p] = 0;
    log_str(buf);
}

static int ascii_ieq_n(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        unsigned char ca = (unsigned char)a[i], cb = (unsigned char)b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
    }
    return 1;
}

/* Parse an unsigned decimal between v and end. Trailing spaces/tabs and a
   trailing ; or # comment are allowed; signs and trailing letters are not. */
static int parse_uint_range(const char *v, const char *end, unsigned *out)
{
    while (v < end && (*v == ' ' || *v == '\t')) ++v;
    unsigned x = 0;
    int digits = 0;
    while (v < end && *v >= '0' && *v <= '9') {
        if (x <= 100000u) x = x * 10u + (unsigned)(*v - '0');
        if (x > 100000u) x = 100001u;     /* saturate: anything this large is out of range */
        ++digits; ++v;
    }
    if (!digits) return -1;
    while (v < end && (*v == ' ' || *v == '\t')) ++v;
    if (v < end && *v != ';' && *v != '#') return -1;
    *out = x;
    return 1;
}

/* Returns 1 = numeric limit, 2 = 0/unlimited sentinel, 0 = key missing,
   -1 = malformed value, -2 = out of range. Last FPSLimit assignment wins. */
static int parse_fps_limit(const char *data, int *effective, unsigned *requested)
{
    *effective = FPS_DEFAULT;
    *requested = FPS_DEFAULT;
    const unsigned char *u = (const unsigned char *)data;
    if (u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF) data += 3;

    int found = 0, invalid = 0;
    unsigned raw = 0;
    const char *p = data;
    while (*p) {
        const char *line = p;
        while (*p && *p != '\r' && *p != '\n') ++p;
        const char *end = p;
        while (*p == '\r' || *p == '\n') ++p;

        const char *s = line;
        while (s < end && (*s == ' ' || *s == '\t')) ++s;
        if (s >= end || *s == ';' || *s == '#' || *s == '[') continue;

        const char *eq = s;
        while (eq < end && *eq != '=') ++eq;
        if (eq >= end) continue;
        const char *ke = eq;
        while (ke > s && (ke[-1] == ' ' || ke[-1] == '\t')) --ke;
        if ((size_t)(ke - s) != 8 || !ascii_ieq_n(s, "FPSLimit", 8)) continue;

        found = 1;
        unsigned v = 0;
        if (parse_uint_range(eq + 1, end, &v) != 1) { invalid = 1; continue; }
        invalid = 0;
        raw = v;
    }

    if (!found) return 0;
    *requested = raw;
    if (invalid) return -1;
    if (raw == 0) { *effective = FPS_UNLIMITED; return 2; }
    if (raw < FPS_MIN || raw > FPS_MAX) return -2;
    *effective = (int)raw;
    return 1;
}

static void load_fps_limit(void)
{
    int effective = FPS_DEFAULT;
    unsigned requested = FPS_DEFAULT;
    g_fpsCap = (float)FPS_DEFAULT;
    if (!g_cfgpath[0]) {
        log_str("CONFIG: config path unavailable; using default 500 FPS\n");
        return;
    }
    HANDLE h = CreateFileW(g_cfgpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        log_str("CONFIG: RE6FpsUnlock.ini not found; using default 500 FPS\n");
        return;
    }
    DWORD got = 0;
    BOOL ok = ReadFile(h, g_cfg_buffer, CONFIG_BUFFER_SIZE - 1, &got, NULL);
    CloseHandle(h);
    if (!ok || got == 0) {
        log_str("CONFIG: RE6FpsUnlock.ini empty or unreadable; using default 500 FPS\n");
        return;
    }
    g_cfg_buffer[got] = 0;

    int status = parse_fps_limit(g_cfg_buffer, &effective, &requested);
    if (status == 1) {
        g_fpsCap = (float)effective;
        log_cfg_value("CONFIG: FPSLimit=", requested, " -> VARIABLE cap applied");
    } else if (status == 2) {
        g_fpsCap = (float)FPS_UNLIMITED;
        log_str("CONFIG: FPSLimit=0 -> unlimited sentinel 1000 FPS\n");
    } else if (status == -2) {
        log_cfg_value("CONFIG: FPSLimit out of range 30..1000: ", requested, " -> using default 500 FPS");
    } else if (status == -1) {
        log_str("CONFIG: FPSLimit malformed -> using default 500 FPS\n");
    } else {
        log_str("CONFIG: FPSLimit key not found -> using default 500 FPS\n");
    }
}

static int memcpy_safe(void *dst, const void *src, size_t n)
{
    SIZE_T got = 0, put = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), src, dst, n, &got) || got != n) return 0;
    if (!WriteProcessMemory(GetCurrentProcess(), dst, src, n, &put) || put != n) return 0;
    return 1;
}

static int make_writable(void *addr, size_t len, DWORD *old)
{
    return VirtualProtect(addr, len, PAGE_EXECUTE_READWRITE, old) != 0;
}

static int emit_rel(uint8_t opcode, uint8_t *at, uintptr_t next, uintptr_t target)
{
    int64_t rel = (int64_t)target - (int64_t)next;
    if (rel < -0x80000000LL || rel > 0x7FFFFFFFLL) return 0;
    at[0] = opcode;
    int32_t r32 = (int32_t)rel;
    memcpy(at + 1, &r32, 4);
    return 1;
}

/* Build the menu-init mid hook in a RWX cave. Purely integer inline code: it
   saves every register and flag, forces VARIABLE in the selector if the live
   cap equals g_fpsCap (bitwise compare), then runs the original first
   instruction and jumps back. No C call, no x87 state in the hot path. */
static uint8_t *build_menu_init_cave(uintptr_t base)
{
    uint8_t *cave = (uint8_t *)VirtualAlloc(NULL, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!cave) return NULL;
    uint8_t *c = cave;
    static const uint8_t head[] = {
        0x9C,                         /* 00 pushfd (0x9C; 0x9D is popfd!) */
        0x60,                         /* 01 pushad */
        0xA1                          /* 02 mov eax,[abs32 mainptr global] */
    };
    memcpy(c, head, sizeof(head)); c += sizeof(head);
    uint32_t addr = (uint32_t)(base + RVA_MAINPTR_GLOBAL);
    memcpy(c, &addr, 4); c += 4;      /* now offset 7 */
    static const uint8_t mid[] = {
        0x85,0xC0,                    /* 07 test eax,eax */
        0x74,0x18,                    /* 09 jz skip (next=11, skip=35) */
        0x8B,0x88,0x44,0x00,0x00,0x00,/* 11 mov ecx,[eax+0x44] */
        0x3B,0x0D                     /* 17 cmp ecx,[abs32 g_fpsCap] */
    };
    memcpy(c, mid, sizeof(mid)); c += sizeof(mid);
    addr = (uint32_t)(uintptr_t)&g_fpsCap;
    memcpy(c, &addr, 4); c += 4;      /* now offset 23 */
    static const uint8_t body[] = {
        0x75,0x0A,                    /* 23 jne skip (next=25, skip=35) */
        0xC7,0x86,0x70,0x01,0x00,0x00,0x02,0x00,0x00,0x00, /* 25 mov [esi+0x170],2 */
        0x61,                         /* 35 popad */
        0x9D                          /* 36 popfd */
    };
    memcpy(c, body, sizeof(body)); c += sizeof(body); /* now offset 37 */
    static const uint8_t mi_orig[] = { 0xC7,0x86,0xC4,0x01,0x00,0x00,0x04,0x00,0x00,0x00 };
    memcpy(c, mi_orig, sizeof(mi_orig)); c += sizeof(mi_orig); /* 37 mov dword [esi+0x1c4],4 */
    if (!emit_rel(0xE9, c, (uintptr_t)(c + 5), base + RVA_MENU_INIT + 10)) return NULL;
    c += 5;
    FlushInstructionCache(GetCurrentProcess(), cave, (SIZE_T)(c - cave));
    return cave;
}

/* ---- hooks replacing the getter/setter entries (5-byte relative jumps) ---- */
int __stdcall HookGetFrameRate(void)
{
    uintptr_t mainobj = g_base ? *(volatile uintptr_t *)(g_base + RVA_MAINPTR_GLOBAL) : 0;
    if (!mainobj) return CONFIG_VARIABLE;
    volatile float *cap = (volatile float *)(mainobj + 0x44);
    if (*cap == g_fpsCap) return CONFIG_VARIABLE;     /* keep config token as VARIABLE (120) */
    return (int)(*cap);                                /* original 30 / 60 value */
}

void __stdcall HookSetFrameRate(int value)
{
    uintptr_t mainobj = g_base ? *(volatile uintptr_t *)(g_base + RVA_MAINPTR_GLOBAL) : 0;
    if (!mainobj) return;
    *(volatile float *)(mainobj + 0x44) = (value == CONFIG_VARIABLE) ? g_fpsCap : (float)value;
}

static void patch_game(void)
{
    if (cas32(&g_patched, 1, 0) != 0) return;
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    log_kv_hex("RE6FpsUnlock loaded; exe base ", base);
    if (!base) { log_str("FAIL: no main module\n"); return; }
    g_base = base;
    load_fps_limit();

    /* ---- preflight: all sites must match the known version before touching anything ---- */
    static const uint8_t p_getter[] = { 0x83,0xEC,0x0C,0xA1 };
    static const uint8_t p_setter[] = { 0x8B,0x44,0x24,0x04,0xDB,0x44,0x24,0x04 };
    static const uint8_t p_minit[]  = { 0xC7,0x86,0xC4,0x01,0x00,0x00,0x04,0x00,0x00,0x00 };
    static const uint8_t p_mapply[] = { 0x8B,0x86,0x70,0x01,0x00,0x00 };
    if (memcmp((void *)(base + RVA_GETTER), p_getter, sizeof(p_getter)) ||
        memcmp((void *)(base + RVA_SETTER), p_setter, sizeof(p_setter)) ||
        memcmp((void *)(base + RVA_MENU_INIT), p_minit, sizeof(p_minit)) ||
        memcmp((void *)(base + RVA_MENU_APPLY), p_mapply, sizeof(p_mapply))) {
        log_str("FAIL: version signature mismatch; nothing patched\n");
        return;
    }
    for (int i = 0; i < 4; ++i) {
        uint32_t old = *(volatile uint32_t *)(base + g_ref_disp_rvas[i]);
        if (old != (uint32_t)(base + RVA_ORIGINAL_120)) {
            log_kv_hex("FAIL: unexpected 120-float reference at RVA ", g_ref_disp_rvas[i]);
            return;
        }
    }

    uint8_t *cave = build_menu_init_cave(base);
    if (!cave) { log_str("FAIL: could not allocate executable cave\n"); return; }

    /* ---- redirect all four reads of the shared 120.0f constant to our variable ---- */
    for (int i = 0; i < 4; ++i) {
        DWORD old;
        uint32_t addr = (uint32_t)(uintptr_t)&g_fpsCap;
        if (!make_writable((void *)(base + g_ref_disp_rvas[i]), 4, &old) ||
            !memcpy_safe((void *)(base + g_ref_disp_rvas[i]), &addr, 4)) {
            log_kv_hex("FAIL: writing float ref at RVA ", g_ref_disp_rvas[i]);
            return;
        }
        VirtualProtect((void *)(base + g_ref_disp_rvas[i]), 4, old, &old);
    }

    /* ---- patch getter and setter ---- */
    uint8_t *g = (uint8_t *)(base + RVA_GETTER);
    uint8_t *s = (uint8_t *)(base + RVA_SETTER);
    DWORD oldg, olds;
    if (!make_writable(g, 5, &oldg) || !make_writable(s, 5, &olds)) { log_str("FAIL: VirtualProtect(getter/setter)\n"); return; }
    if (!emit_rel(0xE9, g, (uintptr_t)(g + 5), (uintptr_t)&HookGetFrameRate) ||
        !emit_rel(0xE9, s, (uintptr_t)(s + 5), (uintptr_t)&HookSetFrameRate)) {
        memcpy(g, p_getter, sizeof(p_getter)); memcpy(s, p_setter, 8);
        log_str("FAIL: getter/setter hook out of rel32 range\n"); return;
    }
    FlushInstructionCache(GetCurrentProcess(), g, 5);
    FlushInstructionCache(GetCurrentProcess(), s, 5);

    /* ---- patch menu init only (10 bytes -> jmp + 5 nops); menu_apply stays original ---- */
    uint8_t *mi = (uint8_t *)(base + RVA_MENU_INIT);
    DWORD oldi;
    uint8_t patch_i[10]; memset(patch_i, 0x90, sizeof(patch_i));
    if (!emit_rel(0xE9, patch_i, (uintptr_t)(mi + 5), (uintptr_t)cave)) { log_str("FAIL: menu_init rel32\n"); return; }
    if (!make_writable(mi, 10, &oldi) || !memcpy_safe(mi, patch_i, 10)) { log_str("FAIL: writing menu_init\n"); return; }
    VirtualProtect(mi, 10, oldi, &oldi);
    FlushInstructionCache(GetCurrentProcess(), mi, 10);

    log_cfg_value("PATCH OK: VARIABLE cap = ", (unsigned)g_fpsCap,
                  " FPS; config token stays 120, 30/60 untouched");
}

/* ---- DINPUT8 proxy exports (forward to the real system DLL; its path is never shadowed) ---- */
static HMODULE real_dinput8(void)
{
    if (g_real_dinput8) return g_real_dinput8;
    WCHAR path[MAX_PATH];
    UINT n = GetSystemWow64DirectoryW(path, MAX_PATH);
    if (!n || n >= MAX_PATH - 16) n = GetSystemDirectoryW(path, MAX_PATH);
    if (!n || n >= MAX_PATH - 16) return NULL;
    wcscat(path, L"\\DINPUT8.dll");
    HMODULE m = LoadLibraryW(path);
    if (m) {
        HMODULE prev = (HMODULE)cas32((volatile LONG *)&g_real_dinput8, (LONG)m, 0);
        if (prev) { FreeLibrary(m); m = prev; }
    }
    return m;
}

static FARPROC real_proc(const char *name)
{
    HMODULE m = real_dinput8();
    return m ? GetProcAddress(m, name) : NULL;
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD ver, const void *riid, void **out, void *outer)
{
    typedef HRESULT (WINAPI *Fn)(HINSTANCE, DWORD, const void *, void **, void *);
    Fn fn = (Fn)real_proc("DirectInput8Create");
    return fn ? fn(hinst, ver, riid, out, outer) : (HRESULT)0x80004005L;
}

__declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(void)
{
    typedef HRESULT (WINAPI *Fn)(void);
    Fn fn = (Fn)real_proc("DllCanUnloadNow");
    return fn ? fn() : (HRESULT)0x80004005L;
}

__declspec(dllexport) HRESULT WINAPI DllGetClassObject(const void *clsid, const void *riid, void **out)
{
    typedef HRESULT (WINAPI *Fn)(const void *, const void *, void **);
    Fn fn = (Fn)real_proc("DllGetClassObject");
    return fn ? fn(clsid, riid, out) : (HRESULT)0x80004005L;
}

__declspec(dllexport) HRESULT WINAPI DllRegisterServer(void)
{
    typedef HRESULT (WINAPI *Fn)(void);
    Fn fn = (Fn)real_proc("DllRegisterServer");
    return fn ? fn() : (HRESULT)0x80004005L;
}

__declspec(dllexport) HRESULT WINAPI DllUnregisterServer(void)
{
    typedef HRESULT (WINAPI *Fn)(void);
    Fn fn = (Fn)real_proc("DllUnregisterServer");
    return fn ? fn() : (HRESULT)0x80004005L;
}

__declspec(dllexport) void * WINAPI GetdfDIJoystick(void)
{
    typedef void * (WINAPI *Fn)(void);
    Fn fn = (Fn)real_proc("GetdfDIJoystick");
    return fn ? fn() : NULL;
}

BOOL WINAPI DllMain(HINSTANCE hm, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hm;
        DisableThreadLibraryCalls(hm);
        DWORD n = GetModuleFileNameW(hm, g_cfgpath, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            WCHAR *slash = g_cfgpath + n;
            while (slash > g_cfgpath && *slash != L'\\' && *slash != L'/') --slash;
            if (*slash == L'\\' || *slash == L'/') {
                const WCHAR log_leaf[] = L"RE6FpsUnlock.log";
                const WCHAR cfg_leaf[] = L"RE6FpsUnlock.ini";
                size_t dir_len = (size_t)(slash - g_cfgpath) + 1; /* includes trailing backslash */
                if (dir_len + sizeof(log_leaf) / sizeof(WCHAR) <= MAX_PATH &&
                    dir_len + sizeof(cfg_leaf) / sizeof(WCHAR) <= MAX_PATH) {
                    wcscpy(g_logpath, g_cfgpath);
                    WCHAR *lslash = g_logpath + (slash - g_cfgpath);
                    wcscpy(lslash + 1, log_leaf);
                    wcscpy(slash + 1, cfg_leaf);
                } else {
                    g_logpath[0] = 0;
                    g_cfgpath[0] = 0;
                }
            }
        }
        patch_game();
    }
    return TRUE;
}
