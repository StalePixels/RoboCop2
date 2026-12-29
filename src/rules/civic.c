/* What only stage 6 has: the codes of the lifts, enemies without end, and the last boss.
 * From docs/map.md, "The last boss". */
#include "rules.h"

#define BOTTOM      0x180               /* the camera's y on the lowest floor */
#define HOLE        0x7E                /* the edges and the middle of the hole in a floor */
#define HOLE_IN     0x80
#define HOLE_END    0x82

/* what he does */
#define A_SHOOT     0
#define A_COME      1
#define A_LEAP      2
#define A_FIRST     3
#define A_TWO       4
#define A_FOUR      5
#define A_AIM       6
#define A_LEAPING   7
#define A_ASK       NONE                /* no choice made yet */

/* The tiles that change by themselves, on every second pass. */
void civic_pass(void)
{
    const uint8_t *p = glow_cells;
    uint8_t *c;
    uint8_t i;

    glow_turn ^= 1;
    if (!glow_turn)
        return;
    for (i = 0; i != 19; ++i, p += 2) {
        c = map + ((p[0] | (uint16_t)p[1] << 8) - 0xE800U);
        *c += 2;
        if (*c == 0xA0)
            *c = 0x98;
    }
}

/* A new enemy whenever there is room, on level B. */
void civic_spawn(void)
{
    uint8_t *e = spawns + 6;
    const uint8_t *from;
    uint8_t low = (uint8_t)play.cam_y, mask = 7;

    if (!level || (uint8_t)(low + (uint8_t)(play.cam_y >> 8)) == 0x80)
        return;
    if (play.cam_x < 0x5B)
        from = crowd + 32;
    else if (play.cam_x >= 0x11E)
        from = crowd + 50;
    else {
        from = crowd;
        if (low && low != 0xC0)
            mask = 15;
    }
    from += 2 * (chance(R_CROWD) & mask);
    e[0] = 0;
    e[2] = (uint8_t)(play.cam_x >> 2);
    e[3] = (uint8_t)(play.cam_y >> 1);
    e[4] = from[0];
    e[5] = from[1];
    spawn_flip = 0;
}

/* The lift up asks for the missing number of a series. */
uint8_t *code_row(void)
{
    return codes + 7 * (uint8_t)(play.cam_y >> 6);
}

uint8_t code_answer(uint8_t n)
{
    uint8_t *row = code_row();

    if (n != row[6])
        return 0;
    row[0] = 1;
    play.up = 16;
    return 1;
}

static uint8_t gap(const thing_t *t)
{
    uint8_t d = t->x - play.x;

    return (d & 0x80) ? (uint8_t)-d : d;
}

static void walk_by(thing_t *t, int8_t d)
{
    t->x += d;
    if (t->dx)
        t->frame = (t->frame + 1) & 7;
}

static void face_player(thing_t *t)
{
    int8_t b;

    if (t->x >= play.x) {
        t->face = LEFT;
        b = -1;
    } else {
        t->face = 0;
        b = 1;
    }
    if (boss_leap)
        return;
    boss_to = b;
    boss_from = -b;
}

static void shoot_him(thing_t *t)
{
    uint8_t d;

    t[1].code = 0x18;
    t->body_left = t->body_right = 0;
    boss_count = (boss_count + (chance(R_BOSS) & 1)) & 15;
    if (!boss_count)
        boss_ready = 1;
    boss_gun = (boss_gun + 1) & 7;
    if (!boss_gun) {
        t->shot_dy = play.legs == 0x0D ? 4 : 0;
        man_shoots(t);
    }
    d = gap(t);
    if (d >= 0x21)
        walk_by(t, boss_to);
    else if (d != 0x20)
        walk_by(t, boss_from);
}

static void stand_back(void)
{
    boss_rest = 0;
    boss_ready = 1;
}

/* He comes close and hits, and the player slides away. */
static void close_in(thing_t *t)
{
    uint8_t d, far_ = 0;

    if (boss_push) {
        --boss_push;
        player_drag(t->face ? -4 : 4);
        return;
    }
    boss_ready = 0;
    d = gap(t);
    if (boss_rest) {
        if ((uint8_t)play.cam_x <= 0x50)
            far_ = 0x50 - (uint8_t)play.cam_x;
        if (d < (uint8_t)((chance(R_BOSS_2) & 7) + 0x19 + far_))
            walk_by(t, boss_from);
        else
            stand_back();
        return;
    }
    if (d >= 0x0F)
        walk_by(t, boss_to);
    else if (d < 0x0B)
        boss_rest = d;
    else if (play.body != 0x0C)
        boss_push = 4;
}

static uint8_t at_the_edge(void)
{
    if (play.cam_x >= 0x20)
        return 0;
    stand_back();
    return 1;
}

static void leap(thing_t *t)
{
    if (!boss_falls) {
        if (++boss_leap == 1) {
            boss_keep_from = boss_from;
            boss_keep_to = boss_to;
            boss_from += boss_from;
            boss_to += boss_to;
        }
        if (boss_leap < 8) {
            t->y -= 8;
            walk_by(t, boss_to);
            return;
        }
        if (men[0].y != play.y) {
            t->y += 8;
            return;
        }
        boss_leap = 0;
        boss_to = boss_keep_from;       /* the original puts them back the other way round */
        boss_from = boss_keep_to;
    }
    boss_choice[3] = A_SHOOT;
    shoot_him(t);
}

static void act(thing_t *t, uint8_t what)
{
    uint8_t n;

    for (;;)
        switch (what) {
        case A_SHOOT:
            shoot_him(t);
            return;
        case A_COME:
            t[1].code = 0x1C;
            t->body_left = (uint8_t)-8;
            t->body_right = 0;
            if (boss_ready) {
                what = A_SHOOT;
                break;
            }
            if (!at_the_edge())
                close_in(t);
            return;
        case A_AIM:
            if (boss_ready) {
                what = A_SHOOT;
                break;
            }
            if (at_the_edge())
                return;
            boss_aim = (boss_aim + 1) & 15;
            n = boss_aim >> 2;
            t->body_left = (uint8_t)aim_x[n];
            t[1].code = aim_code[n];
            close_in(t);
            return;
        case A_FIRST:
            if (boss_ready) {
                what = A_SHOOT;
                break;
            }
            if (at_the_edge())
                return;
            what = boss_choice[0];      /* boss_ready is 0 here, so it never chooses again */
            break;
        case A_TWO:
            if (!boss_ready) {
                what = boss_choice[1];
                break;
            }
            what = boss_choice[1] = chance(R_BOSS_3) & 1;
            break;
        case A_FOUR:
            if (!boss_ready) {
                what = boss_choice[2];
                break;
            }
            what = boss_choice[2] = chance(R_BOSS_4) & 3;
            break;
        case A_LEAP:
            if (!boss_ready) {
                what = boss_choice[3];
                break;
            }
            boss_ready = 0;
            what = boss_choice[3] = A_LEAPING;
            break;
        case A_LEAPING:
            leap(t);
            return;
        default:
            return;
        }
}

/* He does not leave the picture at the ends of the floor. */
static void keep_in(thing_t *t)
{
    uint8_t d;

    if (boss_out_left) {
        boss_leap = 0;
        t->x -= 4;
        if (play.x < t->x)
            return;
        d = play.x - t->x;
        if (d < 0x21)
            return;
        boss_out_left = boss_out_right = 0;
    }
    if (boss_out_right) {
        boss_leap = 0;
        t->x += 4;
        if (play.x >= t->x)
            return;
        d = play.x - t->x;
        if (d >= 0xE0)
            return;
        boss_out_left = boss_out_right = 0;
        face_player(t);
        return;
    }
    if (boss_to < 0) {
        if (play.cam_x >= 0x140)
            boss_out_left = 1;
    } else if (play.cam_x < 0x30)
        boss_out_right = 1;
}

void boss_pass(thing_t *t)
{
    const uint8_t *cell;

    if (finale)
        return;
    boss = 1;
    cell = map + ((uint16_t)(play.cam_x >> 3) + (t->x >> 3)) * column + (play.cam_y >> 4) + (t->y >> 4) + level;
    if (!dying && boss_falls) {
        if ((*cell >> 1) >= stage->floor) {
            t->y += 4;
            return;
        }
        boss_falls = 0;
    }
    t[0].state = t[1].state = 0;
    face_player(t);
    act(t, boss_act);
    keep_in(t);
}

/* After 64 hits: the floor under both breaks, and he has another way to fight. */
void boss_down(thing_t *t)
{
    uint8_t *cell;
    uint8_t i;

    if (dying || finale)
        return;
    ++boss_act;
    if (boss_from != 2 && boss_from != -2) {
        boss_from = boss_from < 0 ? -2 : 2;
        boss_to = -boss_from;
    }
    t->hits = 64;
    boss_falls = 1;
    play.belt = 0x40;                   /* he slides on nothing: no walk for this pass */
    if (play.cam_y == BOTTOM) {
        finale = 0x80;
        return;
    }
    cell = map + ((uint16_t)(play.cam_x >> 3) + (play.x >> 3)) * column + (play.cam_y >> 4) + (play.y >> 4) + level;
    for (;; ++cell) {
        if (*cell != 0x1A && *cell < stage->floor)
            break;
        if (*cell == HOLE || *cell == HOLE_IN || *cell == HOLE_END)
            return;                     /* there is a hole already */
    }
    while (*cell < stage->floor)
        cell -= column;
    cell += column;
    *cell = HOLE;
    for (i = 0; i != 0x2C; ++i) {
        cell += column;
        *cell = HOLE_IN;
    }
    cell[column] = HOLE_END;
}

/* The end: explosions all over the picture. */
void finale_pass(void)
{
    static uint8_t turn;
    thing_t *t;
    uint8_t i;

    if (!--finale) {
        event = E_WON;
        return;
    }
    for (i = 0; i != 18; ++i) {
        t = i < SHOTS ? shots + i : men + (i - SHOTS);
        turn = (turn + 1) & 7;
        if (!turn)
            sound_wanted = 8;
        t->code = C_BLAST + THERE_AND_BACK(turn >> 1);
        t->dx = 0;
        t->x = chance(R_PLACE) & 0x7F;
        t->y = chance(R_PLACE) & 0x7F;
        t->how[0] = t->how_hit[0] = 0;  /* no routine of an enemy */
        t->stays = NONE;
        t->state = NONE;
    }
}
