// Picks how hard to trim models that are out of view, from the card memory. Pure code, no Windows calls.
#pragma once
#define LEVELS 4
// Everything that depends on the size of the card.
typedef struct {
    int gb;
    unsigned prop[LEVELS], hd[LEVELS];  // how far out of view props / detailed models are kept, 0 = as the game does
    int tight, loose;                   // MB left under the budget: below tight trims, above loose lets go
    int rise;                           // MB that must be left before the draw distance grows past where it started
    unsigned min;                       // shortest draw distance, percent
} Card;
// 6 GB: from play on an RTX 3060 Laptop. With 330 MB or more left frames were on time, below 150 MB they were not.
// 12 GB: from play on an RTX 4070 Super at 1440p. At most 9.6 of 10.9 GB were used, and 70 % distance was no faster than 90 %.
// 8 GB: from play on an RTX 3070 Ti at 1440p with frame generation and full textures. 700 to 900 MB of 7.2 GB were left,
// so asking for 900 before letting go would have kept the trimming on for good.
static const Card CARDS[] = {
    { 6, {200, 100,  75,  50}, {0, 200, 100,  60}, 250,  700, 450, 50},
    { 8, {  0, 200, 100,  75}, {0,   0, 200, 100}, 300,  650, 500, 65},
    {12, {  0, 300, 200, 100}, {0,   0, 300, 200}, 400, 1200, 700, 80},
};
static const Card *card_for(unsigned gb, unsigned dedicated_mb) {
    if (!gb) gb = dedicated_mb >= 11000 ? 12 : dedicated_mb >= 7500 ? 8 : 6;
    return &CARDS[gb >= 12 ? 2 : gb >= 8 ? 1 : 0];
}
typedef struct { int level, over, calm, rest; } Trim;
// Called every 500 ms with the memory in MB. Short for 3 s: one level tighter, then 5 s for it to act.
// Plenty for 20 s: one level looser. The gap between the two keeps the mod from pulling against VODKA,
// which thins textures IN view once memory runs short: models out of view must give way first.
static int trim_tick(Trim *t, const Card *c, int used, int budget) {
    if (used <= 0 || budget <= 0) return t->level;
    if (t->rest > 0) t->rest--;
    if (used + c->tight > budget) { t->calm = 0; if (t->over < 6) t->over++; }
    else { t->over = 0; t->calm = used + c->loose < budget ? t->calm + 1 : 0; }
    if (t->over >= 6 && !t->rest && t->level < LEVELS - 1) { t->level++; t->over = 0; t->rest = 10; }
    if (t->calm >= 40 && t->level > 0) { t->level--; t->calm = 0; }
    return t->level;
}
