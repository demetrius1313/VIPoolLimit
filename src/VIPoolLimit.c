// VIPoolLimit: adaptive draw distance, detail and off-screen streaming for GTA VI 1.0.2.1 under VODKA.
// Changes 21 numbers in the game's memory and no code. No game or VODKA file is touched. Remove the DLL to undo.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <psapi.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <dxgi1_4.h>
#define MB (1024ull * 1024ull)
#include "vram.h"
#include "dyn.h"
#include "trial.h"

#define RVA_TOTAL 0x9C3E060    // streaming pool: its limit and what is in use, bytes. Only read.
#define RVA_USED  0x98D26D8
#define RVA_CMP1  0x014C6D2    // cmp r8,  [total]
#define RVA_CMP2  0x5238518    // cmp rax, [total]
#define RVA_STEP  0x6849844    // float: least step of the game clock, s: 1 / the frame-rate cap. Only read.
#define RVA_SSTEP 0x222605A    // vmovss xmm4, [step]
#define RVA_SCORE 0x9F36104   // float[7]: lowest score at which a model is requested, per level of detail
#define RVA_SCMP1 0x0096B39   // vmovss xmm1, [rcx+rax*4+0x200e4]
#define RVA_SCMP2 0x0096CBB
#define RVA_LOD    0xA15E200   // float: object distance scale, 1 = the console's
#define RVA_CULL   0x684984C   // float: size under which small objects are dropped, 1 = the console's
#define RVA_DETAIL 0xA15E0AC   // float: distance scale of detailed models (level 0 of the game's seven), 1 = the console's
#define RVA_PROPS  0xA15E0C0   // float: the same of single props (level 5)
#define RVA_CARS   0x8FE0850   // float: added to 1 in the detail distance of vehicles, 0 = the console's
#define RVA_MINOR  0xA15E0C8   // float[14]: distance factors of less important objects, two rows (kinds 0x40 and 0x50) of seven levels
#define RVA_CLOCK  0xA958380   // {uint32 ms, uint32 frames} of the clock that never pauses or slows down
                               // Only its frames are used: its ms counts no frame as shorter than the cap, so
                               // uneven but punctual frames look late in it.
#define RVA_TICK   0x7446270   // int64: performance counter at the last frame
#define RVA_PERIOD 0x9E4F5C0   // float: length of one count of it, s
#define RVA_PLAY   0xABBEF40   // the same of the clock that stops in menus
typedef struct { DWORD rva; BYTE b[8]; } Sig;
static const Sig DSIG[] = {
    {0x045F476, {0xC5, 0xFA, 0x10, 0x05, 0x82, 0xED, 0xCF, 0x09}},   // vmovss xmm0, [lod]
    {0x01DA513, {0xC5, 0xFA, 0x10, 0x05, 0x31, 0xF3, 0x66, 0x06}},   // vmovss xmm0, [cull]
    {0x22268C9, {0x48, 0x8D, 0x0D, 0xB0, 0x1A, 0x73, 0x08, 0xC5}},   // lea rcx, [clock]
    {0x2226741, {0x48, 0x8D, 0x0D, 0xF8, 0x87, 0x99, 0x08, 0xC5}},   // lea rcx, [play]
    {0x22266BD, {0x48, 0x8B, 0x0D, 0xAC, 0xFB, 0x21, 0x05, 0x48}},   // mov rcx, [tick]
    {0x22266D4, {0xC5, 0xFA, 0x59, 0x3D, 0xE4, 0x8E, 0xC2, 0x07}},   // vmulss xmm7, xmm0, [period]
};
static const Sig ESIG[] = {   // without these only distance and small objects are used
    {0x3E57551, {0xC5, 0xF8, 0x10, 0x0D, 0x53, 0x6B, 0x30, 0x06}},   // vmovups xmm?, [detail]
    {0x3E575E8, {0xC5, 0xFB, 0x10, 0x0D, 0xCC, 0x6A, 0x30, 0x06}},   // vmovsd xmm?, [detail + 16], the second half is [props]
    {0x551879A, {0xC5, 0xFA, 0x10, 0x05, 0xAE, 0x80, 0xAC, 0x03}},   // vmovss xmm0, [cars]
};
static const Sig MSIG[] = {   // without these less important objects keep the console's factors
    {0x3E57645, {0xC5, 0xFC, 0x10, 0x05, 0x7B, 0x6A, 0x30, 0x06}},   // vmovups ymm0, [minor]
    {0x3E57684, {0xC5, 0xF8, 0x10, 0x05, 0x5C, 0x6A, 0x30, 0x06}},   // vmovups xmm0, [minor + 32]
    {0x3E57591, {0xC5, 0xFB, 0x10, 0x05, 0x5F, 0x6B, 0x30, 0x06}},   // vmovsd xmm0, [minor + 48]
    {0x4F2E3CA, {0xC5, 0xFA, 0x10, 0x8C, 0x24, 0x90, 0x00, 0x00}},   // vmovss xmm1, [rsp + 0x90]: the factor of kind 0x40 is used
    {0x4F2E3D7, {0xC5, 0xFA, 0x10, 0x8C, 0x24, 0x98, 0x00, 0x00}},   // the same of kind 0x50
};
static const BYTE SCMP[] = {0xC5, 0xFA, 0x10, 0x8C, 0x81, 0xE4, 0x00, 0x02, 0x00};
static const BYTE SSTEP[] = {0xC5, 0xFA, 0x10, 0x25, 0xE2, 0x37, 0x62, 0x04};
static const BYTE CMP1[] = {0x4C, 0x3B, 0x05, 0x87, 0x19, 0xAF, 0x09};
static const BYTE CMP2[] = {0x48, 0x3B, 0x05, 0x41, 0x5B, 0xA0, 0x04};

static HMODULE self;
static wchar_t ini[MAX_PATH], logpath[MAX_PATH];

static void say(const char *fmt, ...) {
    FILE *f = _wfopen(logpath, L"a");
    if (!f) return;
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(f, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a);
    fputc('\n', f); fclose(f);
}

static BYTE *find_game(void) {
    HMODULE m[1024]; DWORD need = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), m, sizeof m, &need)) return NULL;
    DWORD n = need / sizeof(HMODULE); if (n > 1024) n = 1024;
    for (DWORD i = 0; i < n; i++) {
        wchar_t name[MAX_PATH]; MODULEINFO mi;
        if (!K32GetModuleBaseNameW(GetCurrentProcess(), m[i], name, MAX_PATH)) continue;
        if (_wcsnicmp(name, L"larp-image", 10)) continue;
        if (K32GetModuleInformation(GetCurrentProcess(), m[i], &mi, sizeof mi) && mi.SizeOfImage > RVA_PLAY + 8)
            return (BYTE *)m[i];
    }
    return NULL;
}

static int read_mem(const void *p, void *out, SIZE_T n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), p, out, n, &got) && got == n;
}

// An object out of view scores 1 + 1/distance; one in view scores 6 or more.
// Raising a level's threshold to 1 + 1/range drops only far objects out of view.
// The game itself writes 6 here under memory pressure: a higher value is left alone.
static void hold_score(volatile float *slot, float want, float *ours) {
    float now = *slot;
    if (want > 0) { if (now < want || (now == *ours && now != want)) *slot = want; *ours = want; }
    else if (*ours > 0) { if (now == *ours) *slot = 0; *ours = 0; }
}
static float score_for(unsigned range) { return range ? 1.0f + 1.0f / (range < 10 ? 10 : range) : 0; }

#ifdef FAKE_VRAM
static int vram_open(unsigned *mb) { FILE *f = fopen("card.txt", "r"); *mb = 6144; if (f) { fscanf(f, "%u", mb); fclose(f); } return 1; }
static int vram_read(int *u, int *b) { FILE *f = fopen("vram.txt", "r"); int n = f ? fscanf(f, "%d %d", u, b) : 0; if (f) fclose(f); return n == 2; }
#else
static IDXGIAdapter3 *card;
// The card with the most memory of its own: skips the integrated one of a laptop.
static int vram_open(unsigned *mb) {
    HMODULE d = LoadLibraryW(L"dxgi.dll"); if (!d) return 0;
    typedef HRESULT (WINAPI *Make)(REFIID, void **);
    Make make = (Make)(void *)GetProcAddress(d, "CreateDXGIFactory1");
    IDXGIFactory1 *f = NULL; IDXGIAdapter1 *a = NULL; SIZE_T best = 0;
    if (!make || FAILED(make(&IID_IDXGIFactory1, (void **)&f))) return 0;
    for (UINT i = 0; IDXGIFactory1_EnumAdapters1(f, i, &a) == S_OK; i++) {
        DXGI_ADAPTER_DESC1 q; IDXGIAdapter3 *a3 = NULL;
        if (SUCCEEDED(IDXGIAdapter1_GetDesc1(a, &q)) && !(q.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && q.DedicatedVideoMemory > best
            && SUCCEEDED(IDXGIAdapter1_QueryInterface(a, &IID_IDXGIAdapter3, (void **)&a3))) {
            if (card) IDXGIAdapter3_Release(card);
            card = a3; best = q.DedicatedVideoMemory;
        }
        IDXGIAdapter1_Release(a);
    }
    IDXGIFactory1_Release(f);
    *mb = (unsigned)(best / MB);
    return card != NULL;
}
static int vram_read(int *u, int *b) {
    DXGI_QUERY_VIDEO_MEMORY_INFO q;
    if (FAILED(IDXGIAdapter3_QueryVideoMemoryInfo(card, 0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &q))) return 0;
    *u = (int)(q.CurrentUsage / MB); *b = (int)(q.Budget / MB); return 1;
}
#endif

// Keeps a value of the game at ours. Someone else's write (VODKA's menu) is remembered as the value to give back.
typedef struct { volatile float *at; float ours, theirs; int on; } Held;
static void held_set(Held *h, float v) {
    float now = *h->at;
    if (!h->on || now != h->ours) h->theirs = now;
    h->on = 1; h->ours = v;
    if (now != v) *h->at = v;
}
static void held_drop(Held *h) { if (h->on && *h->at == h->ours) *h->at = h->theirs; h->on = 0; }

// Ctrl+F11 while the game has the keyboard.
static int key_hit(void) {
    static int was; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    int now = pid == GetCurrentProcessId() && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_F11) & 0x8000), hit = now && !was;
    was = now; return hit;
}

static DWORD WINAPI work(LPVOID unused) {
    (void)unused;
    DeleteFileW(logpath);
    say("VIPoolLimit 1.6.2 loaded, waiting for the game");
    BYTE *g = NULL;
    for (int i = 0; i < 6000 && !g; i++) { g = find_game(); if (!g) Sleep(100); }
    if (!g) { say("game image not found, nothing changed"); return 0; }
    // The mod's name up to 1.4. Two copies would fight over the same numbers.
    HMODULE old = GetModuleHandleW(L"GtaPoolLimit.dll");
    if (old && !GetProcAddress(old, "Retired")) { say("the old GtaPoolLimit.dll is loaded too: delete it from mods. Nothing changed"); return 0; }

    BYTE a[7], b[7];
    if (!read_mem(g + RVA_CMP1, a, 7) || !read_mem(g + RVA_CMP2, b, 7) || memcmp(a, CMP1, 7) || memcmp(b, CMP2, 7)) {
        say("different game build, nothing changed"); return 0;
    }
    volatile uint64_t *total = (uint64_t *)(g + RVA_TOTAL), *used = (uint64_t *)(g + RVA_USED);
    volatile float *step = (float *)(g + RVA_STEP);
    BYTE e[8]; int step_ok = read_mem(g + RVA_SSTEP, e, 8) && !memcmp(e, SSTEP, 8);
    volatile float *score = (float *)(g + RVA_SCORE);
    BYTE c[9], d[9];
    int score_ok = read_mem(g + RVA_SCMP1, c, 9) && read_mem(g + RVA_SCMP2, d, 9) && !memcmp(c, SCMP, 9) && !memcmp(d, SCMP, 9);
    if (!score_ok) say("score code differs, range settings are off");
    float ours_prop = 0, ours_hd = 0, want_prop = 0, want_hd = 0; unsigned rp = 0, rh = 0;
    while (*total == 0) Sleep(100);
    say("streaming pool %llu MB (3977 = Series S, 6236 = Series X)", *total / MB);

    Trim trim = {0}; unsigned vmb = 0; int autos = 0, vram = vram_open(&vmb), vu = 0, vb = 0;
    const Card *k = card_for(0, vmb); int kset = -1;
    if (!vram) say("card memory cannot be read, automatic range is off");
    int dyn_ok = 1, dyn_on = 0, live = 0;
    for (int i = 0; i < 6; i++) { BYTE x[8]; if (!read_mem(g + DSIG[i].rva, x, 8) || memcmp(x, DSIG[i].b, 8)) { dyn_ok = 0; say("draw distance code %d differs, automatic distance is off", i); } }
    int extra_ok = dyn_ok, extra = 0;
    for (int i = 0; i < 3 && extra_ok; i++) { BYTE x[8]; if (!read_mem(g + ESIG[i].rva, x, 8) || memcmp(x, ESIG[i].b, 8)) { extra_ok = 0; say("detail code %d differs, only distance is adjusted", i); } }
    Held lod = {(float *)(g + RVA_LOD)}, cull = {(float *)(g + RVA_CULL)}, more[3] = {{(float *)(g + RVA_DETAIL)}, {(float *)(g + RVA_PROPS)}, {(float *)(g + RVA_CARS)}};
    int minor_code = extra_ok, minor_ok = 0; float base[14] = {0}; Held minor[14];
    for (int i = 0; i < 5 && minor_code; i++) { BYTE x[8]; if (!read_mem(g + MSIG[i].rva, x, 8) || memcmp(x, MSIG[i].b, 8)) { minor_code = 0; say("code %d of less important objects differs, they are left alone", i); } }
    for (int j = 0; j < 14; j++) minor[j] = (Held){(float *)(g + RVA_MINOR) + j};
    volatile uint64_t *clock = (uint64_t *)(g + RVA_CLOCK), *play = (uint64_t *)(g + RVA_PLAY);
    volatile int64_t *tickat = (int64_t *)(g + RVA_TICK); volatile float *period = (float *)(g + RVA_PERIOD);
    Dyn dyn = {0}; uint64_t c0 = 0, p0 = 0; int64_t t0 = 0; int m0 = 0; unsigned best = 0, worst = 0, fps = 0; float sum = 0; int goal = 1;
    Trial trial = {0}; int asked = 0, ask = 0, frames = 0; float spent = 0; static const char *KIND[T_KINDS] = {"console 100 %", "as VODKA is set", "shortest"};
    int tick = 0; uint64_t peak = 0;
    for (;; tick++) {
        if (tick % 40 == 0) {
            int ng = GetPrivateProfileIntW(L"card", L"gb", 0, ini);
            if (ng != kset) { kset = ng; k = card_for(ng, vmb); memset(&trim, 0, sizeof trim); say("card %u MB, profile %d GB%s", vmb, k->gb, ng ? " (from the ini)" : ""); }
            unsigned np = score_ok ? GetPrivateProfileIntW(L"offscreen", L"prop_range", 0, ini) : 0;
            unsigned nh = score_ok ? GetPrivateProfileIntW(L"offscreen", L"hd_range", 0, ini) : 0;
            int na = vram && score_ok && GetPrivateProfileIntW(L"offscreen", L"auto", 0, ini);
            if (na != autos) { autos = na; memset(&trim, 0, sizeof trim); say("automatic range %s", na ? "on" : "off"); }
            if (autos) { np = k->prop[trim.level]; nh = k->hd[trim.level]; }
            if (np != rp || nh != rh) {
                rp = np; rh = nh; want_prop = score_for(rp); want_hd = score_for(rh);
                say("offscreen range: props %u, hd %u (0 = game default)", rp, rh);
            }
            unsigned dn = dyn_ok && GetPrivateProfileIntW(L"distance", L"auto", 0, ini);
            unsigned db = GetPrivateProfileIntW(L"distance", L"max", 100, ini), dw = GetPrivateProfileIntW(L"distance", L"min", 0, ini);
            unsigned df = GetPrivateProfileIntW(L"distance", L"fps", 0, ini);
            int dg = !df;                                                  // no frame rate asked for: the cap, or what can be held
            if (!df) { float st = step_ok ? *step : 0; df = st > 0.004f && st < 0.06f ? (unsigned)(1 / st + 0.5f) : 30; }   // the cap set in VODKA
            if (!dw) dw = k->min;
            if (db > 150) db = 150; if (db < 50) db = 50; if (dw < 50) dw = 50; if (dw > db) dw = db; if (df < 20) df = 20; if (df > 120) df = 120;
            int nt = GetPrivateProfileIntW(L"distance", L"test", 0, ini) != 0; if (nt && !ask) asked = 1; ask = nt;
            int de = dn && extra_ok && GetPrivateProfileIntW(L"distance", L"detail", 1, ini);
            if ((int)dn != dyn_on || (dn && (db != best || dw != worst || df != fps || dg != goal || de != extra))) {
                dyn_on = dn; best = db; worst = dw; fps = df; goal = dg; extra = de; live = m0 = 0; sum = 0; trial.on = 0;
                if (!dn) { held_drop(&lod); held_drop(&cull); }
                if (!de) { for (int i = 0; i < 3; i++) held_drop(&more[i]); for (int j = 0; j < 14; j++) held_drop(&minor[j]); }
                say(dn ? "automatic distance on: %u to %u %%, %u fps, detail %s" : "automatic distance off", worst, best, fps, de ? "on" : "off");
            }
        }
        if (key_hit()) asked = 1;
        if (vram && tick % 10 == 5 && vram_read(&vu, &vb) && autos && !trial.on) {
            int was = trim.level, now = trim_tick(&trim, k, vu, vb);
            if (now != was) {
                rp = k->prop[now]; rh = k->hd[now]; want_prop = score_for(rp); want_hd = score_for(rh);
                say("card %d of %d MB: level %d -> %d, props %u, hd %u", vu, vb, was, now, rp, rh);
            }
        }
        if (dyn_on && live && lod.on) { held_set(&lod, lod.ours); held_set(&cull, cull.ours); for (int i = 0; i < 3; i++) if (more[i].on) held_set(&more[i], more[i].ours); for (int j = 0; j < 14; j++) if (minor[j].on) held_set(&minor[j], minor[j].ours); }
        if (dyn_on && tick % 10 == 0) {
            uint64_t c1, p1; int64_t t1;
            for (int i = 0; i < 8; i++) { c1 = *clock; p1 = *play; t1 = *tickat; if (c1 == *clock && t1 == *tickat) break; }   // all of one frame
            float ms = (float)((double)(t1 - t0) * *period * 1000); unsigned n = (unsigned)(c1 >> 32) - (unsigned)(c0 >> 32), played = (unsigned)(p1 >> 32) - (unsigned)(p0 >> 32);
            int seen = t0 != 0; c0 = c1; p0 = p1; t0 = t1;
            if (seen && n >= 3 && n < 1000 && played * 2 >= n) {   // not in a menu, not loading
                float now = *lod.at;
                if (*used > 1200 * MB) { m0++; if (!live) sum += ms / n; } else { m0 = 0; sum = 0; }               // the pool is nearly empty while the world loads
                if (!live && m0 >= 20 && now > 0.1f && now < 4) {   // 10 s of play: VODKA has set its own distance by now
                    if (minor_code && !minor[0].on) {               // the game fills these in long after it makes the pool
                        minor_ok = 1;
                        for (int j = 0; j < 14; j++) { base[j] = *minor[j].at; if (!(base[j] > 0.05f && base[j] < 1.01f)) minor_ok = 0; }
                        say("less important objects: factors %.2f %.2f %.2f %.2f and %.2f %.2f %.2f %.2f%s", base[0], base[1], base[4], base[5], base[7], base[8], base[11], base[12], minor_ok ? "" : ", not as expected, they are left alone");
                    }
                    live = 1; dyn_init(&dyn, lod.on ? lod.theirs : now, step_max(best / 100.f), step_min(worst / 100.f), 1000.f / fps, sum / m0, goal);
                    say("distance %.0f %%, small objects %.2f: taking over at step %d of %d..%d. Frames take %.1f ms, holding %.0f fps", now * 100, *cull.at, dyn.i, dyn.best, dyn.worst, sum / m0, 1000 / dyn.target);
                }
                if (live) { frames += n; spent += ms; }
                if (live && asked && !trial.on) { trial_start(&trial); asked = 0; Beep(880, 120); say("test: stay where you are for %d s. Three distances in turn", T_STAGES * (T_SETTLE + T_MEASURE) / 2); }
                if (live && trial.on) {
                    int kind = trial_kind(&trial), stage = trial.stage, end = trial_tick(&trial, ms / n, dyn.target, vb - vu);
                    if (end) say("test %d of %d: %s, %.1f ms, %.0f MB left", stage + 1, T_STAGES, KIND[kind], trial.n[stage] ? trial.sum[stage] / trial.n[stage] : 0, trial.n[stage] ? trial.left[stage] / trial.n[stage] : 0);
                    if (end == 2) {
                        Cost c[T_KINDS]; for (int i = 0; i < T_KINDS; i++) { c[i] = trial_cost(&trial, i); say("test result: %-15s %.1f ms = %.1f fps, stages differ by %.1f ms, %d %% of the time at the cap, %.0f MB left", KIND[i], c[i].ms, 1000 / c[i].ms, c[i].spread, c[i].held, c[i].left); }
                        if (c[T_CONSOLE].held > 60) say("test: even the console's distance keeps up here. Repeat it in a heavier place");
                        Beep(660, 120); Beep(880, 200); dyn.slow = dyn.good = dyn.falling = 0; dyn.rest = 6;
                    }
                }
                if (live) {
                    float aim = dyn.target; int was = dyn.i, si = trial.on ? dyn.i : dyn_tick(&dyn, ms / n, vb > 0 ? vb - vu : 0, k->rise, trim.level == LEVELS - 1);
                    Look l = look_at(!trial.on ? si : trial_kind(&trial) == T_SHORT ? dyn.worst : 0);
                    if (!extra) { l.dist *= l.detail; if (l.dist < 0.5f) l.dist = 0.5f; }   // one knob for both
                    if (trial.on && trial_kind(&trial) == T_VODKA) { l.dist = lod.theirs; l.small = cull.theirs; }
                    held_set(&lod, l.dist); held_set(&cull, l.small);
                    if (extra) { held_set(&more[0], l.detail); held_set(&more[1], l.props); held_set(&more[2], l.cars); if (minor_ok) for (int j = 0; j < 14; j++) held_set(&minor[j], minor_at(j, base[j], l.minor)); }
                    if (dyn.target != aim) say("holding %.0f fps now (cap %u)", 1000 / dyn.target, fps);
                    if (si != was) say("frame %.1f ms, card %d of %d MB: step %d -> %d, distance %.0f, detail %.0f, props %.0f %%, small %.2f, cars %.2f, minor %.0f %%", ms / n, vu, vb, was, si, l.dist * 100, l.detail * 100, l.props * 100, l.small, l.cars, l.minor * 100);
                }
            }
        }
        uint64_t u = *used;
        if (score_ok) { hold_score(&score[5], want_prop, &ours_prop); hold_score(&score[0], want_hd, &ours_hd); }
        if (u > peak) peak = u;
        if (tick % 1200 == 1199) { say("pool %llu MB, peak %llu MB, card %d of %d MB, level %d, step %d, %.1f fps", u / MB, peak / MB, vu, vb, trim.level, dyn.i, spent > 0 ? 1000.f * frames / spent : 0); frames = 0; spent = 0; }
        Sleep(50);
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    (void)r;
    if (why == DLL_PROCESS_ATTACH) {
        self = h; DisableThreadLibraryCalls(h);
        GetModuleFileNameW(h, ini, MAX_PATH);
        wchar_t *dot = wcsrchr(ini, L'.'); if (!dot) return TRUE;
        wcscpy(dot, L".ini"); wcscpy(logpath, ini); wcscpy(wcsrchr(logpath, L'.'), L".log");
        HANDLE t = CreateThread(NULL, 0, work, NULL, 0, NULL); if (t) CloseHandle(t);
    }
    return TRUE;
}
