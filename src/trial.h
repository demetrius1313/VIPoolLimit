// Measures in play what the distance costs: the console's picture, VODKA's setting and the shortest the mod may use,
// in turn at the same place. Pure code, no Windows calls.
#pragma once
#include <string.h>
enum { T_CONSOLE, T_VODKA, T_SHORT, T_KINDS };
#define T_STAGES 12
#define T_SETTLE 12              // half seconds left out after each change, while models load
#define T_MEASURE 12             // half seconds measured
// Forth and back, so that a slow drift (time of day, heat) hits all three alike.
static const int T_ORDER[T_STAGES] = {T_CONSOLE, T_VODKA, T_SHORT, T_SHORT, T_VODKA, T_CONSOLE, T_CONSOLE, T_VODKA, T_SHORT, T_SHORT, T_VODKA, T_CONSOLE};
typedef struct {
    int on, stage, t;
    float sum[T_STAGES], left[T_STAGES]; int n[T_STAGES], held[T_STAGES];
} Trial;
static void trial_start(Trial *r) { memset(r, 0, sizeof *r); r->on = 1; }
static int trial_kind(const Trial *r) { return T_ORDER[r->stage]; }
// Every half second of play. ms: average frame time. spare: card memory left, MB. Returns 1 when a stage ends, 2 when all have.
static int trial_tick(Trial *r, float ms, float target, int spare) {
    if (!r->on) return 0;
    if (++r->t > T_SETTLE && ms > 0 && ms < 400) { int s = r->stage; r->sum[s] += ms; r->left[s] += spare; r->n[s]++; r->held[s] += ms < target * 1.02f; }
    if (r->t < T_SETTLE + T_MEASURE) return 0;
    r->t = 0;
    if (++r->stage < T_STAGES) return 1;
    r->on = 0; return 2;
}
typedef struct { float ms, left, spread; int held; } Cost;    // spread: between the stages of one kind; held: percent of time at the cap
static Cost trial_cost(const Trial *r, int kind) {
    Cost c = {0}; int n = 0, h = 0; float lo = 1e9f, hi = 0;
    for (int s = 0; s < T_STAGES; s++) if (T_ORDER[s] == kind && r->n[s]) {
        float m = r->sum[s] / r->n[s]; if (m < lo) lo = m; if (m > hi) hi = m;
        c.ms += r->sum[s]; c.left += r->left[s]; n += r->n[s]; h += r->held[s];
    }
    if (n) { c.ms /= n; c.left /= n; c.held = 100 * h / n; c.spread = hi - lo; }
    return c;
}
