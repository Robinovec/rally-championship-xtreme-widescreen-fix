/*
 * RallyXtremeWidescreenFix.asi - aspect ratio / FOV fix for Rally Championship
 * Xtreme (Czech, English and Polish Rally.exe; should also work on other builds).
 * Called RallyXtremeFixCZ.asi up to version 1.2.
 *
 * Rewrite of AlphaYellow's RallyChampionshipXtremeFOVFix (MIT,
 * github.com/alphayellow1/AlphaYellowWidescreenFixes,
 * source/fixes/RallyChampionshipXtremeFOVFix/dllmain.cpp) without hardcoded
 * offsets: every address and struct displacement is taken from the game code
 * found by byte patterns. The original fix read the camera FOV from
 * edi+0x4B7FAC, but the Czech exe uses edi+0x4B804C, so the race camera got
 * garbage and driving did not start.
 *
 * What it does (1 and 2 same as the original):
 *  1. Aspect ratio: "fmul dword [4/3 constant]" in the projection setup
 *     (pattern D8 0D ?? ?? ?? ?? 53 8B 5C 24) is redirected to our own float
 *     = width / height (from Data/xtreme.cfg, then live from the game's
 *     back buffer size globals).
 *  2. FOVFactor (ini): only when != 1.0, the two camera FOV loads are routed
 *     through small code caves that multiply the game's own value.
 *  3. MenuPillarbox (v1.2): on screens wider than 4:3 the front-end is drawn
 *     into a centred 4:3 area with black bars. The game's original .fed menu
 *     files stay untouched: the BeginScene / SetViewport / EndScene calls are
 *     hooked and, only during front-end frames (recognised by the code that
 *     follows the BeginScene call), every viewport is squeezed to the centre.
 *     Race frames are not touched. The menu car viewer gets a 4:3 projection
 *     and a 1 px white gap beside single-colour panels is closed.
 *  4. Bank box text (v1.2): the career car purchase screen offsets its labels
 *     in raw pixels, so above 800x600 they slide over the amounts. Scaled now.
 *  5. Race pause boxes (v1.2) are centred; they used fixed 800x600 pixels.
 *  6. Unsupported builds (v1.3): if the code for the picture or, with
 *     FOVFactor != 1.0, for a camera is not found, a message is shown once
 *     before the game window opens. Without the aspect ratio code nothing is
 *     patched at all.
 *  7. SkipIntro (v1.4): the intro video switches DirectDraw to exclusive
 *     640x480 full screen, which can minimise the game window. The jump that
 *     the game itself uses to pass the video is made unconditional.
 * No other changes. Imports kernel32 only, no CRT.
 *
 * Build: i686-w64-mingw32-clang -O2 -shared -nostdlib -o RallyXtremeWidescreenFix.asi
 *        RallyXtremeWidescreenFix.c -lkernel32 -Wl,--entry,_DllMain@12
 */
#include <windows.h>

static HMODULE g_self;
static HANDLE g_log = INVALID_HANDLE_VALUE;
static volatile float g_aspect = 4.0f / 3.0f;
static volatile float g_fullAspect = 4.0f / 3.0f;
static int g_fe; /* 1 = inside a pillarboxed front-end frame */
static float g_fovFactor = 1.0f;
static float g_tmp;
static int *g_pWidth, *g_pHeight;
static LONG g_started;
static int g_missing; /* 1 = part of the fix has no matching code, 2 = fix is off */
static char g_ini[MAX_PATH];

/* ---------- tiny helpers (no CRT) ---------- */
static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void scat(char *d, const char *s) { d += slen(d); while ((*d++ = *s++)); }
static void hex32(char *d, DWORD v) {
    static const char h[] = "0123456789ABCDEF"; int i;
    d[0] = '0'; d[1] = 'x';
    for (i = 0; i < 8; i++) d[2 + i] = h[(v >> (28 - 4 * i)) & 15];
    d[10] = 0;
}
static void udec(char *d, DWORD v) {
    char t[12]; int n = 0, i;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    for (i = 0; i < n; i++) d[i] = t[n - 1 - i];
    d[n] = 0;
}
static void fstr(char *d, float f) { /* 4 decimals */
    DWORD ip = (DWORD)f, fp = (DWORD)((f - (float)ip) * 10000.0f + 0.5f);
    char t[12]; udec(d, ip); scat(d, ".");
    udec(t, fp + 10000); scat(d, t + 1);
}
static float parsef(const char *s) {
    float v = 0, sc = 1; int frac = 0;
    while (*s == ' ') s++;
    for (; *s; s++) {
        if (*s == '.' || *s == ',') { frac = 1; continue; }
        if (*s < '0' || *s > '9') break;
        if (frac) { sc /= 10; v += (*s - '0') * sc; } else v = v * 10 + (*s - '0');
    }
    return v;
}
static void logs(const char *a, const char *b) {
    char line[512]; DWORD w; line[0] = 0;
    scat(line, a); if (b) scat(line, b); scat(line, "\r\n");
    if (g_log != INVALID_HANDLE_VALUE) WriteFile(g_log, line, slen(line), &w, 0);
}
static void logx(const char *a, DWORD v) { char t[16]; hex32(t, v); logs(a, t); }

/* ---------- pattern scan in Rally.exe .text ---------- */
static BYTE *g_base; static DWORD g_size;
/* pattern as bytes with mask: -1 = wildcard */
static BYTE *scan(const short *pat, int n) {
    DWORD i; int j;
    for (i = 0; i + n <= g_size; i++) {
        for (j = 0; j < n; j++)
            if (pat[j] >= 0 && g_base[i + j] != (BYTE)pat[j]) break;
        if (j == n) {
            /* require uniqueness */
            DWORD k;
            for (k = i + 1; k + n <= g_size; k++) {
                for (j = 0; j < n; j++)
                    if (pat[j] >= 0 && g_base[k + j] != (BYTE)pat[j]) break;
                if (j == n) return (BYTE *)1; /* ambiguous */
            }
            return g_base + i;
        }
    }
    return 0;
}
static int writemem(BYTE *dst, const void *src, int n) {
    DWORD old; int i;
    if (!VirtualProtect(dst, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    for (i = 0; i < n; i++) dst[i] = ((const BYTE *)src)[i];
    VirtualProtect(dst, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), dst, n);
    return 1;
}
static void put32(BYTE *p, DWORD v) { p[0] = (BYTE)v; p[1] = (BYTE)(v >> 8); p[2] = (BYTE)(v >> 16); p[3] = (BYTE)(v >> 24); }
static DWORD get32(const BYTE *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((DWORD)p[3] << 24); }

/* ---------- patches ---------- */
static void readcfg(void) {
    /* Data/xtreme.cfg: int width at offset 8, int height at offset 12 */
    HANDLE f = CreateFileA("Data\\xtreme.cfg", GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    BYTE b[16]; DWORD r = 0; char t[64];
    if (f == INVALID_HANDLE_VALUE) { logs("xtreme.cfg not found, aspect stays 4:3", 0); return; }
    ReadFile(f, b, 16, &r, 0); CloseHandle(f);
    if (r == 16) {
        int w = (int)get32(b + 8), h = (int)get32(b + 12);
        if (w > 0 && h > 0) {
            g_aspect = g_fullAspect = (float)w / (float)h;
            t[0] = 0; udec(t, w); scat(t, "x"); udec(t + slen(t), h); scat(t, " -> aspect ");
            fstr(t + slen(t), g_aspect); logs("xtreme.cfg resolution ", t);
        }
    }
}

static int patch_aspect(void) {
    static const short p[] = {0xD8, 0x0D, -1, -1, -1, -1, 0x53, 0x8B, 0x5C, 0x24};
    BYTE *a = scan(p, 10); BYTE nb[4];
    if ((DWORD)a <= 1) { logs(a ? "Aspect: pattern ambiguous, skipped" : "Aspect: pattern not found, skipped", 0); return 0; }
    logx("Aspect: fmul [const] at ", (DWORD)a);
    logx("Aspect: original constant address ", get32(a + 2));
    put32(nb, (DWORD)&g_aspect);
    if (writemem(a + 2, nb, 4)) logx("Aspect: now reads our float at ", (DWORD)&g_aspect);
    return 1;
}

static void patch_livesize(void) {
    /* mov ecx,[W]; mov edx,[H]; mov [..],ecx  (device reset params) */
    static const short p[] = {0x8B, 0x0D, -1, -1, -1, -1, 0x8B, 0x15, -1, -1, -1, -1, 0x89, 0x0D};
    BYTE *a = scan(p, 14);
    if ((DWORD)a <= 1) { logs("Live size: pattern not found, using xtreme.cfg only", 0); return; }
    g_pWidth = (int *)get32(a + 2); g_pHeight = (int *)get32(a + 8);
    logx("Live size: width global ", (DWORD)g_pWidth);
    logx("Live size: height global ", (DWORD)g_pHeight);
}

static BYTE *cave_alloc(void) { return (BYTE *)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); }
/* Write "jmp to" into buf; the instruction will run at address at. */
static void jmp_rel(BYTE *buf, const BYTE *at, const BYTE *to) { buf[0] = 0xE9; put32(buf + 1, (DWORD)(to - (at + 5))); }

static void patch_fov(void) {
    static const short p1[] = {0x8B, 0x8F, -1, -1, -1, -1, 0xD9, 0x1C, 0x24}; /* mov ecx,[edi+disp32]; fstp [esp] */
    static const short p2[] = {0x8B, 0x46, -1, 0x8B, 0x0E, 0x8D, 0x56};       /* mov eax,[esi+disp8]; mov ecx,[esi]; lea edx,[esi+..] */
    BYTE *a1 = scan(p1, 9), *a2 = scan(p2, 7), *c; int n; BYTE j[6];
    if ((DWORD)a1 > 1) { logx("Camera FOV 1 at ", (DWORD)a1); logx("Camera FOV 1 reads edi+", get32(a1 + 2)); }
    else logs("Camera FOV 1: pattern not found", 0);
    if ((DWORD)a2 > 1) { logx("Camera FOV 2 at ", (DWORD)a2); logx("Camera FOV 2 reads esi+", a2[2]); }
    else logs("Camera FOV 2: pattern not found", 0);
    if (g_fovFactor > 0.999f && g_fovFactor < 1.001f) { logs("FOVFactor = 1.0: camera FOV left untouched", 0); return; }
    if ((DWORD)a1 <= 1 || (DWORD)a2 <= 1) g_missing |= 1;
    if (!(c = cave_alloc())) return;
    if ((DWORD)a1 > 1) { /* fld [edi+d32]; fmul [f]; fstp [tmp]; mov ecx,[tmp]; jmp a1+6 */
        n = 0;
        c[n++] = 0xD9; c[n++] = 0x87; put32(c + n, get32(a1 + 2)); n += 4;
        c[n++] = 0xD8; c[n++] = 0x0D; put32(c + n, (DWORD)&g_fovFactor); n += 4;
        c[n++] = 0xD9; c[n++] = 0x1D; put32(c + n, (DWORD)&g_tmp); n += 4;
        c[n++] = 0x8B; c[n++] = 0x0D; put32(c + n, (DWORD)&g_tmp); n += 4;
        jmp_rel(c + n, c + n, a1 + 6);
        jmp_rel(j, a1, c); j[5] = 0x90;
        if (writemem(a1, j, 6)) logs("Camera FOV 1 hooked", 0);
        c += 64;
    }
    if ((DWORD)a2 > 1) { /* fld [esi+d8]; fmul [f]; fstp [tmp]; mov eax,[tmp]; mov ecx,[esi]; jmp a2+5 */
        n = 0;
        c[n++] = 0xD9; c[n++] = 0x46; c[n++] = a2[2];
        c[n++] = 0xD8; c[n++] = 0x0D; put32(c + n, (DWORD)&g_fovFactor); n += 4;
        c[n++] = 0xD9; c[n++] = 0x1D; put32(c + n, (DWORD)&g_tmp); n += 4;
        c[n++] = 0xA1; put32(c + n, (DWORD)&g_tmp); n += 4;
        c[n++] = 0x8B; c[n++] = 0x0E;
        jmp_rel(c + n, c + n, a2 + 5);
        jmp_rel(j, a2, c);
        if (writemem(a2, j, 5)) logs("Camera FOV 2 hooked", 0);
    }
}

/* ---------- intro video ---------- */
static void patch_intro(void) {
    /* cmp [flag],ebx; jne +1E; mov eax,[..]; mov edx,640; mov ecx,[eax+10h]; push ecx;
     * mov ecx,[hwnd]; push 480; call PlayIntro. The jne is a wildcard, so that an
     * exe already edited to jmp (75 -> EB) is recognised too. */
    static const short p[] = {0x39, 0x1D, -1, -1, -1, -1, -1, 0x1E, 0xA1, -1, -1, -1, -1,
                              0xBA, 0x80, 0x02, 0, 0, 0x8B, 0x48, 0x10, 0x51, 0x8B, 0x0D, -1, -1, -1, -1,
                              0x68, 0xE0, 0x01, 0, 0, 0xE8};
    BYTE *a = scan(p, 34); BYTE jmp = 0xEB;
    if ((DWORD)a <= 1) { logs(a ? "Intro: pattern ambiguous, skipped" : "Intro: pattern not found, video stays on", 0); return; }
    if (a[6] == 0xEB) { logx("Intro: already off in Rally.exe at ", (DWORD)(a + 6)); return; }
    if (a[6] != 0x75) { logx("Intro: unexpected code, video stays on, at ", (DWORD)(a + 6)); return; }
    if (writemem(a + 6, &jmp, 1)) logx("Intro: video skipped, jump at ", (DWORD)(a + 6));
}

/* ---------- 4:3 menu with black bars ---------- */
typedef struct { DWORD x, y, w, h; float zn, zf; } VP;
typedef HRESULT (WINAPI *DevFn)(void *);
typedef HRESULT (WINAPI *VpFn)(void *, const VP *);
typedef HRESULT (WINAPI *ClearFn)(void *, DWORD, const void *, DWORD, DWORD, float, DWORD);
#define VT(dev, off) (*(void ***)(dev))[(off) / 4]
static int g_pillar = 1;

static DWORD squeeze(DWORD x, int W, int H) { /* 0..W -> centred 4:3 area */
    int n = H * 4 / 3, v = (W - n) / 2 + (int)(((long)x * n + W / 2) / W);
    return (DWORD)v;
}
static HRESULT WINAPI my_setviewport(void *dev, const VP *in) {
    VP v = *in; int W, H;
    if (g_fe) {
        W = *g_pWidth; H = *g_pHeight;
        v.x = squeeze(in->x, W, H);
        v.w = squeeze(in->x + in->w, W, H) - v.x;
        if (!v.w) v.w = 1;
    }
    return ((VpFn)VT(dev, 0xA0))(dev, &v);
}
/* ret = return address of the game's BeginScene wrapper. Front-end frames go
 * straight on with Clear: "mov ecx,5 / call" or "mov edi,1 / mov ecx,edi / call". */
static HRESULT WINAPI my_begin(void *dev, const BYTE *ret) {
    HRESULT hr = ((DevFn)VT(dev, 0x88))(dev);
    int W = *g_pWidth, H = *g_pHeight, fe; VP v;
    fe = (ret[0] == 0xB9 && get32(ret + 1) == 5 && ret[5] == 0xE8) ||
         (ret[0] == 0xBF && get32(ret + 1) == 1 && ret[5] == 0x8B && ret[6] == 0xCF && ret[7] == 0xE8);
    if (hr < 0 || !fe || H <= 0 || W * 3 <= H * 4) return hr;
    v.x = 0; v.y = 0; v.w = W; v.h = H; v.zn = 0.0f; v.zf = 1.0f;
    ((VpFn)VT(dev, 0xA0))(dev, &v);
    ((ClearFn)VT(dev, 0x90))(dev, 0, 0, 1, 0xFF000000, 1.0f, 0);
    g_fe = 1; g_aspect = 4.0f / 3.0f;
    my_setviewport(dev, &v);
    return hr;
}
/* Menu frames are cleared to black, not to the game's white (or the last race's
 * sky colour): the half-pixel tile shift leaves the last column uncovered. */
static HRESULT WINAPI my_clear(void *dev, DWORD n, const void *rc, DWORD fl, DWORD col, float z, DWORD st) {
    return ((ClearFn)VT(dev, 0x90))(dev, n, rc, fl, g_fe ? 0xFF000000 : col, z, st);
}
static HRESULT WINAPI my_end(void *dev) {
    HRESULT hr = ((DevFn)VT(dev, 0x8C))(dev); VP v;
    if (g_fe) {
        g_fe = 0; g_aspect = g_fullAspect;
        v.x = 0; v.y = 0; v.w = *g_pWidth; v.h = *g_pHeight; v.zn = 0.0f; v.zf = 1.0f;
        ((VpFn)VT(dev, 0xA0))(dev, &v);
    }
    return hr;
}
/* The car viewer in the menu sets its projection (fov pi/4) once, before any
 * BeginScene, so the 4:3 aspect is applied just around that single call. */
typedef int (__fastcall *ProjFn)(int, int, DWORD, DWORD, DWORD, DWORD);
static ProjFn g_projOrig;
static int __fastcall my_carproj(int a, int b, DWORD fov, DWORD s, DWORD zn, DWORD zf) {
    int r;
    if (g_fullAspect > 4.0f / 3.0f) g_aspect = 4.0f / 3.0f;
    r = g_projOrig(a, b, fov, s, zn, zf);
    if (!g_fe) g_aspect = g_fullAspect;
    return r;
}
/* White line fix. The game shifts textured menu tiles by half a pixel of a
 * 1280x960 screen (-1/1280, +1/960) but not the single-colour panel fills
 * (z = 1), so at high resolution a 1 px gap opens at the fill's left/top edge
 * (visible on the last screen before a race). Extend those two edges. */
typedef HRESULT (WINAPI *DpupFn)(void *, DWORD, DWORD, const void *, DWORD);
static HRESULT WINAPI my_dpup(void *dev, DWORD type, DWORD n, const void *data, DWORD stride) {
    DpupFn f = (DpupFn)VT(dev, 0x120);
    if (g_fe && type == 5 && n == 2 && stride == 32) {
        float v[32]; DWORD *d = (DWORD *)v; const DWORD *q = (const DWORD *)data; int i, ok = 1;
        for (i = 0; i < 32; i++) d[i] = q[i];
        for (i = 0; i < 4; i++)
            if (v[i * 8 + 2] != 1.0f || d[i * 8 + 3] != d[3] ||
                (v[i * 8 + 4] != 0.0f && v[i * 8 + 4] != 1.0f) ||
                (v[i * 8 + 5] != 0.0f && v[i * 8 + 5] != 1.0f)) ok = 0;
        if (ok && v[0] == v[16] && v[8] == v[24] && v[1] == v[9] && v[17] == v[25]) {
            int l = v[0] < v[8] ? 0 : 1, t = v[1] > v[17] ? 0 : 2;
            v[l * 8] -= 1.0f / 1280.0f; v[(l + 2) * 8] -= 1.0f / 1280.0f;
            v[t * 8 + 1] += 1.0f / 960.0f; v[(t + 1) * 8 + 1] += 1.0f / 960.0f;
            return f(dev, type, n, v, stride);
        }
    }
    return f(dev, type, n, data, stride);
}
static void hook6(BYTE *at, const void *to) { /* call [reg+d32] -> call to; nop */
    BYTE c[6]; c[0] = 0xE8; put32(c + 1, (DWORD)((BYTE *)to - (at + 5))); c[5] = 0x90;
    writemem(at, c, 6);
}
static void patch_menu(void) {
    /* push eax; mov edx,[eax]; call [edx+88]; test eax,eax; jge */
    static const short pb[] = {0x50, 0x8B, 0x10, 0xFF, 0x92, 0x88, 0, 0, 0, 0x85, 0xC0, 0x7D};
    /* push eax; mov ecx,[eax]; call [ecx+8C]; test eax,eax; jge */
    static const short pe[] = {0x50, 0x8B, 0x08, 0xFF, 0x91, 0x8C, 0, 0, 0, 0x85, 0xC0, 0x7D};
    /* push edx; push eax; call [ecx+A0]; test eax,eax; pop edi; pop esi; pop ebx; jge */
    static const short pv[] = {0x52, 0x50, 0xFF, 0x91, 0xA0, 0, 0, 0, 0x85, 0xC0, 0x5F, 0x5E, 0x5B, 0x7D};
    /* push 100.0; push 1.0; push 1.0; push pi/4; call SetProjection (car viewer) */
    static const short pc[] = {0x68, 0, 0, 0xC8, 0x42, 0x68, 0, 0, 0x80, 0x3F, 0x68, 0, 0, 0x80, 0x3F, 0x68, 0xDB, 0x0F, 0x49, 0x3F, 0xE8};
    /* push edx; push esi; push 0; push 0; push eax; call [ecx+90h] = Clear */
    static const short pl[] = {0x52, 0x56, 0x6A, 0, 0x6A, 0, 0x50, 0xFF, 0x91, 0x90, 0, 0, 0};
    BYTE *b, *e, *v, *c, *m; int n = 0, nc = 0;
    if (!g_pillar) { logs("Menu 4:3: off (MenuPillarbox=false)", 0); return; }
    b = scan(pb, 12); e = scan(pe, 12); v = scan(pv, 14);
    logx("Menu 4:3: BeginScene call ", (DWORD)b);
    logx("Menu 4:3: EndScene call ", (DWORD)e);
    logx("Menu 4:3: SetViewport call ", (DWORD)v);
    if ((DWORD)b <= 1 || (DWORD)e <= 1 || (DWORD)v <= 1 || !g_pWidth || !(c = cave_alloc())) {
        logs("Menu 4:3: patterns not found, skipped", 0); g_missing |= 1; return;
    }
    /* stub: [esp]=ret, [esp+4]=dev, [esp+8]=caller of the BeginScene wrapper */
    c[n++] = 0xFF; c[n++] = 0x74; c[n++] = 0x24; c[n++] = 0x08; /* push [esp+8] */
    c[n++] = 0xFF; c[n++] = 0x74; c[n++] = 0x24; c[n++] = 0x08; /* push [esp+8] = dev */
    c[n++] = 0xE8; put32(c + n, (DWORD)((BYTE *)&my_begin - (c + n + 4))); n += 4;
    c[n++] = 0xC2; c[n++] = 0x04; c[n++] = 0x00;                /* ret 4 */
    hook6(v + 2, &my_setviewport);
    hook6(e + 3, &my_end);
    hook6(b + 3, c);
    m = scan(pl, 13);
    logx("Menu 4:3: Clear call ", (DWORD)m);
    if ((DWORD)m > 1) hook6(m + 7, &my_clear);
    m = scan(pc, 21);
    logx("Menu 4:3: car viewer projection call ", (DWORD)m);
    if ((DWORD)m > 1) {
        BYTE t[4];
        g_projOrig = (ProjFn)(m + 25 + (int)get32(m + 21));
        put32(t, (DWORD)((BYTE *)&my_carproj - (m + 25)));
        writemem(m + 21, t, 4);
    }
    /* all "call [ecx|edx+120h]" = IDirect3DDevice8::DrawPrimitiveUP */
    for (m = g_base + 0x1000; m + 8 <= g_base + g_size; m++)
        if (m[0] == 0xFF && (m[1] == 0x91 || m[1] == 0x92) && get32(m + 2) == 0x120) { hook6(m, &my_dpup); nc++; }
    logx("Menu 4:3: DrawPrimitiveUP calls hooked ", nc);
    logs("Menu 4:3: hooked", 0);
}

/* Career bank box ("Konto / Poplatek" over the amounts): the game divides the
 * box size, given for 800x600, by the real resolution, so the labels slide onto
 * the amounts the higher the resolution is. Divide by 800 and 600 instead. */
static const float g_refW = 800.0f, g_refH = 600.0f;
static void patch_bank(void) {
    /* fld [esi+F8]; fdiv [W]; mov ecx,4; fmul [esi+70] */
    static const short pw[] = {0xD9, 0x86, 0xF8, 0, 0, 0, 0xD8, 0x35, -1, -1, -1, -1, 0xB9, 4, 0, 0, 0, 0xD8, 0x4E, 0x70,
        /* fstp [esp+10]; fld [esi+FC]; fdiv [H]; fmul [esi+74]; fstp [esp+18] */
        0xD9, 0x5C, 0x24, 0x10, 0xD9, 0x86, 0xFC, 0, 0, 0, 0xD8, 0x35, -1, -1, -1, -1, 0xD8, 0x4E, 0x74, 0xD9, 0x5C, 0x24, 0x18};
    BYTE *a = scan(pw, 43), t[4];
    logx("Bank box text at ", (DWORD)a);
    if ((DWORD)a <= 1) return;
    put32(t, (DWORD)&g_refW); writemem(a + 8, t, 4);
    put32(t, (DWORD)&g_refH); writemem(a + 32, t, 4);
}

/* Race pause box and its Yes/No box sit at fixed pixels 273,231, the centre for
 * 800x600 only. Keep the same offset from the real screen centre. */
static BYTE *g_px[2], *g_py[2];
static void patch_pause(void) {
    /* mov edx,273; xor ecx,ecx; push eax; push 40h; push tbl; push 0; push 231; call */
    static const short p1[] = {0xBA, 0x11, 1, 0, 0, 0x33, 0xC9, 0x50, 0x6A, 0x40, 0x68, -1, -1, -1, -1, 0x6A, 0, 0x68, 0xE7, 0, 0, 0, 0xE8};
    /* push 231; mov edx,273; xor ecx,ecx */
    static const short p2[] = {0x68, 0xE7, 0, 0, 0, 0xBA, 0x11, 1, 0, 0, 0x33, 0xC9};
    BYTE *a = scan(p1, 23), *b = scan(p2, 12);
    logx("Pause box at ", (DWORD)a); logx("Pause yes/no box at ", (DWORD)b);
    if ((DWORD)a > 1) { g_px[0] = a + 1; g_py[0] = a + 18; }
    if ((DWORD)b > 1) { g_px[1] = b + 6; g_py[1] = b + 1; }
}
static void place_pause(int w, int h) {
    BYTE t[4]; int i;
    if (w < 800 || h < 600) return;
    for (i = 0; i < 2; i++) if (g_px[i]) {
        put32(t, (DWORD)(w / 2 - 127)); writemem(g_px[i], t, 4);
        put32(t, (DWORD)(h / 2 - 69)); writemem(g_py[i], t, 4);
    }
}

/* ---------- message for unsupported game versions ---------- */
typedef int (WINAPI *MsgFn)(HWND, LPCSTR, LPCSTR, UINT);
typedef HWND (WINAPI *CreateFn)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static CreateFn g_createOrig;
static LONG g_warned;
static void warn(void) {
    MsgFn box = (MsgFn)GetProcAddress(GetModuleHandleA("user32.dll"), "MessageBoxA");
    char id[24], old[24], t[640];
    /* once per game version and kind of problem, remembered in the ini */
    hex32(id, ((IMAGE_NT_HEADERS *)(g_base + ((IMAGE_DOS_HEADER *)g_base)->e_lfanew))->FileHeader.TimeDateStamp);
    scat(id, g_missing & 2 ? "-off" : "-partial");
    GetPrivateProfileStringA("State", "MessageShown", "", old, sizeof old, g_ini);
    if (lstrcmpiA(id, old) == 0) { logs("Message: already shown before", 0); return; }
    WritePrivateProfileStringA("State", "MessageShown", id, g_ini);
    if (!box) return;
    logs("Message: shown", 0);
    t[0] = 0;
    scat(t, "This version of Rally Championship Xtreme is not supported yet.\n\n");
    scat(t, g_missing & 2 ? "The widescreen fix is turned off." : "The widescreen fix works only partly.");
    scat(t, " The game will now start normally.\n\n"
            "Please open an issue and attach RallyXtremeWidescreenFix.log from the game folder:\n"
            "https://github.com/Robinovec/rally-championship-xtreme-widescreen-fix/issues\n\n"
            "This message is shown only once.");
    box(0, t, "Rally Championship Xtreme Widescreen Fix 1.3", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
}
/* The game's first CreateWindowExA call: its own thread, no loader lock and
 * no full-screen window yet, so the message cannot get stuck behind the game. */
static HWND WINAPI my_create(DWORD ex, LPCSTR cls, LPCSTR name, DWORD st, int x, int y, int w, int h,
                             HWND par, HMENU menu, HINSTANCE inst, LPVOID p) {
    if (InterlockedExchange(&g_warned, 1) == 0) warn();
    return g_createOrig(ex, cls, name, st, x, y, w, h, par, menu, inst, p);
}
static void arm_warning(IMAGE_NT_HEADERS *nt) {
    IMAGE_IMPORT_DESCRIPTOR *d; DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!g_missing) return;
    logs(g_missing & 2 ? "Unsupported game version: fix is off" : "Unsupported game version: fix is partial", 0);
    for (d = (IMAGE_IMPORT_DESCRIPTOR *)(g_base + rva); rva && d->Name; d++) {
        DWORD *names = (DWORD *)(g_base + d->OriginalFirstThunk), *iat = (DWORD *)(g_base + d->FirstThunk); int i;
        if (!d->OriginalFirstThunk || lstrcmpiA((char *)(g_base + d->Name), "user32.dll") != 0) continue;
        for (i = 0; names[i]; i++)
            if (!(names[i] & 0x80000000) && lstrcmpiA((char *)(g_base + names[i] + 2), "CreateWindowExA") == 0) {
                BYTE t[4];
                g_createOrig = (CreateFn)iat[i]; put32(t, (DWORD)&my_create);
                if (writemem((BYTE *)&iat[i], t, 4)) logs("Message: armed", 0);
                return;
            }
    }
    logs("Message: CreateWindowExA import not found", 0);
}

static DWORD WINAPI watcher(LPVOID unused) {
    int lw = 0, lh = 0; char t[64];
    (void)unused;
    for (;;) {
        Sleep(500);
        if (g_pWidth && g_pHeight) {
            int w = *g_pWidth, h = *g_pHeight;
            if (w > 0 && h > 0 && (w != lw || h != lh)) {
                lw = w; lh = h; g_fullAspect = (float)w / (float)h; place_pause(w, h);
                if (!g_fe) g_aspect = g_fullAspect;
                t[0] = 0; udec(t, w); scat(t, "x"); udec(t + slen(t), h); scat(t, " -> aspect ");
                fstr(t + slen(t), g_fullAspect); logs("Game back buffer ", t);
            }
        }
    }
    return 0;
}

static void start(void) {
    char dir[MAX_PATH], path[MAX_PATH], v[32], exe[MAX_PATH]; int i, skipIntro;
    IMAGE_DOS_HEADER *dos; IMAGE_NT_HEADERS *nt; HMODULE pin;

    GetModuleFileNameA(g_self, dir, MAX_PATH);
    for (i = slen(dir); i > 0 && dir[i - 1] != '\\' && dir[i - 1] != '/'; i--) ;
    dir[i] = 0;
    path[0] = 0; scat(path, dir); scat(path, "RallyXtremeWidescreenFix.log");
    g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
    logs("RallyXtremeWidescreenFix 1.4 (pattern-based rewrite of AlphaYellow FOV fix)", 0);

    GetModuleFileNameA(0, exe, MAX_PATH); logs("Process: ", exe);
    for (i = slen(exe); i > 0 && exe[i - 1] != '\\'; i--) ;
    if (lstrcmpiA(exe + i, "Rally.exe") != 0) { logs("Not Rally.exe, doing nothing", 0); return; }

    if (GetModuleHandleA("RallyXtremeFixCZ.asi")) {
        logs("Old RallyXtremeFixCZ.asi is loaded too, doing nothing. Delete RallyXtremeFixCZ.*", 0); return;
    }

    path[0] = 0; scat(path, dir); scat(path, "RallyXtremeWidescreenFix.ini"); scat(g_ini, path);
    GetPrivateProfileStringA("Fix", "Enabled", "true", v, sizeof v, path);
    if (v[0] == 'f' || v[0] == 'F' || v[0] == '0') { logs("Disabled in ini", 0); return; }
    GetPrivateProfileStringA("Settings", "FOVFactor", "1.0", v, sizeof v, path);
    g_fovFactor = parsef(v); if (g_fovFactor < 0.1f || g_fovFactor > 5.0f) g_fovFactor = 1.0f;
    { char t[32]; t[0] = 0; fstr(t, g_fovFactor); logs("FOVFactor ", t); }
    GetPrivateProfileStringA("Settings", "MenuPillarbox", "true", v, sizeof v, path);
    g_pillar = !(v[0] == 'f' || v[0] == 'F' || v[0] == '0');

    GetPrivateProfileStringA("Settings", "SkipIntro", "true", v, sizeof v, path);
    skipIntro = !(v[0] == 'f' || v[0] == 'F' || v[0] == '0');

    /* keep us loaded even if Miles (Mss32) FreeLibrary()s the .asi */
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCSTR)&start, &pin);

    g_base = (BYTE *)GetModuleHandleA(0);
    dos = (IMAGE_DOS_HEADER *)g_base; nt = (IMAGE_NT_HEADERS *)(g_base + dos->e_lfanew);
    g_size = nt->OptionalHeader.SizeOfImage;
    logx("Rally.exe base ", (DWORD)g_base);

    readcfg();
    if (!patch_aspect()) {
        g_missing = 2; arm_warning(nt); logs("Done, nothing patched", 0); return;
    }
    patch_livesize();
    patch_fov();
    patch_menu();
    patch_pause();
    patch_bank();
    if (skipIntro) patch_intro(); else logs("Intro: left on (SkipIntro=false)", 0);
    arm_warning(nt);
    if (g_pWidth) CloseHandle(CreateThread(0, 0, watcher, 0, 0, 0));
    logs("Done", 0);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH && InterlockedExchange(&g_started, 1) == 0) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        start();
    }
    return TRUE;
}
