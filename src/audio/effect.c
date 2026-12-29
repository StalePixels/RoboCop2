/* Effects: 17 bytes each. They sound on two voices, A and C, with noise. */
#include "sound.h"

#define AT(a)       (sound_data + ((a) - 0xC000U))
#define EFFECTS     0xC814U
#define SEED        0xC972U

uint8_t effect_on, effect_env, effect_shape;

/* the fields of an effect */
#define F_TIMES     0                   /* steps of length F_LENGTH */
#define F_LENGTH    1
#define F_TONE_A    2
#define F_TONE_C    4
#define F_ENV       6
#define F_MIXER     7
#define F_SLIDE_A   8
#define F_SLIDE_C   10
#define F_WAY_A     12                  /* 0 none, above 0 the period falls, below 0 it rises */
#define F_WAY_C     13
#define F_AGAIN     14
#define F_RANDOM    15
#define F_SHAPE     16

static uint8_t now[17];
static uint8_t left;
static uint16_t tone_a, tone_c;
static uint8_t noise;
static uint8_t seed[4];

static uint16_t word(uint8_t f)
{
    return now[f] | (uint16_t)now[f + 1] << 8;
}

void effect_start(uint8_t n)
{
    const uint8_t *p = AT(EFFECTS) + 2 * n;
    uint8_t i;

    p = AT(p[0] | (uint16_t)p[1] << 8);
    for (i = 0; i != 17; ++i)
        now[i] = p[i];
    left = now[F_LENGTH];
    tone_a = word(F_TONE_A);
    tone_c = word(F_TONE_C);
    noise = (uint8_t)tone_a;
    effect_env = now[F_ENV];
    effect_shape = now[F_SHAPE];
    effect_on = 1;
}

/* A shift register of 32 bits. */
static uint8_t roll(void)
{
    uint8_t in = (uint8_t)((seed[0] & 0x48) + 0x38) >> 6 & 1;
    uint8_t i, out;

    for (i = 4; i; ) {
        --i;
        out = seed[i] >> 7;
        seed[i] = (uint8_t)(seed[i] << 1) | in;
        in = out;
    }
    return seed[0];
}

static uint16_t slide(uint16_t tone, uint8_t way, uint16_t by)
{
    if (!way)
        return tone;
    return (way & 0x80) ? tone + by : tone - by;
}

void effect_step(void)
{
    uint8_t r = roll();

    if (!effect_on)
        return;
    if (!now[F_TIMES]) {
        effect_on = 0;
        return;
    }
    --now[F_TIMES];
    if (!left) {
        if (!now[F_AGAIN])
            return;
        --now[F_AGAIN];
        left = now[F_LENGTH];
        if (!now[F_RANDOM])
            r = 0;
        tone_a = (uint8_t)(now[F_TONE_A] + r) | (uint16_t)((uint8_t)(now[F_TONE_A + 1] + r) & 15) << 8;
        tone_c = word(F_TONE_C);
    }
    --left;
    tone_a = slide(tone_a, now[F_WAY_A], word(F_SLIDE_A));
    tone_c = slide(tone_c, now[F_WAY_C], word(F_SLIDE_C));
    noise = (uint8_t)tone_a;
}

/* The registers of its chip. */
void effect_out(void)
{
    ay[1][0] = (uint8_t)tone_a;
    ay[1][1] = (uint8_t)(tone_a >> 8);
    ay[1][4] = (uint8_t)tone_c;
    ay[1][5] = (uint8_t)(tone_c >> 8);
    ay[1][6] = noise;
    ay[1][7] = now[F_MIXER] & 0x3F;
    ay[1][8] = ay[1][10] = effect_on ? 0x10 : 0;    /* the chip's own envelope */
    ay[1][9] = 0;
}

void effect_open(void)
{
    uint8_t i;

    for (i = 0; i != 4; ++i)
        seed[i] = AT(SEED)[i];
    effect_on = 0;
}
