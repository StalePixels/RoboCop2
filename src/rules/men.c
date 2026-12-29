/* The enemies and the pick-ups, from docs/map.md, "Enemies". */
#include "rules.h"

/* the routines that the movements name */
#define PATROL      0x76EA
#define PATROL_NEAR 0x76DC
#define WALK        0x7729
#define STAND       0x7651
#define FLYING_BAR  0x75E5
#define HOSTAGE     0x7695
#define FALLS       0x7856
#define FLIES       0x7830
#define EXPLODES    0x75AD
#define TAKEN       0x7BB7
#define BOSS        0x7C4F
#define BOSS_DOWN   0x7D47

#define WORD(p)     ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))
#define B0(a)       (bank0 + ((a) - 0xF780U))
#define FLIP_1      0xFC9AU             /* the rows that go either way */

static uint8_t apart(uint8_t a, uint8_t b)
{
    uint8_t d = a - b;

    return (d & 0x80) ? (uint8_t)-d : d;
}

void hurt(uint8_t n)
{
    energy -= n;
    if (energy & 0x80)
        dying = 24;
}

static void remove(thing_t *t)
{
    if (t->hostage)
        arrest = 0;
    else
        spawns[WORD(t->entry)] = 0;     /* he can come again */
    t[0].state = t[1].state = 0;
    t[0].stays = t[1].stays = 0;
    t[0].wait = t[1].wait = 0;
    t[0].code = t[1].code = NONE;
}

static void keep_near(thing_t *t)
{
    if ((t->x >= 0xA0 && t->x < 0xF0) || (t->y >= 0xA0 && t->y < 0xEC))
        remove(t);
}

static void new_man(thing_t *t, uint8_t *e, uint16_t place)
{
    const uint8_t *move = B0(WORD(moves + e[4]));
    const uint8_t *type = B0(WORD(B0(0xFCB3) + 2 * e[5]));
    int8_t dx = (int8_t)move[2];

    e[0] = NONE;
    t->entry[0] = (uint8_t)place;
    t->entry[1] = (uint8_t)(place >> 8);
    if (move == B0(0xFC9A) || move == B0(0xFC9F))
        dx = man_way;
    t->x = move[0];
    t->y = move[1] - rise;
    if (!(spawn_flip & 1))
        dx += dx;
    spawn_flip ^= 1;
    t->dx = dx;
    t->face = (dx & 0x80) ? LEFT : 0;
    t->how[0] = move[3];
    t->how[1] = move[4];
    t[0].code = type[0];
    t[1].code = type[1];
    t->dead_code = type[2];
    t->shot_y = (int8_t)type[3];
    t->hits = type[4];
    t->body_left = type[5];
    t->body_right = type[6];
    t->shot_left = type[7];
    t->shot_right = type[8];
    t->shot_dy = (int8_t)type[9];
    t->shot_code = type[10];
    t->how_hit[0] = type[11];
    t->how_hit[1] = type[12];
    t->how_dead[0] = type[13];
    t->how_dead[1] = type[14];
    t->wait = t[0].state = t[1].state = 0;
    t->stays = t->hostage = t[1].hostage = 0;
}

void spawn_pass(void)
{
    uint8_t *e = spawns;
    uint8_t i, k;
    uint8_t col = (uint8_t)(play.cam_x >> 2), row = (uint8_t)(play.cam_y >> 1);

    if (!(chance(R_SPEED) & 1))
        man_way = -man_way;
    if (play.up || play.down || play.fall)
        return;
    if (stage_n == 6)
        civic_spawn();
    for (i = 0; i != spawn_count; ++i, e += 6) {
        if (e[0] || e[1] != level || e[2] != col || e[3] != row)
            continue;
        for (k = 0; k != 6; k += 2)
            if (men[k].code == NONE) {
                new_man(men + k, e, (uint16_t)(e - spawns));
                return;
            }
        return;
    }
}

static void step(thing_t *t)
{
    if (t->dx)
        t->frame = (t->frame + 1) & 7;
}

uint8_t man_shoots(thing_t *t)
{
    thing_t *s = shots + 6;
    uint8_t i;

    for (i = 0; s->code != NONE; ++i, ++s)
        if (i == 5)
            return 0;
    s->code = t->shot_code;
    s->x = t->x + (t->face ? t->shot_left : t->shot_right);
    s->y = t->y + t->shot_y;
    s->dx = t->face ? -4 : 4;
    s->dy = t->shot_dy;
    s->face = s->shot_face = t->face;
    s->shot_16 = t->shot_16;
    s->state = s->stays = 0;
    return 1;
}

static void turn(thing_t *t)
{
    t->face ^= LEFT;
    t->dx = -t->dx;
}

/* He goes on, and turns at a wall and at the end of a floor. */
static void look_ahead(thing_t *t)
{
    int16_t side = t->face ? stage->to_left : stage->to_right;
    uint8_t tile = *(cell_at(t->x, t->y - 1) + side) >> 1;

    if ((tile >= stage->wall && tile < stage->wall_end)
        || (*(cell_at(t->x, t->y) + side) >> 1) >= stage->floor)
        turn(t);
    keep_near(t);
}

static void patrol(thing_t *t, uint8_t near)
{
    step(t);
    if (t->wait) {
        --t->wait;
        if (t->wait == 12) {            /* he goes back */
            t->dx = t->face ? -2 : 2;
            turn(t);
            keep_near(t);
            return;
        }
        if (t->wait > 12) {             /* he stands and shoots */
            if ((t->x >= play.x ? LEFT : 0) != t->face)
                return;
            shoot_turn = (shoot_turn + 1) & 3;
            if (!shoot_turn && man_shoots(t))
                sound_ask(1);
            return;
        }
    } else if (apart(t->x, play.x) < near) {
        t->dx = 0;
        t->wait = 24;
    }
    t->x += t->dx;
    look_ahead(t);
}

static void stand(thing_t *t)
{
    t->face = (!(t->x & 0x80) && t->x >= play.x) ? LEFT : 0;
    if (t->y == play.y && apart(t->x, play.x) < 0x40) {
        gun_16[0] = (gun_16[0] + 1) & 31;
        if (!gun_16[0] && man_shoots(t))
            sound_ask(3);
    }
    keep_near(t);
}

/* A bar flies in level, turns upright near the player, falls, and goes on. */
static void flying_bar(thing_t *t)
{
    if (t->wait == 2) {
        t->x += t->dx;
        t->code = 0x88;
    } else {
        if (!t->wait) {
            t->x += t->dx;
            if (apart(t->x, play.x) < 0x28)
                goto done;
            t->y += 8;
            t->dx = -t->dx;
            t->wait = 1;
        }
        t->y += 4;
        if ((uint8_t)(t->y - body_y) < 4)
            t->wait = 2;
        t->code = 0x8C;
    }
done:
    t->face = (t->dx & 0x80) ? LEFT : 0;
    keep_near(t);
}

static void hostage(thing_t *t)
{
    if (!t->hostage)
        t[0].hostage = t[1].hostage = 0xCC;
    step(t);
    if (t->x < play.x)
        t->face &= 0x7F;
    else
        t->face |= LEFT;
    t->x += t->dx;
    if (apart(t->x, play.x) < 0x21) {
        t->dx = 0;
        arrest = 1;
    }
    look_ahead(t);
}

static void falls(thing_t *t)
{
    ++t->state;
    t->y += t->state < 7 ? t->state - 6 : 2 * (t->state - 6);
    if (t->y >= 0xC0)
        remove(t);
}

static void flies(thing_t *t)
{
    ++t->state;
    if (t->state == 2)
        t->dx = t->x < play.x ? -8 : 8;
    t->x += t->dx;
    keep_near(t);
}

static void explodes(thing_t *t)
{
    ++t->state;
    t->stays = 1;
    if (t->state < 2) {
        t->code = 0xC4;
        sound_ask(8);
    } else
        t->code = t->state < 6 ? 0xC5 : t->state < 10 ? 0xC6 : NONE;
}

void men_pass(void)
{
    thing_t *t;
    uint8_t i;

    for (i = 0; i != 6; i += 2) {
        t = men + i;
        if (t->code == NONE)
            continue;
        switch (WORD(t->how)) {
        case PATROL:      patrol(t, 0x20); break;
        case PATROL_NEAR: patrol(t, 0x08); break;
        case WALK:        t->x += t->dx; look_ahead(t); break;
        case STAND:       stand(t); break;
        case FLYING_BAR:  flying_bar(t); break;
        case HOSTAGE:     hostage(t); break;
        case FALLS:       falls(t); break;
        case FLIES:       flies(t); break;
        case EXPLODES:    explodes(t); break;
        case BOSS:        boss_pass(t); break;
        }
    }
}

static uint8_t height(uint8_t code)
{
    return sprite_sizes[4 * code + 2];
}

/* The bodies stand on the legs. */
void bodies_pass(void)
{
    thing_t *t;
    uint8_t i;

    body_y = play.y - height(play.legs);
    body_x = play.face ? play.x - 2 : play.x;
    for (i = 0; i != 6; i += 2) {
        t = men + i;
        if (t->code == NONE)
            continue;
        t[1].y = t->y - sprite_sizes[2 + 4 * (uint16_t)(t->code + 4 * (t->frame >> 1))];
        t[1].x = t->x + (t->face ? t->body_left : t->body_right);
        t[1].dx = t->dx;
        t[1].face = t->face;
        t[1].frame = t->frame;
    }
}

/* A hit on men[i]: legs or body. */
void hit_man(uint8_t i)
{
    thing_t *t = men + (i & 0xFE);

    if (weak_aim) {
        weak_turn ^= 1;
        if (!weak_turn)
            return;
    }
    if (--t->hits)
        return;
    sound_ask(5);
    if (WORD(t->how_hit) == BOSS_DOWN) {
        boss_down(t);
        return;
    }
    t->how[0] = t->how_dead[0];
    t->how[1] = t->how_dead[1];
    t[0].state = t[1].state = 1;
    if (t->dead_code != NONE) {
        t->code = t->dead_code;
        t->stays = t->dead_code;
    }
    if (t->how_hit[0] == 0xCC) {        /* a man; the others keep their body and way */
        t->dx = 0;
        t[1].code = NONE;
        if (t->hostage) {
            hurt(8);
            if (!dying) {
                late = 30;
                arrest = 0;
                play.ticks = 1;
            }
            return;
        }
    }
    score_add(0x7500);
}

/* Shots and men that touch the player. */
void hits_pass(void)
{
    thing_t *t = shots + 6;
    uint8_t i, k, low = height(play.legs) + height(play.body) - 2;

    if (dying || shield)
        return;
    for (i = 0; i != 12; ++i, ++t) {
        if (i == 6)
            t = men;
        if (t->code == NONE || t->state || t->x < 0x3C || t->x >= 0x48)
            continue;
        if (play.y < t->y || (uint8_t)(play.y - low) >= t->y)
            continue;
        switch (t->code) {
        case 0xC0: case 0x84: case 0x88:
            t->state = 1;
            t->how[0] = t->how_dead[0];
            t->how[1] = t->how_dead[1];
            hurt(3);
            break;
        case 0x58:
            t->code = NONE;
            hurt(3);
            break;
        default:
            if (boss)
                return;
            if (t->hostage) {
                ++arrests;
                arrest = 0;
                if (i & 1)
                    --t;
                t[0].code = t[1].code = NONE;
                for (k = 0; k != 10; ++k)
                    score_add(0x5000);
                return;
            }
            hurt(1);
            if (!dying)
                hit_man(i - 6);
            return;
        }
        if (dying)
            return;
    }
}

/* What a shot or the fist at (x, y) hits. */
static uint8_t hit_at(uint8_t x, uint8_t y)
{
    thing_t *t = men;
    const uint8_t *size;
    uint8_t i, left;

    for (i = 0; i != MEN; ++i, ++t) {
        if (t->code == NONE || t->state)
            continue;
        size = sprite_sizes + 4 * t->code + 2;
        left = t->x - 2;
        if (left >= x || (uint8_t)(left + ((size[1] & 0x7F) << 2) + 4) < x)
            continue;
        if (t->y < y || (uint8_t)(t->y - size[0]) >= y)
            continue;
        hit_man(i);
        return 1;
    }
    return 0;
}

void shot_hits_pass(void)
{
    thing_t *t = shots;
    uint8_t i, n = gun == 3 ? 3 : 6;    /* a fault of the original: 3 of the 6 go through */

    if (punch.left) {
        hit_at(play.face ? body_x : body_x + 16, body_y - 8);
        return;
    }
    for (i = 0; i != n; ++i, ++t)
        if (t->code != NONE) {
            if (shot_at_switch(t)) {
                if (blast)
                    return;
            } else if (hit_at(t->x, t->y))
                t->code = NONE;
        }
}

/* One comes down from the top at a time. */
void drop_pass(void)
{
    thing_t *t = men + PICK_UP;

    if (++drop_wait < (boss ? 0x50 : 0xA0))
        return;
    drop_wait = 0;
    if (t->code != NONE)
        return;
    if (stage_n != 6)
        drop_n = (drop_n + 1) & 31;
    t->code = drops[stage_n == 6 ? 0 : drop_n];
    t->y = 0xF0;
    t->x = ((chance(R_DROP) & 15) << 2) + 32;
    t->dead_code = NONE;
    t->state = 0;
    t->how_hit[0] = 0xCC;
    t->how_hit[1] = 0xBA;
    t->how_dead[0] = TAKEN & 0xFF;
    t->how_dead[1] = TAKEN >> 8;
    t->hits = 1;
}

static void more_energy(void)
{
    energy += stage_n == 6 ? 32 : 8;
    if (energy > 32)
        energy = 32;
}

static void less_energy(void)
{
    energy = energy > 16 ? energy - 16 : 0;
    if (!energy)
        ammo[1] = ammo[2] = ammo[3] = gun = 0;
}

static void take(uint8_t what)
{
    if (what == 10)
        what = (chance(R_WHAT) & 7) + 2;
    switch (what) {
    case 0:
    case 6:
        if ((what == 0) == !play.swapped)
            more_energy();
        else
            less_energy();
        break;
    case 5:
        thermograph();
        break;
    case 7:
        play.swapped ^= 1;
        play.swap_left = 250;
        break;
    case 8:
        if (play.swapped) {
            late = 30;
            play.ticks = 1;
        } else
            early = 30;
        break;
    case 9:
        shield = 0x80;
        break;
    default:
        gun = what - 1;
        ammo[1] = ammo[2] = ammo[3] = 0;
        ammo[gun] = gun_ammo[gun];
        break;
    }
}

void pick_up_pass(void)
{
    thing_t *t = men + PICK_UP;

    if (t->code == NONE)
        return;
    if (!t->state) {
        t->y += 2;
        if (t->y == 0xAC)
            t->code = NONE;
        return;
    }
    if (++t->state == 2) {
        sound_ask(10);
        take((uint8_t)(t->code - 0x94) >> 2);
        if (event)
            return;                     /* its message */
    }
    t->y -= 8;
    if (t->y >= 0xC0)
        t->code = NONE;
}
