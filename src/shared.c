/* What more than one bank calls: the score, the wish for a sound, and the clock. */
#include "rules/rules.h"

void score_add(uint16_t bcd)
{
    uint8_t i = 4, carry = 0, lo, hi, add;

    do {
        --i;
        add = i == 3 ? (uint8_t)bcd : i == 2 ? (uint8_t)(bcd >> 8) : 0;
        lo = (score[i] & 15) + (add & 15) + carry;
        carry = lo > 9;
        if (carry)
            lo -= 10;
        hi = (score[i] >> 4) + (add >> 4) + carry;
        carry = hi > 9;
        if (carry)
            hi -= 10;
        score[i] = (uint8_t)(hi << 4) | lo;
    } while (i);
}

/* The first sound that is asked for in a pass plays. */
void sound_ask(uint8_t n)
{
    if (sound_wanted == NONE)
        sound_wanted = n;
}

static void second_less(void)
{
    if (play.clock[2] != '0') {
        --play.clock[2];
        return;
    }
    if (play.clock[1] == '0' && play.clock[0] == '0') {
        play.time_up = 1;               /* and 0:00 stays */
        return;
    }
    play.clock[2] = '9';
    if (play.clock[1] != '0') {
        --play.clock[1];
        return;
    }
    play.clock[1] = '5';
    --play.clock[0];
}

/* A pick-up gives a second for each pass, and a hit takes one, for as long as it lasts. */
void clock_pass(void)
{
    if (early) {
        --early;
        if (play.clock[0] == '9')
            return;
        if (play.clock[2] != '9') {
            ++play.clock[2];
            return;
        }
        play.clock[2] = '0';
        if (play.clock[1] != '5') {
            ++play.clock[1];
            return;
        }
        play.clock[1] = '0';
        ++play.clock[0];
        return;
    }
    if (--play.ticks)
        return;
    play.ticks = 17;
    if (late) {
        --late;
        play.ticks = 1;
    }
    second_less();
}
