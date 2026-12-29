/* The player: walking, jumps, falls, lifts and belts, from docs/map.md. */
#include "rules.h"

static uint8_t *at;                     /* the cell of the player's feet */

#define TILE(p)     ((uint8_t)(*(p) >> 1))
#define IS_WALL(t)  ((t) >= stage->wall && (t) < stage->wall_end)
#define NO_FLOOR    0xFE
#define IS_FLOOR(t) ((t) < stage->floor)

static uint8_t under;                   /* the tile there, as it was when the pass started */

void player_feel(void)
{
    uint16_t col = (uint16_t)(play.cam_x >> 3) + (play.x >> 3);

    at = map + col * column + (play.cam_y >> 4) + (play.y >> 4) + level;
    under = TILE(at);
}

/* x can be off the map on both sides: the sum wraps at 16 bits, as in the original. The
 * original then reads what is in memory before its map. Here that is no floor, so that an
 * enemy who leaves the picture there turns round. */
uint8_t *cell_at(uint8_t x, uint8_t y)
{
#ifndef RULES_TEST
    static uint8_t outside[2 * 64 + 2];
#endif
    uint16_t col = (uint16_t)(play.cam_x + (int8_t)x) >> 3;
    int16_t at_cell = (int16_t)(uint16_t)(col * column + ((uint16_t)(play.cam_y + y) >> 4) + level);

#ifndef RULES_TEST
    if (at_cell < 0 || (uint16_t)at_cell >= map_size) {
        outside[column] = outside[0] = outside[2 * column] = NO_FLOOR;
        return outside + column;
    }
#endif
    return map + at_cell;
}

uint8_t *cell_ahead(void)
{
    return play.face ? at - column - 1 : at + column - 1;
}

uint8_t *cell_behind(void)
{
    return at - column - 1;
}

/* The camera moves across. */
static void move_x(int8_t dx)
{
    play.cam_x += dx;
    moved_x = dx;
}

static uint8_t *ahead(void)
{
    return play.face ? at - column - 1 : at + column - 1;
}

/* The camera moves. At the top of the map, the player does. */
static void move_y(int8_t dy)
{
    int16_t y;

    if (play.cam_y) {
        play.cam_y += dy;
        moved_y = dy;
        rise += dy;
        return;
    }
    y = play.y + dy;
    if (dy >= 0 && y >= 0x71) {
        play.cam_y = moved_y = y - 0x70;
        rise += moved_y;
        y = 0x70;
    }
    play.y = (uint8_t)y;
}

void player_drag(int8_t dx)
{
    move_x(dx);
}

void player_lower(int8_t dy)
{
    move_y(dy);
}

static void start_fall(void)
{
    play.jump = play.crouch = 0;
    play.fall = 1;
}

static void stand(void);

static void land(void)
{
    uint8_t i;

    play.fall = play.jump = play.belt = play.jump_on = 0;
    play.crouch = 5;
    rise = hanging = 0;
    if (stage_n == 3 && (at[-(int16_t)column - 1] == 0x5C || at[-1] == 0x5C)) {
        dying = 24;                     /* the live rail */
        return;
    }
    for (i = 0; i != 6; i += 3)
        if (cracks(under, stage->crack + i)) {
            crack(at, stage->crack + i);
            start_fall();
            return;
        }
    stand();
}

/* Shortens a step down so that it ends on a floor. */
static int8_t to_floor(int8_t dy, uint8_t left)
{
    return ((int8_t)left < dy && IS_FLOOR(TILE(at + 1))) ? (int8_t)left : dy;
}

static void jumping(void)
{
    int8_t dy;
    uint8_t y;

    if (!--play.jump) {
        start_fall();
        return;
    }
    dy = jump_steps[play.jump * 2];
    play.legs = 0;
    if (dy >= 0) {
        y = play.cam_y ? (uint8_t)play.cam_y : play.y;
        if (!(y & 15) && IS_FLOOR(under)) {
            land();
            return;
        }
        dy = to_floor(dy, 16 - (y & 15));
    }
    move_y(dy);
    if (!play.jump_on)
        return;
    if (IS_WALL(TILE(ahead())))
        start_fall();
    else
        move_x(play.face ? -1 : 1);
}

static void falling(void)
{
    int8_t dy;
    uint8_t y;

    ++play.fall;
    dy = play.fall & 0xFE;
    if (dy > 8)
        dy = 8;
    y = play.cam_y ? (uint8_t)play.cam_y : play.y >> 1;
    if (!(y & 7)) {
        if (IS_FLOOR(under)) {
            land();
            return;
        }
    } else
        dy = to_floor(dy, 8 - (y & 7));
    move_y(dy);
}

static void ride(int8_t dy)
{
    move_y(dy);
    play.body = 0x10;
    play.legs = 0x11;
}

/* The lift tile above the head or under the feet, with the player in its middle. */
static uint8_t use_lift(uint8_t keys)
{
    uint8_t *behind = at - column - 1;
    uint8_t in_line = !(play.cam_x & 7);
    uint8_t down = 0;

    if ((keys & K_DOWN) && behind[1] == stage->lift && in_line)
        down = 1;
    else if (TILE(behind) != stage->lift_top || !(keys & K_UP) || behind[-3] != stage->lift || !in_line)
        return 0;
    if (!play.lifts_on)
        event = E_NO_LIFT;
    else if (down)
        play.down = 16;
    else if (stage_n == 6 && !*code_row())
        event = E_CODE;
    else
        play.up = 16;
    return 1;
}

static void belts(void)
{
    uint8_t c = *at;

    play.belt = 0;
    if (c >= stage->belt_left && c < stage->belt_left_end) {
        move_x(-1);
        play.belt = 1;
    } else if (c >= stage->belt_right && c < stage->belt_right_end) {
        move_x(1);
        play.belt = 2;
    }
}

static void walk(uint8_t face)
{
    play.face = face;
    if (!IS_WALL(TILE(ahead())))
        move_x(face ? -1 : 1);
    play.walk = (play.walk + 1) & 15;
    play.legs = play.walk >> 1;
}

static void hold_pose(uint8_t pose)
{
    play.pose = pose;
    play.pose_left = 10;
}

/* A wall right in front stops it. */
void start_leap(void)
{
    if (!IS_WALL(TILE(ahead())))
        play.jump = 21;
}

static void start_jump(uint8_t keys)
{
    uint8_t with_belt = !play.belt || (play.belt == 1) == (play.face != 0);

    play.jump_on = with_belt && (keys & (K_LEFT | K_RIGHT));
    if (!IS_WALL(TILE(ahead())))
        play.jump = 21;
}

static void stand(void)
{
    belts();
    if (play.pose_left) {
        --play.pose_left;
        play.body = play.pose;
    }
}

/* Down and fire at a door: the other level of the map. */
static uint8_t through_door(uint8_t keys)
{
    uint8_t c = at[column - 2];

    if ((c != stage->door && c != stage->door_2) || (keys & (K_DOWN | K_FIRE)) != (K_DOWN | K_FIRE))
        return 0;
    level ^= stage->level_step;
    play.body = 0x0C;
    play.legs = 5;
    arrest = 0;
    stage_clear();
    place_save();
    event = E_DOOR;
    return 1;
}

static void on_foot(uint8_t keys)
{
    uint8_t t = under;

    if (cracks(t, stage->crack + 3)) {
        crack(at, stage->crack + 3);
        start_fall();
        return;
    }
    if (!IS_FLOOR(t) && t != stage->solid_too) {
        start_fall();
        return;
    }
    stand();
    if (!boss && (keys & (K_UP | K_FIRE)) == K_UP) {    /* no jumps in the last fight */
        start_jump(keys);
        return;
    }
    if (!punch.left) {
        if (keys & K_UP)
            hold_pose(0x0A);
        if (keys & K_DOWN)
            play.legs = 0x0D;
        if (!play.belt && (keys & (K_LEFT | K_RIGHT))) {
            walk((keys & K_LEFT) ? LEFT : 0);
            if (keys & K_UP)
                hold_pose(0x0B);
        }
        rise = 0;
        if (through_door(keys))
            return;
    }
    attack_pass(keys);
}

static void die(void)
{
    static const uint8_t look[3] = { 0x17, 0x16, 0x15 };
    uint8_t n;

    if (!--dying) {
        if (boss)
            place_save();               /* he goes on where he died */
        event = E_LOST;
        return;
    }
    n = dying >= 0x14 ? 2 : dying >= 0x0C ? 1 : 0;
    play.legs = look[n];
    play.body = NONE;
    if (play.face)
        play.x = n == 2 ? 0x34 : 0x2C;
}

/* A field that turns the player round and takes time. */
static uint8_t turned_back(void)
{
    if ((play.cam_x & 7) != 4 || at[-2] != stage->one_way)
        return 0;
    late = 30;
    play.jump = 0;
    play.ticks = 1;
    play.face ^= LEFT;
    move_y(-2);
    sound_ask(12);
    return 1;
}

void player_pass(uint8_t keys)
{
    moved_x = moved_y = 0;
    if (play.swap_left && !--play.swap_left)
        play.swapped = 0;
    if (dying && !play.jump && !play.up && !play.down) {
        die();
        return;
    }
    play.body = 0x0C;
    play.legs = 5;
    if (stage_n == 3) {
        if (mines_hit() || hangs(keys))
            return;
        if (hanging && play.jump) {     /* nothing under him counts yet */
            jumping();
            return;
        }
        hooks_wind();
        rail_step(at);
    }
    if (at[-1] == stage->swap) {
        play.swapped = 1;
        play.swap_left = 250;
    }
    if (!play.safe && (at[-1] == stage->deadly || at[-2] == stage->deadly)) {
        dying = 24;
        return;
    }
    if (turned_back()) {
        attack_pass(keys);
        return;
    }
    if (play.jump)
        jumping();
    else if (play.up) {
        --play.up;
        ride(-4);
        if (!play.up)
            place_save();
    } else if (play.down) {
        if (!--play.down)
            rise = 0;
        ride(4);
    } else if (use_lift(keys))
        return;
    else if (play.crouch) {
        --play.crouch;
        if (play.crouch) {
            play.legs = 0x0D;
            return;
        }
        play.legs = 0x0D;
    } else if (play.fall)
        falling();
    else
        on_foot(keys);
}
