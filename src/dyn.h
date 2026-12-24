// Chooses draw distance and detail from the frame time. Pure code, tested with simulated scenes.
#pragma once
// What the mod sets at one step. All are the console's own at step 0.
typedef struct {
    float dist;     // distance of everything: objects, buildings, skyline
    float detail;   // on top of it, distance at which detailed models give way to their simple versions
    float props;    // on top of it, distance of single props, which have no simple version and just disappear
    float small;    // size under which small objects are dropped
    float cars;     // detail distance of vehicles, 0 = the console's, -0.3 = 30 % shorter
    float minor;    // on top of dist, distance of objects the game's designers marked as less important
} Look;
// The order of giving things up, from what is hardest to notice:
//  1..6   less important objects, detailed models, car detail and tiny objects far away; nothing big disappears
//  7..14  the distance itself down to 68 %, single props a little more
//  15..20 the distance down to 50 %
//  21..22 only more small objects
#define DYN_LAST 22
static Look look_at(int i) {
    Look l = {1, 1, 1, 1, 0, 1};
    if (i < 0) { l.dist = 1 - 0.05f * i; l.minor = 1 - 0.1f * i; return l; }                     // past the console's, down to -10 = 150 %
    int a = i < 6 ? i : 6, b = i < 6 ? 0 : i < 14 ? i - 6 : 8, c = i < 14 ? 0 : i < 20 ? i - 14 : 6, d = i > 20 ? i - 20 : 0;
    l.dist = 1 - 0.04f * b - 0.03f * c;
    l.detail = 1 - 0.05f * a + 0.1f / 6 * c;
    l.props = 1 - 0.02f * b - 0.015f * c;
    l.small = 1 + 0.1f * a + 0.05f * b + 0.1f * c + 0.2f * d;
    l.cars = -0.05f * a - 0.1f / 6 * c;
    l.minor = 1 - 0.05f * a;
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

// Less important objects have distance factors of their own in the game, two rows of seven, one factor per level of detail.
// Those of Series X are higher than those of Series S. Growing past the console's distance stops at them.
static const float MINOR_X[14] = {0.5f, 0.8f, 0.8f, 0.8f, 0.8f, 0.9f, 1, 0.8f, 0.6f, 0.5f, 0.5f, 0.85f, 0.8f, 1};
static float minor_at(int j, float base, float k) {
    if (j % 7 == 6) return base;                              // the farthest level, the skyline, stays
    float v = base * k, top = base > MINOR_X[j] ? base : MINOR_X[j];
    return v > top ? top : v;
}
// Frame rates worth holding when the cap set in VODKA is out of reach: an even 40 or 30 beats a distance cut for nothing.
static float goal_below(float ms) { return ms < 1000 / 60.1f ? 1000 / 60.f : ms < 1000 / 40.1f ? 1000 / 40.f : 1000 / 30.f; }
static float goal_above(float ms, float cap) { float g = ms > 1000 / 39.9f ? 1000 / 40.f : ms > 1000 / 59.9f ? 1000 / 60.f : cap; return g < cap ? cap : g; }
// cap: frame time of the cap. ms: average of the first seconds of play.
static float goal_first(float cap, float ms) {
    if (cap > 1000 / 30.1f || ms <= cap * 1.25f) return cap;
    float g = goal_below(cap); while (g < 33 && ms > g * 1.05f) g = goal_below(g);
    return g;
}

typedef struct {
    int i, best, worst;     // step in force and the limits from the ini
    float target, last;     // frame time to hold, that of the half second before, ms
    int start, floor;       // the step taken over from VODKA; how far short memory alone may go
    int slow, good, rest;   // half seconds in a row slow / on time; half seconds to let a change act
    int falling;            // half seconds left in which one slow one is enough: a drop is under way
    float cap;              // frame time of the cap: the target never gets shorter
    int stuck, easy, retry; // half seconds late with nothing left to give up; with time for a higher frame rate; needed to try it
    int failed;             // the step a rise last failed at: near it be slow, far below it come back fast
    int wait, since_up, mem; // half seconds on time wanted before a rise, since the last rise, short of memory
} Dyn;
// auto_goal: the target may move away from the cap when it is out of reach.
static void dyn_init(Dyn *d, float vodka, int best, int worst, float cap, float ms, int auto_goal) {
    d->best = best; d->worst = worst; d->cap = cap; d->target = d->last = auto_goal ? goal_first(cap, ms) : cap;
    d->stuck = d->easy = 0; d->retry = auto_goal ? 120 : 0;
    int s = step_like(vodka), f = step_min(vodka < 0.5f ? 0.5f : vodka);
    d->start = d->i = s < best ? best : s > worst ? worst : s;
    d->floor = f < d->start ? d->start : f > worst ? worst : f;
    d->slow = d->good = d->rest = d->mem = d->falling = 0; d->wait = 20; d->since_up = 1000; d->failed = -99;
}
static void dyn_down(Dyn *d, int n) {
    if (d->since_up < 30) d->failed = d->i;
    d->i = d->i + n > d->worst ? d->worst : d->i + n;
    if (d->since_up < 30) d->wait = d->wait >= 160 ? 320 : d->wait * 2;   // the last rise was too much: be slower to try again
    d->since_up = 1000; d->slow = d->good = 0; d->rest = 3; d->falling = 16;
}
// Twice a second. ms: average frame time of that half second. spare: card memory left, MB. rise: memory needed to go
// past the starting step. Back up to it only no shortage is needed: VODKA alone would be there with the same memory.
// On a 6 GB card a third of rise was never left, and the distance stayed at its shortest on an even 30 fps. mem_last: models out of view are trimmed as far as they go.
static int dyn_tick(Dyn *d, float ms, int spare, int rise, int mem_last) {
    if (ms <= 0 || ms > 150) return d->i;                     // loading or stopped
    float low = ms < d->last ? ms : d->last; d->last = ms;    // a lone hitch does not size the step
    if (d->since_up < 1000 && ++d->since_up == 30) { if (d->i < d->failed) d->failed = -99; d->wait -= d->wait / 4; if (d->wait < 20) d->wait = 20; d->since_up = 1000; }
    d->mem = spare < -50 && mem_last ? d->mem + 1 : 0;
    if (d->falling > 0) d->falling--;
    if (d->retry) {
        d->stuck = d->i == d->worst && low > d->target * 1.025f ? d->stuck + 1 : 0;
        if (d->stuck >= 40 && d->target < 33) {               // 20 s at the shortest distance and still late: hold less
            if (d->easy < 0) d->retry = d->retry >= 960 ? 1920 : d->retry * 2;   // the last try at more failed
            d->target = goal_below(d->target); d->stuck = d->easy = d->slow = d->good = d->falling = 0; d->wait = 20; return d->i;
        }
        float up = goal_above(d->target, d->cap);
        if (up < d->target && d->i <= d->start && ms < up * 0.95f) d->easy = d->easy < 0 ? 1 : d->easy + 1; else if (d->easy > 0) d->easy--;
        if (d->easy >= d->retry) { d->target = up; d->easy = -1; d->stuck = d->good = 0; }
    }
    if (d->rest > 0) { d->rest--; return d->i; }
    if (low > d->target * 1.025f) {
        d->good = d->good > 6 ? d->good - 6 : 0;              // real play has a hitch now and then: it sets the count back
        int n = (int)((low / d->target - 1) * 30);            // the further off, the bigger the step: 40 ms is 5
        if (++d->slow >= (d->falling ? 1 : 2) && d->i < d->worst) dyn_down(d, n < 1 ? 1 : n > 8 ? 8 : n);
    } else {
        d->slow = 0; if (ms < d->target * 1.02f) d->good++; else if (d->good > 0) d->good -= ms > d->target * 1.025f ? 3 : 1;
        if (d->good < 0) d->good = 0;
        if (d->mem >= 10 && d->i < d->floor) { dyn_down(d, 1); d->mem = 0; d->rest = 8; d->falling = 0; }
        else if (!d->falling && d->good >= (d->i > d->failed + 3 ? 20 : d->i > d->start && d->wait > 40 ? 40 : d->wait) && spare >= (d->i > d->start ? 0 : rise) && d->i > d->best) { d->i -= d->i > d->start && d->i > d->failed + 6 && d->i > d->best + 1 ? 2 : 1; d->good = 0; d->since_up = 0; }
    }
    return d->i;
}
