/* The puzzle and the range against the original's log (test/games/state.lua). Each pass
 * starts from the original's state. usage: games BANK3 STATE_TXT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/games/games.h"

static unsigned char bank3[16384];
static char line[8192], a[1024], b[64], c[16], a2[1024], b2[64], c2[16], d[16], d2[16], pressed[16], aimed[16];
static int pass, good, bad, wrong, shown;
uint8_t keys, new_place, code_given;
uint8_t chance(uint8_t s) { return s; }
static int hx(const char *s, int i) { char t[3] = { s[2 * i], s[2 * i + 1], 0 }; return (int)strtol(t, 0, 16); }
static void same(const char *n, int i, int x, int y) { if (x == y) return; if (shown++ < 20) printf("pass %d %s[%d]: ours %d original %d, keys %s\n", pass, n, i, x, y, pressed); wrong = 1; }

static uint8_t get_keys(void)
{
    uint8_t k = 0;
    if (aimed[0]) {                     /* the range reads the fire key first, and the others later */
        char *m = strchr(aimed, 'M');
        if (m) *m = '.';
        if (strchr(pressed, 'M')) k |= K_FIRE;
        strcpy(pressed, aimed);
    }
    if (strchr(pressed, 'O')) k |= K_LEFT;
    if (strchr(pressed, 'P')) k |= K_RIGHT;
    if (strchr(pressed, 'Q')) k |= K_UP;
    if (strchr(pressed, 'A')) k |= K_DOWN;
    if (strchr(pressed, 'M')) k |= K_FIRE;
    return k;
}

static void one_puzzle(void)
{
    int i; uint8_t r;
    for (i = 0; i < FIELD; ++i) { puzzle.cell[i] = (uint8_t)hx(a, i); puzzle.wait[i] = (uint8_t)hx(a, FIELD + i); }
    puzzle.y = (uint8_t)(hx(b, 0) >> 4); puzzle.x = (uint8_t)(hx(b, 1) >> 1); puzzle.ticks = (uint8_t)hx(b, 2); puzzle.time = (uint8_t)hx(b, 3);
    puzzle.round = (uint8_t)hx(b, 4); puzzle.last = puzzle.round | 3; puzzle.goals = bank3[0xE8C + 2 * puzzle.round]; puzzle.got = (uint8_t)hx(b, 7);
    puzzle.held = (uint8_t)((hx(b, 8) ? K_UP : 0) | (hx(b, 9) ? K_DOWN : 0) | (hx(b, 10) ? K_LEFT : 0) | (hx(b, 11) ? K_RIGHT : 0));
    for (i = 0; i < 4; ++i) score[i] = (uint8_t)hx(c, i);
    r = puzzle_pass(get_keys());
    wrong = 0;
    if (r == P_GO) {
        for (i = 0; i < FIELD; ++i) { same("cell", i, puzzle.cell[i], hx(a2, i)); if (puzzle.cell[i] >= CELL_BURNS) same("wait", i, puzzle.wait[i], hx(a2, FIELD + i)); }
        same("y", 0, puzzle.y, hx(b2, 0) >> 4); same("x", 0, puzzle.x, hx(b2, 1) >> 1); same("time", 0, puzzle.time, hx(b2, 3)); same("ticks", 0, puzzle.ticks, hx(b2, 2));
    } else {
        printf("pass %d: event %d, round %d, original %d\n", pass, r, puzzle.round, hx(b2, 4));
        same("round", 0, r == P_WON ? puzzle.round - 1 : puzzle.round, hx(b2, 4));
        puzzle_round(bank3 + ((bank3[0xE7C + 2 * puzzle.round] | bank3[0xE7D + 2 * puzzle.round] << 8) - 0xC000), bank3[0xE8C + 2 * puzzle.round], bank3[0xE8D + 2 * puzzle.round]);
        for (i = 0; i < FIELD; ++i) same("new cell", i, puzzle.cell[i], hx(a2, i));
        same("new x", 0, puzzle.x, hx(b2, 1) >> 1); same("new y", 0, puzzle.y, hx(b2, 0) >> 4); same("new time", 0, puzzle.time, hx(b2, 3));
    }
    for (i = 0; i < 4; ++i) same("score", i, score[i], hx(c2, i));
}

static void one_range(void)
{
    int i, k;
    range.next = (uint8_t)hx(a, 0); range.wait = (uint8_t)hx(a, 32);
    for (i = 0; i < TARGETS; ++i) {
        target_t *t = &range.target[i]; k = 1 + 6 * i;
        t->kind = (uint8_t)hx(a, k); t->x = (uint8_t)hx(a, k + 1); t->y = (uint8_t)hx(a, k + 2); t->wait = (uint8_t)hx(a, k + 3); t->step = (uint8_t)hx(a, k + 4); t->to_side = (int8_t)hx(a, k + 5);
    }
    range.y = (uint8_t)hx(b, 0); range.x = (uint8_t)hx(b, 1);
#define W(n) (uint16_t)(hx(b, n) | hx(b, (n) + 1) << 8)
    range.shots = W(2); range.enemies = W(4); range.civilians = W(6); range.came = W(8); range.missed = W(10);
    for (i = 0; i < 4; ++i) score[i] = (uint8_t)hx(c, i);
    range.shot = (uint8_t)hx(d, 0); range.shot_x = (uint8_t)hx(d, 1); range.shot_y = (uint8_t)hx(d, 2);
    range_pass(get_keys());
    wrong = 0;
    for (i = 0; i < TARGETS; ++i) {
        target_t *t = &range.target[i]; k = 1 + 6 * i;
        same("kind", i, t->kind, hx(a2, k)); if (t->kind == NONE) continue;
        same("x", i, t->x, hx(a2, k + 1)); same("y", i, t->y, hx(a2, k + 2)); same("wait", i, t->wait, hx(a2, k + 3)); same("step", i, t->step, hx(a2, k + 4));
    }
    same("next", 0, range.next, hx(a2, 0)); same("aim y", 0, range.y, hx(b2, 0)); same("aim x", 0, range.x, hx(b2, 1));
    same("shots", 0, range.shots, hx(b2, 2)); same("enemies", 0, range.enemies, hx(b2, 4)); same("civilians", 0, range.civilians, hx(b2, 6)); same("came", 0, range.came, hx(b2, 8)); same("missed", 0, range.missed, hx(b2, 10));
    for (i = 0; i < 4; ++i) same("score", i, score[i], hx(c2, i));
}

int main(int n, char **v)
{
    FILE *f; double t; int have = 0; char kind = 0, was_kind = 0;
    if (n < 3 || !(f = fopen(v[1], "rb")) || fread(bank3, 1, 16384, f) != 16384) return 2;
    fclose(f);
    range_order = bank3 + 0x32AC; range_sizes = bank3 + 0x3254;
    if (!(f = fopen(v[2], "r"))) return 2;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == 'K') { sscanf(line, "K %15s", pressed); continue; }
        if (line[0] == 'A') { sscanf(line, "A %15s", aimed); continue; }
        if (line[0] != 'Z' && line[0] != 'S') continue;
        kind = line[0];
        if (sscanf(line + 2, "%d %lf %1023s %63s %15s %15s", &pass, &t, a2, b2, c2, d2) < 5) break;
        if (have && kind == was_kind) { if (kind == 'Z') one_puzzle(); else one_range(); if (wrong) ++bad; else ++good; }
        memcpy(a, a2, sizeof a); memcpy(b, b2, sizeof b); memcpy(c, c2, sizeof c); memcpy(d, d2, sizeof d); have = 1; was_kind = kind;
    }
    printf("%d passes the same, %d different\n", good, bad);
    return bad != 0;
}
