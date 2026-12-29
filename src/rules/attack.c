/* The player's punch and shots, and all shots in flight, from docs/map.md. */
#include "rules.h"

#define BULLET      0x58
#define TOP_OF_MAN  30                  /* pixels that a punch reaches up */

void things_follow(void)
{
    thing_t *t;
    uint8_t i;

    if (shield)
        --shield;
    for (i = 0; i != SHOTS + MEN; ++i) {
        t = i < SHOTS ? shots + i : men + (i - SHOTS);
        if (t->code == NONE)
            continue;
        t->y -= moved_y;
        if (!t->stays)
            t->x -= moved_x;
    }
}

static void explode(thing_t *t)
{
    ++t->state;
    t->dx = 0;
    t->stays = NONE;                    /* it stays where it is on the screen */
    t->code = t->state < 2 ? 0xC4 : t->state < 6 ? 0xC5 : t->state < 10 ? 0xC6 : NONE;
}

void shots_pass(void)
{
    thing_t *t;
    uint8_t *cell;
    uint8_t i, k, tile;

    for (i = 0, t = shots; i != SHOTS; ++i, ++t) {
        if (t->code == NONE)
            continue;
        if (t->state)
            explode(t);
        t->x += t->dx;
        if (t->x >= 0x78 && t->x < 0xFC) {
            t->code = NONE;
            continue;
        }
        t->y += t->dy;
        if (t->y >= 0x88) {
            t->code = NONE;
            continue;
        }
        cell = cell_at(t->x - ((t->shot_face & 0x80) ? 8 : 16), t->y);
        for (k = 0; k != 2; ++k, cell += column) {
            tile = *cell >> 1;
            if (tile >= stage->wall && tile < stage->wall_end) {
                t->code = NONE;
                break;
            }
        }
    }
}

/* Row of the gun table by how the player stands. */
static uint8_t aim(void)
{
    uint8_t low = play.legs == 0x0D;

    if (play.body == 0x0A)
        return 0;
    if (play.body == 0x0B)
        return play.face ? 2 : 1;
    return (play.face ? 5 : 3) + low;
}

static void shoot(thing_t *t, uint8_t barrel)
{
    const uint8_t *row = gun_table + 28 * barrel + 4 * aim();

    t->code = BULLET;
    t->dx = (int8_t)row[0];
    t->dy = (int8_t)row[1];
    t->y = row[2] - (0x70 - play.y);
    t->x = row[3];
    t->shot_face = play.face;
    if (!play.pose_left) {
        play.pose = 8;
        play.pose_left = 10;
    }
}

static void pull_trigger(void)
{
    uint8_t i, count = gun == 1 ? 3 : gun == 3 ? 6 : 0;

    if (!count) {
        for (i = 0; i != 3; ++i)
            if (shots[i].code == NONE) {
                sound_ask(0);
                shoot(shots + i, 0);
                return;
            }
        return;
    }
    for (i = 0; i != count; ++i)        /* all of the last ones must be gone */
        if (shots[i].code != NONE)
            return;
    sound_ask(gun == 1 ? 1 : 2);
    for (i = 0; i != count; ++i)
        shoot(shots + i, i);
    i = ammo[gun];
    i = (i & 15) ? i - 1 : i - 7;       /* BCD */
    ammo[gun] = i;
    if (!i)
        ammo[1] = ammo[2] = ammo[3] = gun = 0;
}

static uint8_t man_in_reach(void)
{
    uint8_t i, dx, dy;

    for (i = 0; i != MEN; ++i) {
        if (men[i].code == NONE)
            continue;
        dx = men[i].x - play.x;
        dy = men[i].y - play.y;
        if (play.face ? (men[i].x >= play.x || dx < 0xF6) : (men[i].x < play.x || dx >= 12))
            continue;
        if (men[i].y < play.y && dy >= 0xE2)
            return 1;
    }
    return 0;
}

static uint8_t start_punch(void)
{
    uint8_t *front = cell_ahead(), *back = cell_behind();
    const uint8_t *w = weak;
    uint8_t i;

    for (i = 0; i != weak_count; ++i, w += 3) {
        /* the last four of the list break behind the player too */
        if (weak_count - i < 5 && *back == *w) {
            punch.high = 6;
            punch.cell = back;
            punch.entry = i;
            return 1;
        }
        if (*front == *w) {
            punch.cell = front;
            punch.entry = i;
            return 1;
        }
    }
    return man_in_reach();
}

void attack_pass(uint8_t keys)
{
    if (punch.left) {
        --punch.left;
        if (punch.high) {
            play.legs = 0x0F;
            play.body = punch.left < 8 ? 0x14 : 0x0E;
        } else
            play.body = punch.left < 3 ? 0x13 : 0x12;
        if (punch.left == 1 && punch.cell)
            punch_lands();
        return;
    }
    punch.high = 0;
    if (!(keys & K_FIRE))
        return;
    if (start_punch()) {
        punch.left = 6;
        sound_ask(4);
    } else
        pull_trigger();
}
