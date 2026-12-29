/* Runs each recorded pass again and compares. usage: replay FILE LO HI (replay.py) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/game.h"
#include "../../src/rules/rules.h"

uint8_t keys, new_place, code_given;
extern uint16_t chance_seed;
#pragma pack(push, 8)                   /* the state is packed as on the Next, this table is not */
static struct { const char *name; int at, size, pointer; void *here; } table[] = {
#include "table.h"
};
#pragma pack(pop)
#define VARS (int)(sizeof table / sizeof *table)
static unsigned char ram[65536 + 256], before[65536], after[65536], page_after[8192];

static void *real(int v) { return v ? ram + v : 0; }

int main(int n, char **v)
{
    FILE *f; int lo, hi, i, k, pass = 0, bad = 0, shown = 0;
    if (n < 4 || !(f = fopen(v[1], "rb"))) return 2;
    lo = atoi(v[2]); hi = atoi(v[3]);
    while (fread(before + lo, 1, (size_t)(hi - lo), f) == (size_t)(hi - lo) && fread(ram + 0x4000, 1, 8192, f) == 8192
           && fread(after + lo, 1, (size_t)(hi - lo), f) == (size_t)(hi - lo) && fread(page_after, 1, 8192, f) == 8192) {
        int wrong = 0;
        for (i = 0; i < VARS; ++i) {
            const unsigned char *b = before + table[i].at;
            if (!strcmp(table[i].name, "punch")) { punch.left = b[0]; punch.high = b[1]; punch.cell = real(b[2] | b[3] << 8); punch.entry = b[4]; }
            else if (table[i].pointer) *(void **)table[i].here = real(b[0] | b[1] << 8);
            else memcpy(table[i].here, b, (size_t)table[i].size);
        }
        rules_run();
        for (i = 0; i < VARS; ++i) {
            const unsigned char *a = after + table[i].at, *h = table[i].here; unsigned char p[5];
            if (table[i].pointer) continue;
            if (!strcmp(table[i].name, "punch")) { int c = punch.cell ? (int)(punch.cell - ram) : 0; p[0] = punch.left; p[1] = punch.high; p[2] = (unsigned char)c; p[3] = (unsigned char)(c >> 8); p[4] = punch.entry; h = p; }
            for (k = 0; k < table[i].size; ++k)
                if (a[k] != h[k]) { wrong = 1; if (shown++ < 24) printf("pass %d %s + %d: here %02x, on the Next %02x\n", pass, table[i].name, k, h[k], a[k]); }
        }
        for (k = 0; k < 8192; ++k) if (page_after[k] != ram[0x4000 + k]) { wrong = 1; if (shown++ < 24) printf("pass %d memory %04x: here %02x, on the Next %02x\n", pass, 0x4000 + k, ram[0x4000 + k], page_after[k]); }
        bad += wrong; ++pass;
    }
    printf("%d passes on the Next, %d different\n", pass, bad);
    return bad || !pass;
}
