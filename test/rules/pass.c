/* Whole passes of a platform stage against the original's log (test/state.lua). Each pass
 * starts from the original's state, so one fault shows once.
 * usage: pass FLAT BANK4 STATE_TXT   FLAT: 65536 bytes at the start of the stage */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

static unsigned char ram[65536], next_map[4096], bank4[16384], world[65536 + 4096], spawn_copy[600];
#define ours (world + 0xE800)
uint8_t keys;
static char st[4096], ex[64], pressed[16], line[65536];
static hook_t hang[25];
static unsigned spawn_at; static int cells;
static char hs[800], hs_next[800];
static unsigned on, punch_hl, punch_do, step;
static unsigned char dice[SOURCES];
static char gs[64], gs_next[64];
static int pass, n_bad, n_good, n_skip, wrong, shown;

static int hx(const char *s, int a) { char b[3] = { s[2 * a], s[2 * a + 1], 0 }; return (int)strtol(b, 0, 16); }
#define B(a) hx(st, (a) - 0xA600)
#define W(a) (int16_t)(B(a) | B((a) + 1) << 8)

uint8_t new_place, code_given;
uint8_t chance(uint8_t source) { return dice[source]; }

static void same(const char *name, int i, int a, int b)
{
    if (a == b) return;
    if (shown++ < 24) printf("pass %d %s[%d]: ours %d original %d, keys %s\n", pass, name, i, a, b, pressed);
    wrong = 1;
}
#define C(name, want) same(#name, 0, (int)(name), (int)(want))

static void compare(void)
{
    int i;
    wrong = 0;
    C(play.cam_x, W(0xA90D)); C(play.cam_y, W(0xA90B)); C(play.y, B(0xA602)); C(play.face, B(0xA606));
    C(play.jump, B(0xA8EE)); C(play.fall, B(0xA8EC)); C(play.crouch, B(0xA8ED)); C(play.belt, B(0xA8D0));
    C(play.walk, B(0xA906)); C(play.up, B(0xA8EA)); C(play.down, B(0xA8EB)); C(play.legs, B(0xA600)); C(play.body, B(0xA620));
    C(play.clock[2], B(0xA8D7)); C(play.clock[1], B(0xA8D6)); C(play.ticks, B(0xA8D8)); C(punch.left, B(0xA909));
    C(energy, B(0xA8D1)); C(dying, B(0xA8DD)); C(arrests, B(0xA8CC)); C(gun, B(0xA8D9)); C(shield, B(0xA8E4)); C(boss, B(0xA917));
    if (boss) { C(boss_falls != 0, B(0xA918) != 0); C(boss_act, (B(0xA91F) - 0xE8) / 2); C(boss_ready, B(0xA921)); C(boss_push, B(0xA922)); C(boss_leap, B(0xA923)); C(boss_gun, B(0xA91C)); }
    C(place.cam_x, W(0xA8C2)); C(place.cam_y, W(0xA8C0)); C(place.level, B(0xA8C5)); C(blast, hx(ex, 12)); C(gate, B(0xA913)); C(bits, B(0xA911)); C(late, B(0xA8E7)); C(early, B(0xA8E6)); C(play.lifts_on, B(0xA901)); C(play.safe, B(0xA902)); C(level, B(0xA8DA)); C(rise, hx(ex, 2)); C(play.x, B(0xA601)); C(play.clock[0], B(0xA8D5));
    for (i = 0; i < 4; ++i) same("score", i, score[i], B(0xA8C7 + i));
    for (i = 0; i < cells; ++i) same("map", i, ours[i], ram[0xE800 + i]);
    /* the last explosions are at random places */
    for (i = 0; !finale && i < SHOTS + MEN - 1; ++i) {
        thing_t *t = i < SHOTS ? shots + i : men + (i - SHOTS);
        int a = i < SHOTS ? 0xA640 + 32 * i : 0xA7C0 + 32 * (i - SHOTS);
        same("code", i, t->code, B(a));
        if (t->code == NONE) continue;
        same("x", i, t->x, B(a + 1)); same("y", i, t->y, B(a + 2)); same("dx", i, t->dx, (int8_t)B(a + 3));
        same("state", i, t->state, B(a + 8));
        if (i >= SHOTS && i < SHOTS + 6) same("face", i, t->face, B(a + 6));
        if (i >= SHOTS && !((i - SHOTS) & 1)) { same("frame", i, t->frame, B(a + 5)); same("hits", i, t->hits, B(a + 19)); same("wait", i, t->wait, B(a + 28)); }
    }
    if (wrong) ++n_bad; else ++n_good;
}

static void compare_hooks(void)
{
    int i;
    for (i = 0; i < 25; ++i) {
        const char *q = hs_next + 26 * i;
        same("hook y", i, hang[i].y, (int16_t)(hx(q, 0) | hx(q, 1) << 8)); same("hook x", i, hang[i].x, (int16_t)(hx(q, 2) | hx(q, 3) << 8));
        same("hook count", i, hang[i].count, hx(q, 4)); same("hook state", i, hang[i].state, hx(q, 12)); if (i < 4) same("hook length", i, hang[i].length, hx(q, 5));
    }
}

static int act_of(int lo, int hi)
{
    static const int at[8] = { 0x7DE3, 0x7E36, 0x7F6D, 0x7F11, 0x7F43, 0x7F58, 0x7EC6, 0x7F7F };
    int i;
    for (i = 0; i < 8; ++i) if (at[i] == (lo | hi << 8)) return i;
    return 255;
}

static void compare_boss(void)
{
    same("boss from", 0, boss_from, (int8_t)hx(gs_next, 0)); same("boss to", 0, boss_to, (int8_t)hx(gs_next, 1));
    same("boss rest", 0, boss_rest, hx(gs_next, 11)); same("finale", 0, finale, hx(gs_next, 14));
}

static void take_state(void)
{
    int g;
    if (stage_n == 6) {
        boss_from = (int8_t)hx(gs, 0); boss_to = (int8_t)hx(gs, 1);
        for (g = 0; g < 4; ++g) boss_choice[g] = (uint8_t)act_of(hx(gs, 2 + 2 * g), hx(gs, 3 + 2 * g));
        boss_count = hx(gs, 10); boss_rest = hx(gs, 11); boss_aim = hx(gs, 12); glow_turn = hx(gs, 13) & 1; finale = hx(gs, 14);
        weak_aim = hx(gs, 15); weak_turn = hx(gs, 16) & 1; boss_keep_from = (int8_t)hx(gs, 17); boss_keep_to = (int8_t)hx(gs, 18);
        boss_falls = B(0xA918); boss_gun = B(0xA91C); boss_out_left = B(0xA91D); boss_out_right = B(0xA91E);
        boss_act = (uint8_t)((B(0xA91F) - 0xE8) / 2); boss_ready = B(0xA921); boss_push = B(0xA922); boss_leap = B(0xA923);
    }
    int i, k;
    memcpy(world, ram, sizeof ram);     /* a cell outside the map reads what is there */
    play.cam_x = W(0xA90D); play.cam_y = W(0xA90B); play.x = B(0xA601); play.y = B(0xA602); play.face = B(0xA606);
    play.jump = B(0xA8EE); play.fall = B(0xA8EC); play.crouch = B(0xA8ED); play.belt = B(0xA8D0); play.walk = B(0xA906);
    play.up = B(0xA8EA); play.down = B(0xA8EB); play.lifts_on = B(0xA901); play.safe = B(0xA902);
    play.pose = B(0xA908); play.pose_left = B(0xA907); play.ticks = B(0xA8D8); play.legs = B(0xA600); play.body = B(0xA620);
    play.clock[0] = B(0xA8D5); play.clock[1] = B(0xA8D6); play.clock[2] = B(0xA8D7);
    play.swapped = B(0xA8CB) != 0; play.swap_left = B(0xA916); play.jump_on = (uint8_t)on; play.dead = 0;
    level = B(0xA8DA); energy = B(0xA8D1); dying = B(0xA8DD); shield = B(0xA8E4); arrest = B(0xA8DE); arrests = B(0xA8CC);
    late = B(0xA8E7); early = B(0xA8E6); boss = B(0xA917); body_x = B(0xA621); body_y = B(0xA622);
    punch.left = B(0xA909); punch.high = B(0xA90A); gun = B(0xA8D9); sound_wanted = NONE; punch.cell = 0;
    if (punch.left && punch_hl >= 0xE800) {
        punch.cell = map + punch_hl - 0xE800;
        for (i = 0; i < weak_count; ++i) if (weak[3 * i + 1] == (punch_do & 255) && weak[3 * i + 2] == punch_do >> 8) punch.entry = (uint8_t)i;
    }
    for (i = 0; i < 4; ++i) { ammo[i] = B(0xA8DF + i); score[i] = B(0xA8C7 + i); }
    moved_x = (int8_t)B(0xA90F) / 2; moved_y = (int8_t)B(0xA910);
    for (i = 0; i < SHOTS; ++i) for (k = 0; k < 32; ++k) ((unsigned char *)&shots[i])[k] = (unsigned char)B(0xA640 + 32 * i + k);
    for (i = 0; i < MEN; ++i) {
        unsigned e;
        for (k = 0; k < 32; ++k) ((unsigned char *)&men[i])[k] = (unsigned char)B(0xA7C0 + 32 * i + k);
        e = (unsigned)(men[i].entry[0] << 8 | men[i].entry[1]) - spawn_at;
        if (e >= sizeof spawn_copy) e = 0;
        men[i].entry[0] = (uint8_t)e; men[i].entry[1] = (uint8_t)(e >> 8);
    }
    if (stage_n == 3) {
        for (i = 0; i < 25; ++i) {
            const char *q = hs + 26 * i;
            hang[i].y = (int16_t)(hx(q, 0) | hx(q, 1) << 8); hang[i].x = (int16_t)(hx(q, 2) | hx(q, 3) << 8); hang[i].count = hx(q, 4); hang[i].length = hx(q, 5);
            hang[i].home_y = (int16_t)(hx(q, 9) | hx(q, 10) << 8); hang[i].turn = hx(q, 11); hang[i].state = hx(q, 12);
        }
        rail_off = B(0xA914); rail_turn = hx(ex, 7); hanging = hx(ex, 8); swing = hx(ex, 9); reel = hx(ex, 10); gate_moves = hx(ex, 11);
    }
    man_way = (int8_t)hx(ex, 0); spawn_flip = !(hx(ex, 1) & 1) ? 0 : 1; rise = hx(ex, 2); drop_wait = hx(ex, 3);
    drop_n = hx(ex, 4); shoot_turn = hx(ex, 5); gun_16[0] = hx(ex, 6); beam = (uint8_t)step;
    place.cam_y = W(0xA8C0); place.cam_x = W(0xA8C2); place.y = B(0xA8C4); place.level = B(0xA8C5);
    warm = B(0xA8FD) ? (uint16_t)W(0xA8FE) : 0; warm_told = B(0xA903) != 0;
    blast = hx(ex, 12); 
    for (i = 0; i < 6; ++i) if (blast && shots[i].code != NONE && !shots[i].dx && !shots[i].dy) blast_shot = (uint8_t)i;   /* the one that stands still */
    bare = B(0xA915); gate = B(0xA913); bits = B(0xA911); bits_before = B(0xA912);
}

int main(int n, char **v)
{
    static stage_t s;
    const unsigned char *p;
    static const int row[3] = { 0xFB75, 0xFB9A, 0xFBBF }, sp[3] = { 0x7185, 0x7395, 0x7401 }, sn[3] = { 0x58, 0x12, 2 }, wk[3] = { 0x7A25, 0x7A43, 0x7A52 }, wn[3] = { 10, 5, 1 }, ml[3] = { 0xDC0, 0xEA0, 0xF80 };
    int s3;
    FILE *f;
    double t, dt;
    int have = 0, moved = 0;
    if (n < 5) return 2;
    stage_n = (uint8_t)atoi(v[4]); s3 = stage_n / 3; p = ram + row[s3]; spawn_at = (unsigned)sp[s3]; cells = ml[s3];
    if ( !(f = fopen(v[1], "rb")) || fread(ram, 1, 65536, f) != 65536) return 2;
    fclose(f);
    if (!(f = fopen(v[2], "rb")) || fread(bank4, 1, 16384, f) != 16384) return 2;
    fclose(f);
    memcpy(&s, p, 9); s.to_left = (int16_t)(p[9] | p[10] << 8); s.to_right = (int16_t)(p[11] | p[12] << 8);
    s.deadly = p[13]; s.one_way = p[14]; memcpy(s.crack, p + 15, 6);
    s.belt_left = p[21]; s.belt_left_end = p[22]; s.belt_right = p[23]; s.belt_right_end = p[24]; s.swap = p[25];
    s.switch_off = p[26]; s.switch_on = p[27]; s.target = p[28]; s.warm_a = p[29]; s.warm_b = p[30]; s.cold_a = p[31]; s.cold_b = p[32]; s.warm_step = p[33]; s.door_2 = p[36];
    switch_list_on = ram + 0xBBCF; switch_list_off = ram + 0xBC51; map_size = 0xF80;
    stage = &s; jump_steps = (const int8_t *)ram + 0xFC2A; map = ours; column = (uint8_t)(32 + 16 * s3); gun_table = ram + 0xFD82;
    weak = ram + wk[s3]; weak_count = (uint8_t)wn[s3]; beam_tiles = ram + 0x92C6; bank0 = ram + 0xF780; moves = ram + 0x98D4;
    sprite_sizes = bank4; drops = ram + 0xA0B0; gun_ammo = ram + 0xA0F5;
    memcpy(spawn_copy, ram + sp[s3], 6 * (size_t)sn[s3]); spawns = spawn_copy; spawn_count = (uint8_t)sn[s3]; hooks = &hang[0]; mines = &hang[4]; codes = ram + 0x9ACA; crowd = ram + 0xA2AF; glow_cells = ram + 0x5B8F; for (s3 = 0; s3 < 7; ++s3) codes[7 * s3] = 1;
    if (!(f = fopen(v[3], "r"))) return 2;
    while (fgets(line, sizeof line, f)) {
        unsigned a, b; int len;
        if (line[0] == 'M') {
            char *q = line + 1;
            while (sscanf(q, " %x=%x%n", &a, &b, &len) == 2) { next_map[a - 0xE800] = (unsigned char)b; q += len; }
        } else if (line[0] == 'G') sscanf(line, "G %63s", gs_next);
        else if (line[0] == 'H') sscanf(line, "H %799s", hs_next);
        else if (line[0] == 'T') moved = 1;
        else if (line[0] == 'K') sscanf(line, "K %15s", pressed);
        else if (line[0] == 'R' && sscanf(line, "R %x %x", &a, &b) == 2) {
            static const unsigned from[9] = { 0x7415, 0x7B92, 0xB8DB, 0x748C, 0x7DF2, 0x7E98, 0x7F4C, 0x7F61, 0 };
            int d;
            for (d = 0; d < 9; ++d) if (a == from[d] || (d == 3 && a == 0x74A1)) dice[d] = (unsigned char)b;
        }
        else if (line[0] == 'P') {
            if (have) {                 /* the pass that has just ended: from the old state */
                uint8_t k = 0;
                take_state();
                if (strchr(pressed, 'O')) k |= K_LEFT;
                if (strchr(pressed, 'P')) k |= K_RIGHT;
                if (strchr(pressed, 'Q')) k |= K_UP;
                if (strchr(pressed, 'A')) k |= K_DOWN;
                if (strchr(pressed, 'M')) k |= K_FIRE;
                rules_pass(k);
                if (event == E_LOST) { life_start(); --shield; }
                if (event == E_DOOR)    /* the picture closes and opens: 4 x 32 frames */
                    for (k = 0; k < 40; ++k) clock_pass();
            }
            if (have && stage_n == 3 && !moved) compare_hooks();
            if (have && stage_n == 6 && !moved && boss) compare_boss();
            memcpy(hs, hs_next, sizeof hs); memcpy(gs, gs_next, sizeof gs);
            memcpy(ram + 0xE800, next_map, sizeof next_map);
            if (sscanf(line, "P %d %lf %lf %4000s %x %x %x %x %60s", &pass, &t, &dt, st, &on, &punch_hl, &punch_do, &step, ex) != 9) break;
            /* the loader has damaged the original's routine for these pick-ups: docs/map.md */
            if (have && men[PICK_UP].code != NONE && men[PICK_UP].state == 2 && (men[PICK_UP].code < 0xA8 || men[PICK_UP].code >= 0xBC)) { moved = 1; ++n_skip; }
            if (have && !moved) compare();
            have = 1; moved = 0;
        }
    }
    printf("%d passes the same, %d different, %d skipped (damaged pick-up code)\n", n_good, n_bad, n_skip);
    return n_bad != 0;
}
