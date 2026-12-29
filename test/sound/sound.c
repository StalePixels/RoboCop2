/* The sound players against the original's registers. usage: sound BANK7 STATE_TXT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/audio/sound.h"

static unsigned char bank7[16384];
static int hx(const char *s, int i) { char t[3] = { s[2 * i], s[2 * i + 1], 0 }; return (int)strtol(t, 0, 16); }

int main(int n, char **v)
{
    char line[256]; FILE *f; int a, i, step = 0, good = 0, bad = 0, shown = 0, waiting = 0, tunes = 0, effects = 0;
    if (n < 3 || !(f = fopen(v[1], "rb")) || fread(bank7, 1, 16384, f) != 16384) return 2;
    fclose(f);
    sound_data = bank7; sound_open();
    if (!(f = fopen(v[2], "r"))) return 2;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == 'R') {
            const char *r = line + 2; int on = hx(r, 23), fx = hx(r, 24), wrong = 0;
            if (waiting && (on || fx)) {        /* what the last step has left */
                for (i = 0; on && i < 11; ++i) {
                    int want = hx(r, i), have = ay[0][i];
                    if (fx && i != 2 && i != 3 && i != 9) continue;     /* the effect has the other two voices there */
                    if (i == 7) want &= 0x3F, have &= 0x3F;
                    if (want != have) { wrong = 1; if (shown++ < 16) printf("step %d tune register %d: ours %02x original %02x\n", step, i, have, want); }
                }
                for (i = 0; fx && i < 7; ++i) {
                    static const int where[7] = { 12, 13, 16, 17, 18, 19, 0 };
                    static const int mine[7] = { 0, 1, 4, 5, 6, 7, 0 };
                    if (i == 6) break;
                    if (i == 5) continue;       /* the mixer has the tune's bits too */
                    if (hx(r, where[i]) != ay[1][mine[i]]) { wrong = 1; if (shown++ < 16) printf("step %d effect register %d: ours %02x original %02x\n", step, mine[i], ay[1][mine[i]], hx(r, where[i])); }
                }
                if (wrong) ++bad; else ++good;
            }
            sound_step(); ++step; waiting = 1;
        } else if (sscanf(line, "T %d", &a) == 1) { tune_start((uint8_t)a); effect_on = 0; waiting = 0; ++tunes; }
        else if (sscanf(line, "E %d", &a) == 1) { effect_start((uint8_t)a); waiting = 0; ++effects; }
        else if (line[0] == 'X') { sound_stop(); waiting = 0; }
    }
    printf("%d steps the same, %d different, %d tunes, %d effects\n", good, bad, tunes, effects);
    return bad != 0;
}
