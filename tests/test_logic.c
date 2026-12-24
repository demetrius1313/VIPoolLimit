// Tests of the decisions alone. cc -I../src test_logic.c -lm && ./a.out
#include "vram.h"
#include "dyn.h"
#include "trial.h"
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
// ms = fixed + load * f(what the mod sets), never under the cap. Most of the load is detailed models and cars.
static float scene(float cap, float fixed, float load, Look l) {
    float hd = l.dist * l.detail, ms = fixed + load * (0.30f + 0.30f * hd * hd + 0.12f * l.dist * l.dist + 0.13f * (1 + l.cars) + 0.10f / l.small + 0.05f * l.minor * l.minor) + (rand() % 100 - 50) * 0.0004f * cap;
    return ms < cap ? cap : ms;
}
static Look plain(float d) { Look l = {d, 1, 1, 1 / d, 0, 1}; return l; }    // what VODKA's own setting does
static void drive(const Card *c, int fps, float vodka) {                  // 200 drives of 20 minutes through changing scenes
    float cap = 1000.f / fps, k = cap / 33.33f; double a = 0, b = 0, dist = 0, hd = 0, ch = 0; int n = 0;
    for (int seed = 1; seed <= 200; seed++) {
        srand(seed); Dyn d; dyn_init(&d, vodka, 0, step_min(c->min / 100.f), cap, cap, 0); float fx = 0, ld = 0; int prev = d.i;
        for (int s = 0; s < 2400; s++) {
            if (s % 120 == 0) { fx = (8 + rand() % 9) * k; ld = (12 + rand() % 26) * k; }
            float h = rand() % 120 == 0 ? 6 * k : 0, f = scene(cap, fx, ld, plain(vodka)) + h, m = scene(cap, fx, ld, look_at(d.i)) + h;
            a += f > cap * 1.035f; b += m > cap * 1.035f; dist += look_at(d.i).dist; hd += look_at(d.i).dist * look_at(d.i).detail; n++;
            int now = dyn_tick(&d, m, 5000, c->rise, 0); ch += now != prev; prev = now;
        }
    }
    printf("%2d GB, %d fps, VODKA at %.0f %%: late %.1f %% of the time without, %.1f %% with the mod; mean distance %.0f %%, detailed models %.0f %%; %.1f changes a minute\n",
           c->gb, fps, vodka * 100, 100 * a / n, 100 * b / n, 100 * dist / n, 100 * hd / n, ch / n * 120);
    assert(b < a && dist / n > vodka - 0.12 && ch / n * 120 < 9);
}
int main(void) {
    for (int i = 0; i < 3; i++) vram(&CARDS[i]);
    assert(card_for(0, 5994)->gb == 6 && card_for(0, 8188)->gb == 8 && card_for(0, 10240)->gb == 8 && card_for(0, 12282)->gb == 12 && card_for(0, 24564)->gb == 12);
    assert(card_for(8, 5994)->gb == 8 && card_for(16, 0)->gb == 12 && card_for(6, 12282)->gb == 6);
    Look z = look_at(0); assert(z.dist == 1 && z.detail == 1 && z.props == 1 && z.small == 1 && z.cars == 0 && z.minor == 1);
    for (int i = -9; i <= DYN_LAST; i++) {                                 // every step gives up something and nothing comes back
        Look p = look_at(i - 1), l = look_at(i); float e = 1e-5f;
        assert(l.dist <= p.dist + e && l.dist * l.detail <= p.dist * p.detail + e && l.dist * l.props <= p.dist * p.props + e && l.small >= p.small - e && l.cars <= p.cars + e && l.minor <= p.minor + e);
        assert(l.dist >= 0.5f - e && l.dist * l.detail >= 0.4f - e && l.dist * l.props >= 0.37f && l.small <= 3.01f && l.cars >= -0.41f && l.minor >= 0.69f);
    }
    assert(look_at(-10).dist > 1.499f && step_like(1) == 0 && step_like(1.5f) == -10 && step_like(.6f) == 10 && step_like(.3f) == 20);
    assert(step_max(1) == 0 && step_max(1.5f) == -10 && step_min(.5f) == DYN_LAST && look_at(step_min(.6f)).dist >= .599f && look_at(step_min(.7f)).dist >= .699f && step_min(1) == 6);
    float t = 1000 / 30.f; Dyn d;
    dyn_init(&d, .6f, 0, DYN_LAST, t, t, 1); assert(d.i == 10 && d.floor == 16);
    for (int s = 0; s < 1200; s++) dyn_tick(&d, t, 200, 300, 0); assert(d.i == 10);      // not enough memory to grow
    d.i = 22; for (int s = 0; s < 1200; s++) dyn_tick(&d, t, 120, 300, 0); assert(d.i == 10);   // but enough to come back
    // As in the 1.6.1 session: an even 30 fps, 10 MB left. The distance must come back to VODKA's, not past it.
    d.i = 22; for (int s = 0; s < 1200; s++) dyn_tick(&d, t, 10, 450, 1); assert(d.i == 10);
    d.i = 18; for (int s = 0; s < 1200; s++) dyn_tick(&d, t, -20, 450, 1); assert(d.i == 18);   // a little over the budget: holds
    d.i = 4; for (int s = 0; s < 1200; s++) dyn_tick(&d, t, -80, 300, 1); assert(d.i == 16);    // short memory gives it back, to VODKA's distance
    // As in the first 1.6 session: a rise fails at step 7, a dense district takes it to 22, then the road is clear.
    dyn_init(&d, .6f, 0, DYN_LAST, t, t, 1); d.i = 7; d.since_up = 4; dyn_tick(&d, 36, 900, 450, 0); for (int s = 0; s < 40; s++) dyn_tick(&d, 36, 900, 450, 0); assert(d.i == 22 && d.wait >= 40 && d.failed == 7);
    { int s = 0; for (; d.i > 10 && s < 400; s++) dyn_tick(&d, s % 24 == 23 ? 36 : t, 200, 450, 0); printf("back from the shortest distance to VODKA's: %.0f s\n", s / 2.); assert(d.i == 10 && s < 200); }
    // Several failures in a heavy place, then the road is clear: no more than 20 s a step on the way back to VODKA's distance.
    dyn_init(&d, .6f, 0, DYN_LAST, t, t, 1); d.i = 22; d.failed = 20; d.wait = 320; { int s = 0; for (; d.i > 10 && s < 9999; s++) dyn_tick(&d, t, 10, 450, 0); printf("the same after repeated failures: %.0f s\n", s / 2.); assert(s < 300); }
    d.wait = 20; { int s = 0; for (d.i = 0; s < 120 && scene(t, 14, 32, look_at(d.i)) > t * 1.025f; s++) dyn_tick(&d, scene(t, 14, 32, look_at(d.i)), 900, 300, 0); printf("into a dense district at full distance: on time after %.1f s, step %d\n", s / 2., d.i); assert(s < 24); }
    for (int s = 0; s < 120; s++) dyn_tick(&d, 60, 900, 300, 0); assert(d.i == 22);
    for (int s = 0; s < 120; s++) dyn_tick(&d, 400, 900, 300, 0); assert(d.i == 22);     // loading: nothing moves
    dyn_init(&d, 1.25f, -10, 12, t, t, 1); assert(d.i == -5); for (int s = 0; s < 6000; s++) dyn_tick(&d, t, 9000, 300, 0); assert(d.i == -10);
    for (int s = 0; s < 600; s++) dyn_tick(&d, 60, 9000, 300, 0); assert(d.i == 12);
    // Less important objects: shorter than the console's when late, never past Series X when there is time to spare.
    static const float S[14] = {.3f, .6f, .4f, .4f, .4f, .8f, 1, .7f, .5f, .5f, .4f, .4f, .7f, 1};
    for (int j = 0; j < 14; j++) {
        assert(minor_at(j, S[j], 1) == S[j] && minor_at(j, S[j], 2) <= MINOR_X[j] + 1e-6f && minor_at(j, S[j], 2) >= S[j]);
        assert(j % 7 == 6 ? minor_at(j, S[j], .7f) == S[j] : minor_at(j, S[j], .7f) < S[j]); assert(minor_at(j, MINOR_X[j], 2) == MINOR_X[j]);
    }
    // A cap out of reach. RTX 4070 Super log: cap 120, 36 fps.
    float c120 = 1000 / 120.f;
    assert(goal_first(c120, 27.8f) > 33 && fabsf(goal_first(c120, 25.4f) - 25) < .01f && fabsf(goal_first(c120, 17) - 16.667f) < .01f && goal_first(c120, 9) == c120);
    assert(goal_first(t, 45) == t && fabsf(goal_first(1000 / 60.f, 19) - 16.667f) < .01f && fabsf(goal_first(1000 / 60.f, 22) - 25) < .01f && goal_first(1000 / 24.f, 60) == 1000 / 24.f);
    dyn_init(&d, .9f, 0, step_min(.8f), c120, 27.8f, 1); assert(d.i > 0 && d.target > 33);
    for (int s = 0; s < 1200; s++) dyn_tick(&d, 28, 3000, 700, 0); assert(d.i == 0 && d.target > 33);              // picture back to the console's, 30 held
    for (int s = 0; s < 119; s++) dyn_tick(&d, 20, 3000, 700, 0); assert(d.target > 33);
    for (int s = 0; s < 3; s++) dyn_tick(&d, 20, 3000, 700, 0); assert(fabsf(d.target - 25) < .01f);                // a minute with plenty of time: try 40
    { int s = 0; for (; s < 400 && d.target < 33; s++) dyn_tick(&d, 28, 3000, 700, 0); assert(s > 40 && s < 80 && d.retry == 240); }   // it fails: back to 30, next try later
    for (int s = 0; s < 1200; s++) dyn_tick(&d, 28, 3000, 700, 0); assert(d.i == 0);
    for (int s = 0; s < 239; s++) dyn_tick(&d, 20, 3000, 700, 0); assert(d.target > 33);
    dyn_init(&d, .9f, 0, DYN_LAST, c120, 27.8f, 0); for (int s = 0; s < 1200; s++) dyn_tick(&d, 28, 3000, 700, 0); assert(d.i == DYN_LAST && d.target == c120);   // asked for in the ini: kept
    dyn_init(&d, .6f, 0, DYN_LAST, t, 40, 1); for (int s = 0; s < 1200; s++) dyn_tick(&d, 40, 900, 300, 0); assert(d.target == t && d.i == DYN_LAST);       // 30 is the least
    // The measurement: finds a known cost in spite of noise, a slow drift and hitches.
    { Trial r; trial_start(&r); int end = 0, s = 0; srand(7);
      for (; end != 2 && s < 9999; s++) { static const float cost[3] = {44, 40, 37}; int k = trial_kind(&r); end = trial_tick(&r, cost[k] + s * 0.02f + (rand() % 100 - 50) * 0.04f + (r.t < 4 ? 20 : 0), t, 100 * k); }
      Cost a = trial_cost(&r, 0), b = trial_cost(&r, 1), c = trial_cost(&r, 2); assert(s == T_STAGES * (T_SETTLE + T_MEASURE) && !r.on);
      printf("measured %.1f and %.1f ms instead of 4 and 3\n", a.ms - b.ms, b.ms - c.ms); assert(fabsf(a.ms - b.ms - 4) < .6f && fabsf(b.ms - c.ms - 3) < .6f && fabsf(b.left - 100) < .1f && a.held == 0); }
    drive(&CARDS[0], 30, .6f); drive(&CARDS[1], 30, .75f); drive(&CARDS[1], 60, .75f); drive(&CARDS[2], 60, 1);
    puts("logic ok"); return 0;
}
