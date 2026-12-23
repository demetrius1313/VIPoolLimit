// Chooses the draw distance from the frame time. Pure code, tested with a simulated scene.
#pragma once
// One step first drops small far objects, the next one shortens the distance by 5 %.
// 0 = the console's own distance (100 %), 20 = 50 %, 21..22 = only more small objects dropped, -10 = 150 %.
#define DYN_LAST 22
static float dyn_lod(int i)  { if (i < 0) return 1.0f - 0.05f * i; int n = i > 20 ? 10 : i / 2; return 1.0f - 0.05f * n; }
static float dyn_cull(int i) { if (i < 0) return 1; int n = i > 20 ? 10 : (i + 1) / 2; return i == 21 ? 2.5f : i >= 22 ? 3.0f : 1.0f / (1.0f - 0.05f * n); }
static int dyn_from_lod(float lod) { int n = (int)((1.0f - lod) * 20 + (lod > 1 ? -0.5f : 0.5f)); return n < -10 ? -10 : n < 0 ? n : n > 10 ? 20 : n * 2; }

typedef struct {
    int i, best, worst;     // step in force and the limits from the ini
    float target, last;     // frame time to hold, that of the second before, ms
    int start;              // the step taken over from VODKA: short memory alone never goes below it
    int slow, good, rest;   // seconds in a row slow / on time; seconds to let a change act
    int falling;            // seconds left in which one slow second is enough: a drop is under way
    int wait, since_up, mem; // seconds on time wanted before a rise; seconds since the last rise; seconds short of memory
} Dyn;
static void dyn_init(Dyn *d, int start, int best, int worst, float target) {
    d->best = best; d->worst = worst; d->target = target;
    d->i = d->start = start < best ? best : start > worst ? worst : start; d->last = target;
    d->slow = d->good = d->rest = d->mem = d->falling = 0; d->wait = 10; d->since_up = 1000;
}
static void dyn_down(Dyn *d, int n) {
    d->i = d->i + n > d->worst ? d->worst : d->i + n;
    if (d->since_up < 15) d->wait = d->wait >= 80 ? 160 : d->wait * 2;   // the last rise was too much: be slower to try again
    d->since_up = 1000; d->slow = d->good = 0; d->rest = 2; d->falling = 8;
}
// Once a second. ms: average frame time of that second. spare: card memory left, MB. mem_last: models out of view
// are already trimmed as far as they go. rise: memory needed to go past the starting distance; back up to it, a third will do.
static int dyn_tick(Dyn *d, float ms, int spare, int rise, int mem_last) {
    if (ms <= 0 || ms > 150) return d->i;                     // loading or stopped
    float low = ms < d->last ? ms : d->last; d->last = ms;    // a lone hitch does not size the step
    if (d->since_up < 1000 && ++d->since_up == 15) { d->wait -= d->wait / 4; if (d->wait < 10) d->wait = 10; d->since_up = 1000; }
    d->mem = spare < 0 && mem_last ? d->mem + 1 : 0;
    if (d->falling > 0) d->falling--;
    if (d->rest > 0) { d->rest--; return d->i; }
    if (ms > d->target * 1.025f) {
        d->good = 0;
        int n = (int)((low / d->target - 1) * 30);             // the further off, the bigger the step: 40 ms is 5
        if (++d->slow >= (d->falling ? 1 : 2) && d->i < d->worst) dyn_down(d, n < 1 ? 1 : n > 8 ? 8 : n);
    } else {
        d->slow = 0; if (ms < d->target * 1.015f) d->good++; else d->good = 0;
        if (d->mem >= 5 && d->i < d->start) { dyn_down(d, 1); d->mem = 0; d->rest = 5; }
        else if (!d->falling && d->good >= d->wait && spare >= (d->i > d->start ? rise / 3 : rise) && d->i > d->best) { d->i--; d->good = 0; d->since_up = 0; }
    }
    return d->i;
}
