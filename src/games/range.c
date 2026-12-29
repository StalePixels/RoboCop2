/* The shooting range: targets come up in a fixed order, and civilians among them. */
#include "games.h"

void range_begin(uint8_t first)
{
    uint8_t i;

    for (i = 0; i != TARGETS; ++i)
        range.target[i].kind = NONE;
    range.next = first;
    range.wait = 0;
    range.x = 15;
    range.y = 0x40;
    range.shot = 0;
    range.shots = range.enemies = range.civilians = range.came = range.missed = 0;
}

static void aim(uint8_t keys)
{
    if ((keys & K_UP) && range.y != 8)
        range.y -= 8;
    if ((keys & K_DOWN) && range.y != 0x78)
        range.y += 8;
    if ((keys & K_LEFT) && range.x)
        --range.x;
    if ((keys & K_RIGHT) && range.x != 31)
        ++range.x;
}

static uint8_t height(uint8_t kind)
{
    return range_sizes[4 * kind + 2];
}

static void shoot(void)
{
    target_t *t = range.target;
    uint8_t i, d;

    ++range.shots;
    range.shot = 1;
    for (i = 0; i != TARGETS; ++i, ++t) {
        if (t->step != 1 || t->kind >= 16)
            continue;
        d = range.x - t->x;
        if (d & 0x80)
            d = -d;
        if (d >= 2)
            continue;
        d = t->y - height(t->kind) - range.y;
        if (d & 0x80)
            d = -d;
        if (d >= height(t->kind))
            continue;
        if (t->kind & CIVILIAN) {
            ++range.civilians;
            sound_ask(10);
        } else {
            ++range.enemies;
            score_add(0x8000);
            sound_ask(5);
        }
        d = height(t->kind);
        t->kind = 16 + 2 * (range_sizes[4 * t->kind + 3] - 1);
        t->y += height(t->kind) - d;
        t->wait = 4;
        --t->x;
        return;
    }
    ++range.missed;
}

static void targets_step(void)
{
    target_t *t = range.target;
    uint8_t i;

    for (i = 0; i != TARGETS; ++i, ++t) {
        if (t->kind == NONE)
            continue;
        if (t->kind >= 16) {            /* it breaks */
            if (!--t->wait)
                t->kind = NONE;
            else if (t->wait < 2)
                t->kind |= 1;
            else
                t->kind &= 0xFE;
            continue;
        }
        if (--t->wait)
            continue;
        if (++t->step == 3)
            t->kind = NONE;
        else
            t->kind ^= 1;
        t->wait = t->step == 1 ? 28 : 4;
    }
}

static void target_comes(void)
{
    target_t *t = range.target;
    const uint8_t *from;
    uint8_t i;

    if (++range.wait < 14)
        return;
    range.wait = 0;
    for (i = 0; i != TARGETS; ++i, ++t)
        if (t->kind == NONE) {
            from = range_order + 4 * range.next;
            t->kind = from[0];
            t->x = from[1];
            t->y = from[2];
            t->wait = 4;
            t->step = 0;
            t->to_side = (int8_t)from[3];
            if (++range.next == ORDER)
                range.next = 0;
            if (!(t->kind & CIVILIAN))
                ++range.came;
            return;
        }
}

/* The mark of a shot goes from the lower edge to the aim. */
static void shot_goes(void)
{
    if (!range.shot)
        return;
    if (range.shot_y < 16) {
        range.shot = 0;
        range.shot_y = 0x68;
    } else
        range.shot_y -= 16;
    if (range.shot_x < 2) {
        range.shot = 0;
        range.shot_x = 13;
    } else
        range.shot_x -= 2;
}

void range_pass(uint8_t keys)
{
    if (!range.shot && (keys & K_FIRE))
        shoot();
    targets_step();
    aim(keys);
    shot_goes();
    target_comes();
}

/* About 100 x enemies / all. The original divides twice, and so does this. */
uint8_t range_rating(void)
{
    uint16_t all = 2 * range.civilians + range.came + (range.missed >> 1);

    if (!range.enemies)
        return 0;
    return (uint8_t)(10000 / (uint16_t)(100 * all / range.enemies));
}
