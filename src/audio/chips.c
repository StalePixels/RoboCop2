/* The link to the Next: requests from the game, the time, and the sound chips. It runs in the
 * frame interrupt, in page `audio`, with the original's data in slot 7. */
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "../game.h"
#include "sound.h"

#define PAGE_DATA   62                  /* 0xC000 of the original's bank 7 */
#define TUNE_CHIP   0xFF                /* what port 0xFFFD takes to choose a chip */
#define EFFECT_CHIP 0xFE

static uint8_t sixth;                   /* at 60 Hz: every sixth frame has no step */
static uint8_t opened;

static void chip_write(uint8_t chip, const uint8_t *r)
{
    uint8_t i;

    z80_outp(0xFFFD, chip);
    for (i = 0; i != 11; ++i, ++r) {
        z80_outp(0xFFFD, i);
        z80_outp(0xBFFD, *r);
    }
}

static void chip_put(uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}

void *sound_frame(void)
{
    uint8_t old = sp_mmu_slot_get(7);
    uint8_t n;

    sp_mmu_slot_map(7, PAGE_DATA);
    if (!opened) {
        opened = 1;
        sound_data = (const uint8_t *)0xE000;
        sound_open();
        n = ZXN_READ_REG(REG_PERIPHERAL_3) | 0x02;      /* three chips */
        ZXN_WRITE_REG(REG_PERIPHERAL_3, n);
    }
    n = ask_tune;
    if (n != NO_SOUND) {
        ask_tune = NO_SOUND;
        sound_stop();
        if (n != SILENCE)
            tune_start(n);
    }
    n = ask_effect;
    if (n != NO_SOUND) {
        ask_effect = NO_SOUND;
        effect_start(n);
        z80_outp(0xFFFD, EFFECT_CHIP);
        chip_put(11, 0);
        chip_put(12, effect_env);
        chip_put(13, effect_shape);
    }
    if (++sixth != 6 || !is_60hz) {
        sound_step();
        chip_write(TUNE_CHIP, ay[0]);
        chip_write(EFFECT_CHIP, ay[1]);
        tune_plays = tune_on;
    }
    if (sixth == 6)
        sixth = 0;
    sp_mmu_slot_map(7, old);
    return 0;
}
