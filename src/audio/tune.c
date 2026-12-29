/* Tunes: three voices, each with a list of patterns. */
#include "sound.h"

#define AT(a)       (sound_data + ((a) - 0xC000U))
#define WORD(p)     ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

#define TUNES       0xC976U             /* 7 bytes: tempo, three lists */
#define NOTES       0xC495U
#define ARPEGGIOS   0xC555U             /* offsets from their own place */
#define ENVELOPES   0xC5BDU
#define PATTERNS    0xC999U

/* doing */
#define D_ODD       0x01
#define D_DRUM      0x02                /* every second step is noise */
#define D_SLIDE     0x04
#define D_BEND      0x08
#define D_NOTE      0x20
#define D_BEND_UP   0x80
/* vibrato */
#define V_DOWN      0x20
#define V_ON        0x40
#define V_ALL       0x80

typedef struct {
    uint8_t doing;
    const uint8_t *at;                  /* in the pattern */
    const uint8_t *list, *list_start, *list_again;
    uint8_t list_times;
    uint8_t transpose;
    uint8_t wait, length, length_given;
    uint8_t note, volume, env_volume;
    const uint8_t *arp, *arp_at;
    const uint8_t *env, *env_at;
    uint8_t env_rate, env_wait;
    int16_t slid;
    int8_t slide;
    uint8_t slide_wait;
    uint8_t vibrato, vib_step, vib_depth, vib_at;
    uint8_t noisy;                      /* its notes set the noise */
    uint8_t click;                      /* noise in the first step of a note */
    uint8_t new_pattern;
    uint8_t bits;                       /* its bits of the mixer */
} voice_t;

static voice_t voices[3];
static uint8_t tempo, tempo_left, transpose_all, tones, noise_base, mixer;

const uint8_t *sound_data;
uint8_t ay[2][AY_REGS];
uint8_t tune_on;

void tune_start(uint8_t n)
{
    static const uint8_t bits[3] = { 0x09, 0x12, 0x24 };
    const uint8_t *t = AT(TUNES) + 7 * n;
    voice_t *v = voices;
    uint8_t i;

    tempo = *t++;
    for (i = 0; i != 3; ++i, ++v, t += 2) {
        v->transpose = v->list_times = 0;
        v->wait = 1;
        v->doing = v->vibrato = v->click = 0;
        v->list = v->list_start = AT(WORD(t));
        v->new_pattern = 1;
        v->bits = bits[i];
    }
    transpose_all = 0;
    tempo_left = tune_on = 1;
}

static void next_pattern(voice_t *v)
{
    const uint8_t *p = v->list;
    uint8_t c;

    v->new_pattern = 0;
    for (;;) {
        if (v->list_times) {
            if (--v->list_times)
                p = v->list_again;
        } else
            v->transpose = 0;
        /* the marks before a pattern keep the transposition */
        for (;;) {
            c = *p++;
            if (!(c & 0x80)) {
                v->list = p;
                v->at = AT(WORD(AT(PATTERNS) + 2 * c));
                return;
            }
            if (c == 0xFF)
                v->transpose = *p++;
            else if (c == 0xFE) {
                v->list_times = *p++;
                v->list_again = p;
            } else if (c == 0xFC)
                p = AT(WORD(p));
            else
                break;
        }
        p = v->list_start;              /* 0xFD: from the start */
    }
}

static void set_length(voice_t *v)
{
    v->wait = v->length_given ? *v->at++ : v->length;
    if (v->click)
        v->click = 0xFF;
}

/* `with` where `bits` has a 1, and `old` elsewhere. */
static uint8_t mix(uint8_t old, uint8_t with, uint8_t bits)
{
    return ((with ^ old) & bits) ^ old;
}

/* The next note of a voice. Returns 1 when the tune has ended. */
static uint8_t next_note(voice_t *v)
{
    uint8_t c;
    const uint8_t *p;

    v->doing = 0;
    if (v->new_pattern)
        next_pattern(v);
    for (;;) {
        c = *v->at++;
        if (!(c & 0x80)) {
            v->note = c + v->transpose;
            if (v->noisy & 1)
                noise_base = v->note;
            v->arp_at = v->arp;
            v->env_at = v->env;
            v->volume = v->env_volume = *v->env;
            v->env_wait = v->env_rate;
            v->doing |= D_NOTE;
            set_length(v);
            return 0;
        }
        if (c >= 0xE0) {                /* an envelope: its rate is the byte before it */
            v->env = AT(WORD(AT(ENVELOPES) + 2 * (uint8_t)(c - 0xE0)));
            v->env_rate = v->env[-1];
            continue;
        }
        if (c >= 0xB0) {
            p = AT(ARPEGGIOS) + (uint8_t)(c - 0xB0);
            v->arp = v->arp_at = p + *p;
            continue;
        }
        switch (c) {
        case 0x80:                      /* silence */
            v->volume = 0;
            v->doing &= (uint8_t)~D_NOTE;
            set_length(v);
            return 0;
        case 0x81: v->vibrato = 0; break;
        case 0x82: v->vibrato = V_ON; break;
        case 0x83: v->vibrato = V_ON | V_ALL; break;
        case 0x84:
            v->slid = 0;
            v->slide = (int8_t)*v->at++;
            v->doing |= D_SLIDE;
            v->slide_wait = *v->at++;
            break;
        case 0x86: v->doing |= D_BEND_UP; /* fall through */
        case 0x85: v->doing |= D_BEND; break;
        case 0x87: next_pattern(v); break;
        case 0x88:
            v->vib_step = *v->at++;
            v->vib_depth = v->vib_at = *v->at++;
            break;
        case 0x89: transpose_all = *v->at++; break;
        case 0x8A: tones = mix(tones, v->bits & 0x38, v->bits); v->noisy = 0; break;
        case 0x8B: tones = mix(tones, v->bits & 0x07, v->bits); v->noisy = 1; break;
        case 0x8C: tones &= (uint8_t)~v->bits; v->noisy = 1; break;
        case 0x8D: v->doing |= D_DRUM; break;
        case 0x8E: return 1;
        case 0x8F:                      /* the note goes on */
            v->doing &= (uint8_t)~D_NOTE;
            set_length(v);
            return 0;
        case 0x90: v->click = 0xFF; break;
        case 0x91: v->click = 0; break;
        case 0x92: v->length_given = 1; break;
        case 0x93: v->length = *v->at++; v->length_given = 0; break;
        default: break;
        }
    }
}

/* One step of a voice: volume, pitch and mixer. */
static void voice_step(voice_t *v, uint8_t n)
{
    uint8_t a, b, twice, how = v->doing;
    uint16_t period;
    int16_t d;

    if (how & D_NOTE) {
        if (v->env_wait--)
            ;
        else {
            v->env_wait = v->env_rate;
            if (!(v->env_at[1] & 0x80))
                v->env_volume = *++v->env_at;
        }
        v->volume = v->env_volume;
    }
    a = *v->arp_at++;
    if (a & 0x80) {
        v->arp_at = v->arp;
        a &= 0x7F;
    }
    twice = (uint8_t)(a + v->note + transpose_all) << 1;
    period = WORD(AT(NOTES) + twice);

    if (v->vibrato & V_ON) {
        b = v->vib_depth << 1;
        a = v->vib_at;
        if (!(v->vibrato & V_ALL) || !(how & D_ODD)) {
            if (v->vibrato & V_DOWN) {
                a += v->vib_step;
                if (a >= b) {
                    v->vibrato &= (uint8_t)~V_DOWN;
                    a = b;
                }
            } else if (a < v->vib_step) {
                v->vibrato |= V_DOWN;
                a = 0;
            } else
                a -= v->vib_step;
            v->vib_at = a;
        }
        b >>= 1;
        d = (int16_t)a - b;
        /* a low note has a long period, and swings more */
        a = twice + 0xA0;
        if (twice < 0x60)
            do {
                d <<= 1;
                a += 0x18;
            } while (a >= 0x18);
        period += d;
    }

    how ^= D_ODD;
    v->doing = how;
    if (how & D_SLIDE) {
        if (v->slide_wait != 1)
            --v->slide_wait;
        else {
            v->slid += v->slide;
            period += v->slid;
        }
    }
    a = tones;
    if ((how & (D_ODD | D_DRUM)) == (D_ODD | D_DRUM)) {
        ay[0][6] = noise_base ^ 8;
        a = 7;
    }
    mixer = mix(mixer, a, v->bits);
    if (v->click & 0x80) {
        v->click &= 0x7F;
        mixer &= (uint8_t)~(v->bits & 0x38);
        ay[0][6] = 0x41;
    }
    ay[0][2 * n] = (uint8_t)period;
    ay[0][2 * n + 1] = (uint8_t)(period >> 8);
    ay[0][8 + n] = v->volume;
}

void tune_step(void)
{
    voice_t *v = voices;
    uint8_t i;

    if (!tune_on)
        return;
    ay[0][6] = noise_base;
    if (!--tempo_left) {
        for (i = 0; i != 3; ++i, ++v) {
            if (!--v->wait) {
                if (next_note(v)) {
                    sound_stop();
                    return;
                }
            } else if (v->doing & D_BEND)
                v->note += (v->doing & D_BEND_UP) ? 1 : -1;
        }
        tempo_left = tempo;
    }
    for (i = 0; i != 3; ++i)
        voice_step(voices + i, i);
    ay[0][7] = mixer;
}

/* The state that the data of the disk has before the first tune. */
void tune_open(void)
{
    static const uint16_t from[3] = { 0xC05A, 0xC081, 0xC0A8 };
    const uint8_t *p;
    voice_t *v = voices;
    uint8_t i;

    for (i = 0; i != 3; ++i, ++v) {
        p = AT(from[i]);
        v->arp = AT(WORD(p + 9));
        v->arp_at = AT(WORD(p + 11));
        v->env = AT(WORD(p + 20));
        v->env_at = AT(WORD(p + 22));
        v->env_rate = p[15];
        v->length = p[17];
        v->length_given = p[36];
        v->noisy = p[30];
        v->vib_depth = p[26];
        v->vib_step = p[27];
        v->vib_at = p[28];
        v->note = p[18];
        v->volume = p[19];
        v->env_volume = p[24];
        v->slide = (int8_t)p[13];
        v->slide_wait = p[14];
    }
    /* An index, and not *AT(0xC447): zsdcc keeps only the low 8 bits of an offset that is written as a
     * subtraction, when it reads through a pointer variable plus that offset. */
    tones = sound_data[0x447];          /* C447 */
    noise_base = sound_data[0x0DD];     /* C0DD */
    mixer = sound_data[0x483];          /* C483 */
    tune_on = 0;
}
