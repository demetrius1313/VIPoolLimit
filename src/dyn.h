// Chooses draw distance and detail from the frame time. Pure code, tested with simulated scenes.
#pragma once
// What the mod sets at one step. All are the console's own at step 0.
typedef struct {
    float dist;     // distance of everything: objects, buildings, skyline
    float detail;   // on top of it, distance at which detailed models give way to their simple versions
    float props;    // on top of it, distance of single props, which have no simple version and just disappear
    float small;    // size under which small objects are dropped
    float cars;     // detail distance of vehicles, 0 = the console's, -0.3 = 30 % shorter
} Look;
// The order of giving things up, from what is hardest to notice:
//  1..6   detailed models, car detail and tiny objects far away; nothing big disappears
//  7..14  the distance itself down to 68 %, single props a little more
//  15..20 the distance down to 50 %
//  21..22 only more small objects
#define DYN_LAST 22
static Look look_at(int i) {
    Look l = {1, 1, 1, 1, 0};
    if (i < 0) { l.dist = 1 - 0.05f * i; return l; }                     // past the console's, down to -10 = 150 %
    int a = i < 6 ? i : 6, b = i < 6 ? 0 : i < 14 ? i - 6 : 8, c = i < 14 ? 0 : i < 20 ? i - 14 : 6, d = i > 20 ? i - 20 : 0;
    l.dist = 1 - 0.04f * b - 0.03f * c;
    l.detail = 1 - 0.05f * a + 0.1f / 6 * c;
    l.props = 1 - 0.02f * b - 0.015f * c;
    l.small = 1 + 0.1f * a + 0.05f * b + 0.1f * c + 0.2f * d;
    l.cars = -0.05f * a - 0.1f / 6 * c;
    return l;
}
// The step that costs about as much as a plain distance setting of VODKA (F10) does.
static int step_like(float dist) {
    if (dist > 1) { int n = (int)((dist - 1) * 20 + 0.5f); return n > 10 ? -10 : -n; }
    int best = 0; float off = 9;
    for (int i = 0; i <= 20; i++) { Look l = look_at(i); float e = l.dist * l.detail - dist; if (e < 0) e = -e; if (e < off) { off = e; best = i; } }
    return best;
}
static int step_max(float dist) { int i = -10; while (i < 20 && look_at(i).dist > dist + 0.001f) i++; return i; }        // best allowed
static int step_min(float dist) { int i = DYN_LAST; while (i > 0 && look_at(i).dist < dist - 0.001f) i--; return i; }      // worst allowed

typedef struct {
    int i, best, worst;     // step in force and the limits from the ini
    float target, last;     // frame time to hold, that of the half second before, ms
    int start, floor;       // the step taken over from VODKA; how far short memory alone may go
    int slow, good, rest;   // half seconds in a row slow / on time; half seconds to let a change act
    int falling;            // half seconds left in which one slow one is enough: a drop is under way
    int wait, since_up, mem; // half seconds on time wanted before a rise, since the last rise, short of memory
} Dyn;
static void dyn_init(Dyn *d, float vodka, int best, int worst, float target) {
    d->best = best; d->worst = worst; d->target = d->last = target;
    int s = step_like(vodka), f = step_min(vodka < 0.5f ? 0.5f : vodka);
    d->start = d->i = s < best ? best : s > worst ? worst : s;
    d->floor = f < d->start ? d->start : f > worst ? worst : f;
    d->slow = d->good = d->rest = d->mem = d->falling = 0; d->wait = 20; d->since_up = 1000;
}
static void dyn_down(Dyn *d, int n) {
    d->i = d->i + n > d->worst ? d->worst : d->i + n;
    if (d->since_up < 30) d->wait = d->wait >= 160 ? 320 : d->wait * 2;   // the last rise was too much: be slower to try again
    d->since_up = 1000; d->slow = d->good = 0; d->rest = 3; d->falling = 16;
}
// Twice a second. ms: average frame time of that half second. spare: card memory left, MB. rise: memory needed to go
// past the starting step; back up to it, a third will do. mem_last: models out of view are trimmed as far as they go.
static int dyn_tick(Dyn *d, float ms, int spare, int rise, int mem_last) {
    if (ms <= 0 || ms > 150) return d->i;                     // loading or stopped
    float low = ms < d->last ? ms : d->last; d->last = ms;    // a lone hitch does not size the step
    if (d->since_up < 1000 && ++d->since_up == 30) { d->wait -= d->wait / 4; if (d->wait < 20) d->wait = 20; d->since_up = 1000; }
    d->mem = spare < 0 && mem_last ? d->mem + 1 : 0;
    if (d->falling > 0) d->falling--;
    if (d->rest > 0) { d->rest--; return d->i; }
    if (low > d->target * 1.025f) {
        d->good = d->good > 6 ? d->good - 6 : 0;              // real play has a hitch now and then: it sets the count back
        int n = (int)((low / d->target - 1) * 30);            // the further off, the bigger the step: 40 ms is 5
        if (++d->slow >= (d->falling ? 1 : 2) && d->i < d->worst) dyn_down(d, n < 1 ? 1 : n > 8 ? 8 : n);
    } else {
        d->slow = 0; if (ms < d->target * 1.015f) d->good++; else if (d->good > 0) d->good -= ms > d->target * 1.025f ? 3 : 1;
        if (d->good < 0) d->good = 0;
        if (d->mem >= 10 && d->i < d->floor) { dyn_down(d, 1); d->mem = 0; d->rest = 8; d->falling = 0; }
        else if (!d->falling && d->good >= d->wait && spare >= (d->i > d->start ? rise / 3 : rise) && d->i > d->best) { d->i--; d->good = 0; d->since_up = 0; }
    }
    return d->i;
}
