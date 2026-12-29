/* The sound chips of the Next against the players, compiled for this computer.
 * usage: chips BANK7 CHIPS_TXT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/audio/sound.h"

static unsigned char bank7[16384];
static int hx(const char *s, int i) { char t[3] = { s[2 * i], s[2 * i + 1], 0 }; return (int)strtol(t, 0, 16); }

int main(int n, char **v)
{
    char line[256]; FILE *f; int a, i, c, tune = -1, effect = -1, good = 0, bad = 0, shown = 0, step = 0, tunes = 0, effects = 0, silent = 1;
    if (n < 3 || !(f = fopen(v[1], "rb")) || fread(bank7, 1, 16384, f) != 16384) return 2;
    fclose(f);
    sound_data = bank7; sound_open();
    if (!(f = fopen(v[2], "r"))) return 2;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "T %d", &a) == 1) { if (a < 5 || a == 0xFE) tune = a; continue; }
        if (sscanf(line, "E %d", &a) == 1) { if (a < 16) effect = a; continue; }
        if (line[0] != 'R') continue;
        if (tune >= 0) { sound_stop(); if (tune != 0xFE) tune_start((uint8_t)tune), ++tunes; tune = -1; }
        if (effect >= 0) { effect_start((uint8_t)effect); effect = -1; ++effects; }
        sound_step(); ++step;
        for (c = 0, a = 0; c < 2; ++c)
            for (i = 0; i < 11; ++i)
                if (hx(line + 2, 14 * c + i) != ay[c][i]) { a = 1; if (shown++ < 14) printf("step %d chip %d register %d: here %02x, on the Next %02x\n", step, c + 1, i, ay[c][i], hx(line + 2, 14 * c + i)); }
        if (effect_on && (hx(line + 2, 14 + 12) != effect_env || hx(line + 2, 14 + 13) != effect_shape)) { a = 1; if (shown++ < 14) printf("step %d: envelope of the effect\n", step); }
        if (a) ++bad; else ++good;
        silent &= !tune_on && !effect_on;
    }
    printf("%d steps on the chips the same, %d different, %d tunes, %d effects%s\n", good, bad, tunes, effects, silent ? ", NOTHING PLAYED" : "");
    return bad || silent;
}
