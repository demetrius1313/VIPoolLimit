// A fake game that runs the real DLL (built with -DFAKE_VRAM): its frame time depends on the distance the mod sets.
// fake_game <card MB> <gb in the ini> <fps cap> <pool limit MB> [bad]
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define M (1048576ull)
static BYTE *g; static volatile float *lod, *cull, *sc; static volatile LONG run = 1, menu = 0; static volatile float fixed_ = 10, load = 15; static float cap = 33.333f; static int budget, fails;
static void put(DWORD r, const char *h) { for (; *h; h += 2) { unsigned x; sscanf(h, "%2x", &x); g[r++] = x; } }
static DWORD WINAPI game(LPVOID u) {
    volatile ULONG64 *c = (void *)(g + 0xA958380), *p = (void *)(g + 0xABBEF40); double acc = 0; DWORD n = 1, pn = 1; (void)u;
    while (run) {
        float l = *lod, k = *cull, t = menu ? cap : (fixed_ + load * (0.35f + 0.45f * l * l + 0.2f / (k > 0 ? k : 1))) * cap / 33.333f;
        if (t < cap) t = cap;
        Sleep(3); acc += t; n++; *c = ((ULONG64)n << 32) | (DWORD)acc;
        if (!menu) { pn++; *p = ((ULONG64)pn << 32) | (DWORD)acc; }
    }
    return 0;
}
static void vr(int spare) { FILE *f = fopen("vram.txt", "w"); fprintf(f, "%d %d", budget - spare, budget); fclose(f); }
static void check(const char *what, int ok) { printf("  %-4s %-46s distance %.2f, small %.2f, props %.4f, hd %.4f\n", ok ? "ok" : "FAIL", what, *lod, *cull, sc[5], sc[0]); fflush(stdout); fails += !ok; }
int main(int c, char **v) {
    int mb = atoi(v[1]), gb = atoi(v[2]), fps = atoi(v[3]), pool = atoi(v[4]), bad = c > 5; char s[16];
    int prof = gb ? gb : mb >= 11000 ? 12 : mb >= 7500 ? 8 : 6; float floor_ = prof == 6 ? .5f : prof == 8 ? .6f : .7f, tightest = prof == 6 ? 50 : prof == 8 ? 75 : 100;
    cap = 1000.f / fps; budget = mb - 850; vr(2500);
    FILE *f = fopen("card.txt", "w"); fprintf(f, "%d", mb); fclose(f); sprintf(s, "%d", gb); WritePrivateProfileStringA("card", "gb", s, ".\\VIPoolLimit.ini");
    g = (BYTE *)LoadLibraryA("larp-image-test.dll"); if (!g) return 1;
    put(0x96B39, "c5fa108c81e4000200"); put(0x96CBB, "c5fa108c81e4000200"); put(0x14C6D2, bad ? "4c3b058719af08" : "4c3b058719af09"); put(0x5238518, "483b05415ba004");
    put(0x45F476, "c5fa100582edcf09"); put(0x1DA513, "c5fa100531f36606"); put(0x22268C9, "488d0db01a7308c5"); put(0x2226741, "488d0df8879908c5"); put(0x222605A, "c5fa1025e2376204");
    lod = (void *)(g + 0xA15E200); cull = (void *)(g + 0x684984C); sc = (void *)(g + 0x9F36104); *(volatile float *)(g + 0x6849844) = 1.f / fps;
    volatile ULONG64 *t = (void *)(g + 0x9C3E060), *u = (void *)(g + 0x98D26D8);
    *lod = 0.8f; *cull = 1.25f; *u = 300 * M; *t = pool * M;
    fixed_ = 60; if (!LoadLibraryA("VIPoolLimit.dll")) { puts("dll failed"); return 1; }
    CreateThread(0, 0, game, 0, 0, 0); Sleep(14000);
    check("loading: distance is left alone", *lod == 0.8f);
    if (bad) { check("other build: nothing is touched", *lod == 0.8f && sc[5] == 0); run = 0; return fails; }
    fixed_ = 10; load = 15; *u = 2500 * M; Sleep(60000);
    check("light scene: distance grows", *lod > 0.86f && *lod <= 1.001f);
    fixed_ = 40; Sleep(25000);
    check("too heavy: down to the profile's floor", fabsf(*lod - floor_) < .001f);
    *lod = 0.9f; Sleep(300); check("VODKA's write is overridden", fabsf(*lod - floor_) < .001f);
    menu = 1; float a = *lod; Sleep(5000); check("menu: holds", *lod == a); menu = 0;
    vr(-60); Sleep(22000); check("memory short: tightest off-screen range", fabsf(sc[5] - (1 + 1 / tightest)) < .0001f && sc[0] > 1);
    sc[5] = 6; Sleep(300); check("the game's own pressure value is kept", sc[5] == 6); sc[5] = 0;
    check("pool limit is never written", *t == pool * M);
    WritePrivateProfileStringA("distance", "auto", "0", ".\\VIPoolLimit.ini"); WritePrivateProfileStringA("offscreen", "auto", "0", ".\\VIPoolLimit.ini"); Sleep(3000);
    check("switched off: everything is given back", *lod == 0.9f && *cull == 1.25f && sc[5] == 0 && sc[0] == 0);
    run = 0; return fails;
}
