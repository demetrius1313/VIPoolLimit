// A fake game that runs the real DLL (built with -DFAKE_VRAM): its frame time depends on the distance the mod sets.
// fake_game <card MB> <gb in the ini> <fps cap> <pool limit MB> [bad | nodetail | slow | full | trial]
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define M (1048576ull)
static BYTE *g; static volatile float *lod, *cull, *sc, *hd, *props, *cars, *minor; static volatile LONG run = 1, menu = 0; static volatile float fixed_ = 10, load = 15; static float cap = 33.333f, unit = 33.333f; static int budget, fails;
static void put(DWORD r, const char *h) { for (; *h; h += 2) { unsigned x; sscanf(h, "%2x", &x); g[r++] = x; } }
static DWORD WINAPI game(LPVOID u) {
    volatile ULONG64 *c = (void *)(g + 0xA958380), *p = (void *)(g + 0xABBEF40); volatile LONG64 *tick = (void *)(g + 0x7446270); double acc = 0; DWORD n = 1, pn = 1; (void)u;
    while (run) {
        float l = *lod, k = *cull, h = l * *hd, t = menu ? cap : (fixed_ + load * (0.30f + 0.30f * h * h + 0.12f * l * l + 0.13f * (1 + *cars) + 0.10f / (k > 0 ? k : 1) + 0.05f * minor[0] / 0.3f)) * unit / 33.333f;
        if (t < cap) t = cap;
        // Uneven but punctual: frames come 5 ms early and late in turn. The game's own ms count no frame as shorter than the cap.
        float raw = t + ((n & 1) ? 5.f : -5.f) * unit / 33.333f;
        if (n % 300 == 0) raw += 40;                                       // and a hitch every 10 s
        Sleep(3); acc += raw < cap ? cap : raw; n++; *tick += (LONG64)(raw * 10000); *c = ((ULONG64)n << 32) | (DWORD)acc;
        if (!menu) { pn++; *p = ((ULONG64)pn << 32) | (DWORD)acc; }
    }
    return 0;
}
static void vr(int spare) { FILE *f = fopen("vram.txt", "w"); fprintf(f, "%d %d", budget - spare, budget); fclose(f); }
static void check(const char *what, int ok) { printf("  %-4s %-44s dist %.2f detail %.2f props %.2f small %.2f cars %.2f minor %.2f %.2f | off-screen %.4f %.4f\n", ok ? "ok" : "FAIL", what, *lod, *hd, *props, *cull, *cars, minor[0], minor[12], sc[5], sc[0]); fflush(stdout); fails += !ok; }
int main(int c, char **v) {
    int mb = atoi(v[1]), gb = atoi(v[2]), fps = atoi(v[3]), pool = atoi(v[4]), bad = c > 5 && !strcmp(v[5], "bad"), slow = c > 5 && !strcmp(v[5], "slow"), full = c > 5 && !strcmp(v[5], "full"), trial = c > 5 && !strcmp(v[5], "trial"), nodetail = c > 5 && !strcmp(v[5], "nodetail"); char s[16];
    int prof = gb ? gb : mb >= 11000 ? 12 : mb >= 7500 ? 8 : 6; float floor_ = prof == 6 ? .5f : prof == 8 ? .65f : .8f, tightest = prof == 6 ? 50 : prof == 8 ? 75 : 100;
    cap = 1000.f / fps; unit = slow ? 33.333f : cap; budget = mb - 850; vr(2500);
    FILE *f = fopen("card.txt", "w"); fprintf(f, "%d", mb); fclose(f); sprintf(s, "%d", gb); WritePrivateProfileStringA("card", "gb", s, ".\\VIPoolLimit.ini");
    g = (BYTE *)LoadLibraryA("larp-image-test.dll"); if (!g) return 1;
    put(0x96B39, "c5fa108c81e4000200"); put(0x96CBB, "c5fa108c81e4000200"); put(0x14C6D2, bad ? "4c3b058719af08" : "4c3b058719af09"); put(0x5238518, "483b05415ba004");
    put(0x45F476, "c5fa100582edcf09"); put(0x1DA513, "c5fa100531f36606"); put(0x22268C9, "488d0db01a7308c5"); put(0x2226741, "488d0df8879908c5"); put(0x222605A, "c5fa1025e2376204");
    put(0x3E57551, "c5f8100d536b3006"); put(0x3E575E8, "c5fb100dcc6a3006"); put(0x551879A, nodetail ? "c5fa1005ae80ac04" : "c5fa1005ae80ac03");
    put(0x22266BD, "488b0dacfb210548"); put(0x22266D4, "c5fa593de48ec207"); *(volatile float *)(g + 0x9E4F5C0) = 1e-7f; *(volatile LONG64 *)(g + 0x7446270) = 1000000;
    hd = (void *)(g + 0xA15E0AC); props = (void *)(g + 0xA15E0C0); cars = (void *)(g + 0x8FE0850); *hd = *props = 1;
    minor = (void *)(g + 0xA15E0C8); { for (int j = 0; j < 14; j++) minor[j] = 0; }   // filled in later, as in the game
    put(0x3E57645, "c5fc10057b6a3006"); put(0x3E57684, "c5f810055c6a3006"); put(0x3E57591, "c5fb10055f6b3006"); put(0x4F2E3CA, "c5fa108c24900000"); put(0x4F2E3D7, "c5fa108c24980000");
    lod = (void *)(g + 0xA15E200); cull = (void *)(g + 0x684984C); sc = (void *)(g + 0x9F36104); *(volatile float *)(g + 0x6849844) = 1.f / fps;
    volatile ULONG64 *t = (void *)(g + 0x9C3E060), *u = (void *)(g + 0x98D26D8);
    *lod = 0.8f; *cull = 1.25f; *u = 300 * M; *t = pool * M;
    fixed_ = 60; if (!LoadLibraryA("VIPoolLimit.dll")) { puts("dll failed"); return 1; }
    CreateThread(0, 0, game, 0, 0, 0); Sleep(14000);
    check("loading: distance is left alone", *lod == 0.8f);
    if (bad) { check("other build: nothing is touched", *lod == 0.8f && sc[5] == 0); run = 0; return fails; }
    { static const float S[14] = {.3f, .6f, .4f, .4f, .4f, .8f, 1, .7f, .5f, .5f, .4f, .4f, .7f, 1}; memcpy((void *)minor, S, sizeof S); }
    if (full) {                                                            // the 1.6.1 session: a heavy start, then an even 30 with a full card
        vr(10); *u = 2500 * M; fixed_ = 40; Sleep(25000); check("full card, heavy: shortest distance", *lod < floor_ + .001f);
        fixed_ = 10; load = 15; Sleep(110000); check("full card, light: back to VODKA's distance, not past it", fabsf(*lod * *hd - .8f) < .02f);
        run = 0; return fails;
    }
    if (trial) {
        *u = 2500 * M; fixed_ = 25; load = 30; Sleep(25000); float w = *lod; WritePrivateProfileStringA("distance", "test", "1", ".\\VIPoolLimit.ini");
        float want[3] = {55, 25 + 30 * (.30f + .30f * .64f + .12f * .64f + .13f + .10f / 1.25f + .05f), 0};
        { float l = .5f, h = .4f; want[2] = 25 + 30 * (.30f + .30f * h * h + .12f * l * l + .13f * .6f + .10f / 3 + .05f * .7f); }
        Sleep(12000); check("measuring: the console's picture first", *lod == 1 && *hd == 1 && minor[0] == .3f); Sleep(12000); check("then VODKA's own", *lod == .8f && *hd == 1 && *cull == 1.25f);
        Sleep(12000); check("then the shortest", *lod == .5f && *hd < .81f); Sleep(118000); check("done: the distance goes on as before", fabsf(*lod - w) < .01f);
        FILE *f = fopen("VIPoolLimit.log", "r"); char q[400]; int k = 0; while (f && fgets(q, 400, f)) { char *p = strstr(q, "test result:"); float ms; if (p && k < 3 && sscanf(p + 28, "%f", &ms) == 1) { printf("  wanted %.1f, measured %.1f ms\n", want[k], ms); if (fabsf(ms - want[k]) > 1) fails++; k++; } }
        check("three results in the log", k == 3); run = 0; return fails;
    }
    fixed_ = slow ? 16 : 10; load = 15; *u = 2500 * M; Sleep(60000);
    check("light scene: detail grows", *lod * (nodetail ? 1 : *hd) > 0.86f && *lod <= 1.001f);
    if (slow) check("cap out of reach: full picture at 30 instead", *lod == 1 && *hd == 1 && minor[0] == .3f && minor[12] == .7f);
    fixed_ = 40; Sleep(25000);
    check("too heavy: down to the profile's floor", *lod > floor_ - .001f && *lod < floor_ + .035f);
    float w = *lod; *lod = 0.9f; Sleep(300); check("VODKA's write is overridden", *lod == w);
    if (nodetail) check("detail code differs: only distance is used", *hd == 1 && *props == 1 && *cars == 0 && minor[0] == .3f);
    else check("detail, props and cars follow", *hd < .9f && *props < .97f && *cars < -.2f && minor[0] < .25f && minor[12] < .55f && minor[6] == 1 && minor[13] == 1);
    menu = 1; float a = *lod; Sleep(5000); check("menu: holds", *lod == a); menu = 0;
    vr(-60); Sleep(22000); check("memory short: tightest off-screen range", fabsf(sc[5] - (1 + 1 / tightest)) < .0001f && sc[0] > 1);
    sc[5] = 6; Sleep(300); check("the game's own pressure value is kept", sc[5] == 6); sc[5] = 0;
    check("pool limit is never written", *t == pool * M);
    WritePrivateProfileStringA("distance", "auto", "0", ".\\VIPoolLimit.ini"); WritePrivateProfileStringA("offscreen", "auto", "0", ".\\VIPoolLimit.ini"); Sleep(3000);
    check("switched off: everything is given back", *lod == 0.9f && *cull == 1.25f && sc[5] == 0 && sc[0] == 0 && *hd == 1 && *props == 1 && *cars == 0 && minor[0] == .3f && minor[5] == .8f && minor[12] == .7f);
    run = 0; return fails;
}
