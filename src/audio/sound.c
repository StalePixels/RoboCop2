/* Both players, 50 times a second. Each has a chip of its own, so neither stops the other. */
#include "sound.h"

void sound_open(void)
{
    tune_open();
    effect_open();
    sound_stop();
}

void sound_stop(void)
{
    uint8_t i;

    tune_on = effect_on = 0;
    for (i = 0; i != 3; ++i)
        ay[0][8 + i] = ay[1][8 + i] = 0;
}

void sound_step(void)
{
    effect_step();
    tune_step();
    effect_out();
}
