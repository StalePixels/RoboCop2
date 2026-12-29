/* The player of the original's tunes and effects (docs/map.md, "Sound"). It reads the data of
 * bank 7 and works out the registers of an AY, 50 times a second. */
#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

#define AY_REGS 12

extern const uint8_t *sound_data;       /* 0xC000 of the original's bank 7 */
extern uint8_t ay[2][AY_REGS];          /* the tune, and the effect: for a chip each */
extern uint8_t tune_on, effect_on;
extern uint8_t effect_env, effect_shape;/* registers 12 and 13 when an effect starts */

void sound_open(void);                  /* once, when the data is there */
void tune_open(void);
void tune_step(void);
void effect_step(void);
void effect_open(void);
void effect_out(void);
void tune_start(uint8_t n);
void sound_stop(void);
void effect_start(uint8_t n);
void sound_step(void);                  /* 1/50 s */

#endif
