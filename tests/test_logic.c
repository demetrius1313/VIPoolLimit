// Tests of the decisions alone. cc -I../src test_logic.c -lm && ./a.out
#include "vram.h"
#include "dyn.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void vram(const Card *c) {
    int b = c->gb * 1000 - 850, tight = b - c->tight + 1, mid = b - c->tight - 10, loose = b - c->loose - 1;
    Trim t = {0};
    for (int i = 0; i < 5; i++) trim_tick(&t, c, tight, b);
    assert(t.level == 0); trim_tick(&t, c, tight, b); assert(t.level == 1);
    for (int i = 0; i < 9; i++) trim_tick(&t, c, tight, b);
    assert(t.level == 1); trim_tick(&t, c, tight, b); assert(t.level == 2);
    for (int i = 0; i < 500; i++) trim_tick(&t, c, tight, b);
    assert(t.level == 3);
    for (int i = 0; i < 500; i++) trim_tick(&t, c, mid, b);
    assert(t.level == 3);                                   // between the two: holds
    for (int i = 0; i < 500; i++) trim_tick(&t, c, loose, b);
    assert(t.level == 0); trim_tick(&t, c, 0, 0); assert(t.level == 0);
    for (int i = 1; i < LEVELS; i++) {                      // every level trims at least as much as the one before
        assert(!c->prop[i - 1] || (c->prop[i] && c->prop[i] <= c->prop[i - 1]));
        assert(!c->hd[i - 1] || (c->hd[i] && c->hd[i] <= c->hd[i - 1]));
    }
    assert(c->loose > c->tight && c->rise >= c->tight);     // a longer distance cannot start the trimming by itself
}
// ms = fixed + load * f(distance, small objects), never under the cap
static float scene(float cap, float fixed, float load, int i) {
    float l = dyn_lod(i), ms = fixed + load * (0.35f + 0.45f * l * l + 0.2f / dyn_cull(i)) + (rand() % 100 - 50) * 0.0004f * cap;
    return ms < cap ? cap : ms;
}
static void drive(const Card *c, int fps, int start) {      // 200 drives of 20 minutes through changing scenes
    float cap = 1000.f / fps, k = cap / 33.33f; double a = 0, b = 0, dist = 0, ch = 0; int n = 0, worst = c->min <= 50 ? DYN_LAST : dyn_from_lod(c->min / 100.f);
    for (int seed = 1; seed <= 200; seed++) {
        srand(seed); Dyn d; dyn_init(&d, start, 0, worst, cap); float fx = 0, ld = 0; int prev = d.i;
        for (int s = 0; s < 1200; s++) {
            if (s % 60 == 0) { fx = (8 + rand() % 9) * k; ld = (12 + rand() % 26) * k; }
            float h = rand() % 60 == 0 ? 6 * k : 0, f = scene(cap, fx, ld, start) + h, m = scene(cap, fx, ld, d.i) + h;
            a += f > cap * 1.035f; b += m > cap * 1.035f; dist += dyn_lod(d.i); n++;
            int now = dyn_tick(&d, m, 5000, c->rise, 0); ch += now != prev; prev = now;
        }
    }
    printf("%2d GB, %d fps: late seconds %.1f %% at a fixed %.0f %%, %.1f %% with the mod; mean distance %.0f %%, %.1f changes a minute\n", c->gb, fps, 100 * a / n, dyn_lod(start) * 100, 100 * b / n, 100 * dist / n, ch / n * 60);
    assert(b < a && ch / n * 60 < 8);
}
int main(void) {
    for (int i = 0; i < 3; i++) vram(&CARDS[i]);
    assert(card_for(0, 5994)->gb == 6 && card_for(0, 8188)->gb == 8 && card_for(0, 10240)->gb == 8 && card_for(0, 12282)->gb == 12 && card_for(0, 24564)->gb == 12);
    assert(card_for(8, 5994)->gb == 8 && card_for(16, 0)->gb == 12 && card_for(6, 12282)->gb == 6);
    assert(dyn_lod(0) == 1 && dyn_cull(0) == 1 && dyn_from_lod(.6f) == 16 && dyn_from_lod(1) == 0 && dyn_from_lod(1.5f) == -10 && dyn_from_lod(1.25f) == -5 && dyn_from_lod(.1f) == 20);
    assert(fabsf(dyn_lod(-10) - 1.5f) < 1e-5 && dyn_cull(-3) == 1 && fabsf(dyn_lod(22) - .5f) < 1e-5);
    for (int i = -9; i <= DYN_LAST; i++) assert(dyn_lod(i) <= dyn_lod(i - 1) && dyn_cull(i) >= dyn_cull(i - 1));
    float t = 1000 / 30.f; Dyn d;
    dyn_init(&d, 16, 0, DYN_LAST, t); for (int s = 0; s < 600; s++) dyn_tick(&d, t, 200, 300, 0); assert(d.i == 16);   // not enough memory to grow
    dyn_init(&d, 16, 0, DYN_LAST, t); d.i = 22; for (int s = 0; s < 600; s++) dyn_tick(&d, t, 120, 300, 0); assert(d.i == 16);   // but enough to come back
    d.i = 4; for (int s = 0; s < 300; s++) dyn_tick(&d, t, -50, 300, 1); assert(d.i == 16);                             // short memory gives it back
    for (int s = 0; s < 60; s++) dyn_tick(&d, 60, 900, 300, 0); assert(d.i == 22);
    for (int s = 0; s < 60; s++) dyn_tick(&d, 400, 900, 300, 0); assert(d.i == 22);                                     // loading: nothing moves
    dyn_init(&d, -5, -10, 12, t); for (int s = 0; s < 3000; s++) dyn_tick(&d, t, 9000, 300, 0); assert(d.i == -10);
    for (int s = 0; s < 300; s++) dyn_tick(&d, 60, 9000, 300, 0); assert(d.i == 12);
    drive(&CARDS[0], 30, 16); drive(&CARDS[1], 30, 10); drive(&CARDS[1], 60, 10); drive(&CARDS[2], 60, 0);
    puts("logic ok"); return 0;
}
