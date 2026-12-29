/* What changes in the map: the beam, thermograph, floors that break, switches, the target.
 * From docs/map.md. */
#include "rules.h"

#define WORD(p)     ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))
#define MAP_AT      0xE800U             /* where the original has its map */

/* Stage 0: the beam that kills. The switch puts it at step 0. */
void beam_pass(void)
{
    const uint8_t *from = beam_tiles;
    uint8_t i;

    if (!play.safe) {
        beam = (beam + 1) & 15;
        from += 3 * beam;
    }
    for (i = 0; i != 3; ++i)
        map[BEAM_CELL + i] = from[i];
}

static void change_tiles(uint8_t a, uint8_t b, uint8_t add)
{
    uint8_t *p = map;
    uint16_t n;

    for (n = map_size; n; --n, ++p)
        if (*p == a || *p == b)
            *p += add;
}

/* The walls that a punch breaks look other for a time. */
void thermograph(void)
{
    warm = 1000;
    change_tiles(stage->warm_a, stage->warm_b, (uint8_t)-stage->warm_step);
    if (!warm_told) {
        warm_told = 1;
        event = E_WARM;
    }
}

void warm_pass(void)
{
    if (warm && !--warm)
        change_tiles(stage->cold_a, stage->cold_b, stage->warm_step);
}

/* numbers: first tile, end, step. */
uint8_t cracks(uint8_t tile, const uint8_t *numbers)
{
    return tile >= numbers[0] && tile < numbers[1];
}

/* The whole row of the platform breaks, from its left end. */
void crack(uint8_t *at, const uint8_t *numbers)
{
    while (cracks(*at >> 1, numbers))
        at += stage->to_left;
    for (at += stage->to_right; cracks(*at >> 1, numbers); at += stage->to_right)
        *at = (uint8_t)((*at >> 1) + numbers[2]) << 1;
    sound_ask(7);
}

/* The routines of the switches, by the original's address. */
static void three_cells(uint16_t at, uint8_t tile)
{
    map[at - MAP_AT] = map[at - MAP_AT + 1] = map[at - MAP_AT + 2] = tile;
}

static const uint16_t walls[4] = { 0xEE28, 0xF34C, 0xED78, 0xEB68 };
static const uint8_t gate_bits[8][3] = {        /* the switch, the pair, what it must be */
    { 0x80, 0x84, 0x84 }, { 0x40, 0x42, 0x42 }, { 0x20, 0x30, 0x00 }, { 0x10, 0x30, 0x00 },
    { 0x08, 0x09, 0x00 }, { 0x04, 0x84, 0x84 }, { 0x02, 0x42, 0x42 }, { 0x01, 0x09, 0x00 } };

static void do_switch(uint16_t routine)
{
    const uint8_t *g;

    switch (routine) {
    case 0xBC07: play.lifts_on = 1; return;
    case 0xBC0D: play.safe = 1; return;
    case 0xBC89: play.lifts_on = 0; return;
    case 0xBC8E: play.safe = 0; return;
    case 0xBC13: case 0xBC20: case 0xBC2D: case 0xBC3A:
        three_cells(walls[(uint8_t)(routine - 0xBC13) / 13], 0x38);
        late = 0;
        play.ticks = 17;
        return;
    case 0xBC93: case 0xBC9F: case 0xBCAB: case 0xBCB7:
        three_cells(walls[(uint8_t)(routine - 0xBC93) / 12], 0x50);
        return;
    }
    if (routine < 0xBCC3 || routine > 0xBCFB)
        return;
    g = gate_bits[(uint8_t)(routine - 0xBCC3) >> 3];
    bits ^= g[0];
    if ((bits & g[1]) == g[2])
        gate_moves = 1;
    else if ((bits_before & g[1]) == g[2])
        gate_moves = 2;
    bits_before = bits;
}

uint8_t shot_at_switch(thing_t *t)
{
    uint8_t *cell = cell_at(t->x - 8, t->y);
    const uint8_t *list;
    uint16_t want;
    uint8_t i, on;

    if (*cell == stage->target) {
        blast = 0x40;
        blast_shot = (uint8_t)(t - shots);
        t->y += 16;
        t->dx = t->dy = 0;
        return 1;
    }
    if (bare || (*cell != stage->switch_off && *cell != stage->switch_on))
        return 0;
    on = *cell == stage->switch_off;
    list = on ? switch_list_on : switch_list_off;
    want = (uint16_t)(cell - map) + MAP_AT;
    for (i = 0; i != 14; ++i, list += 4)
        if (WORD(list) == want) {
            t->code = NONE;
            *cell += on ? 2 : -2;
            do_switch(WORD(list + 2));
            break;
        }
    return 1;
}

/* The target explodes for 64 passes, and all else stands still. */
void blast_pass(void)
{
    static uint8_t turn;
    thing_t *t = shots + blast_shot;

    if (!--blast) {
        event = E_WON;
        return;
    }
    t->dx = 0;
    t->stays = NONE;
    turn = (turn + 1) & 7;
    if (!turn)
        sound_wanted = 8;
    t->code = C_BLAST + THERE_AND_BACK(turn >> 1);
}

void place_save(void)
{
    place.cam_x = play.cam_x;
    place.cam_y = play.cam_y;
    place.y = play.y;
    place.level = level;
    rise = 0;
}

void place_load(void)
{
    play.cam_x = place.cam_x;
    play.cam_y = place.cam_y;
    play.y = place.y;
    level = place.level;
}

static void spawns_clear(void)
{
    uint8_t *e = spawns;
    uint8_t i;

    for (i = 0; i != spawn_count; ++i, e += 6)
        e[0] = 0;
}

void stage_clear(void)
{
    uint8_t i;

    for (i = 0; i != SHOTS; ++i)
        shots[i].code = NONE;
    for (i = 0; i != MEN; ++i)
        men[i].code = NONE;
    spawns_clear();
}

/* After a lost life, and at the start of a stage: from the last safe place. */
void life_start(void)
{
    if (boss)
        spawns_clear();                 /* he stays */
    else
        stage_clear();
    play.swapped = 0;
    dying = 0;
    gun = 0;
    shield = 0x40;
    play.legs = 0;
    play.x = body_x = 0x3C;
    place_load();
    energy = 32;
    play.belt = arrest = 0;
    moved_x = moved_y = 0;
    if (stage_n == 3)
        hooks_pass();
    bodies_pass();
}

/* The start of a stage: the clock, and where the original puts the player. */
void stage_begin(void)
{
    static const int16_t start_y[3] = { 0x80, 0x100, 0x180 };
    static const uint8_t start_level[3] = { 0x10, 0x18, 0x20 };
    uint8_t s = stage_n / 3;

    place.cam_x = 0x20;
    place.cam_y = start_y[s];
    place.y = 0x70;
    place.level = start_level[s];
    play.clock[0] = play.clock[2] = '9';
    play.clock[1] = '5';
    play.ticks = 17;
    play.jump = play.fall = play.crouch = play.up = play.down = 0;
    play.walk = play.pose_left = play.face = 0;
    play.lifts_on = stage_n != 0;
    play.safe = play.swap_left = play.time_up = 0;
    punch.left = 0;
    late = early = boss = blast = bare = 0;
    bits = bits_before = 0x22;
    gate = 3;
    warm = 0;
    glow_turn = finale = 0;
    boss_act = boss_ready = boss_rest = boss_push = boss_leap = boss_falls = 0;
    boss_count = boss_gun = boss_aim = boss_out_left = boss_out_right = 0;
    boss_choice[0] = 1;
    boss_choice[1] = boss_choice[2] = boss_choice[3] = 0;
    boss_from = 1;
    boss_to = -1;
    man_way = 1;
    life_start();
}
