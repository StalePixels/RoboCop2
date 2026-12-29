/* Start-up, the course of a game, and the loop of a platform stage. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game.h"
#include "rules/rules.h"

#define PASS        18                  /* a pass is 3/50 s: 3 frames of 6 at 50 Hz, 3.6 of 5 at 60 */
#define ORIG_2      50                  /* the original's bank 2 */
#define TIMES       0x1C89U             /* its times: 3 digits for each stage */
#define CHEAT_KEYS  0x1099U             /* six keys that turn the cheat on */
#define KEY_SETS    0x1B00U             /* in bank 5, page 48: the keys as they are defined */

/* how a stage ends */
#define R_WON       0
#define R_NO_LIFE   1
#define R_NO_TIME   2

cut_t cuts[CODES];
uint8_t slot_of[TILES_MAX];
volatile uint8_t frames;
uint8_t keys, part, new_place;
volatile uint8_t ask_tune = NO_SOUND, ask_effect = NO_SOUND, tune_plays;
uint8_t is_60hz;

/* bank front */
uint8_t message, game_over, game_goes_on, continues, outcome;
uint8_t scratch[256];
uint8_t range_sizes_here[88], range_order_here[208];
uint8_t code_view[7], code_given;
uint8_t control[12];                    /* the menu takes them from the original */
uint8_t use_stick;

static uint8_t vectors[63];

static void on_frame(void)
{
    ++frames;
    sp_far8(sound_frame, PAGE_AUDIO);
}

static uint8_t is_down(uint8_t n)
{
    return !(z80_inp(((uint16_t)control[2 * n] << 8) | 0xFE) & control[2 * n + 1]);
}

/* The moves of the player: K_* of rules.h. */
uint8_t keys_now(void)
{
    static const uint8_t move[5] = { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_FIRE };
    static const uint8_t stick[5] = { 0x08, 0x04, 0x02, 0x01, 0x10 };
    uint8_t i, k = 0, joy = use_stick ? z80_inp(0x1F) : 0;

    for (i = 0; i != 5; ++i)
        if (use_stick ? joy & stick[i] : is_down(i))
            k |= move[i];
    return k;
}

void clock_open(void)
{
    uint8_t i;

    for (i = 0; i != 3; ++i)
        play.clock[i] = sp_peek(TIMES + 3 * stage_n + i, ORIG_2);
    play.ticks = 17;
    play.time_up = 0;
}

static void any_key(uint8_t down)
{
    while (((z80_inp(0x00FE) & 0x1F) != 0x1F) != down)
        ;
}

static void pause_game(void)
{
    any_key(0);
    any_key(1);
    any_key(0);
}

/* The original's cheat: with its six keys defined, G, T and I together end the stage. */
static uint8_t cheats(void)
{
    uint8_t i;

    for (i = 0; i != 12; ++i)
        if (sp_peek(KEY_SETS + i, 48) != sp_peek(CHEAT_KEYS + i, ORIG_2))
            return 0;
    return !(z80_inp(0xFDFE) & 0x10) && !(z80_inp(0xFBFE) & 0x10) && !(z80_inp(0xDFFE) & 0x04);
}

static void tell(uint8_t what)
{
    message = what;
    sp_far16(message_show, SP_BANK16(BANK_FRONT));
}

static void resume(void)
{
    sp_far16(view_resume, SP_BANK16(BANK_VIEW));
    sp_mmu_slot_map(2, PAGE_STAGE);
    new_place = 1;
    sp_far16(view_look, SP_BANK16(BANK_VIEW));
}

/* The picture closes and opens at a door, and the clock goes on. */
static void through_door(void)
{
    uint8_t i;

    ask_effect = 14;
    for (i = 0; i != 128; ++i) {
        curtain = i < 64 ? i : 127 - i;
        if (i == 64) {
            ask_effect = 15;
            new_place = 1;
            sp_far16(view_look, SP_BANK16(BANK_VIEW));
        }
        if (i & 1)
            sp_far16(view_make, SP_BANK16(BANK_VIEW));
        sp_scanline_wait(130);
        sp_far16(view_show, SP_BANK16(BANK_VIEW));
        if (i % 3 == 2 && i < 120)
            clock_pass();
    }
    curtain = 0;
}

/* What happened in a pass. Returns NONE, or how the stage ends. */
static uint8_t handle(void)
{
    switch (event) {
    case E_DOOR:
        through_door();
        break;
    case E_LOST:
        if (!lives)
            return R_NO_LIFE;
        --lives;
        break;
    case E_WON:
        return R_WON;
    case E_NO_LIFT:
        tell(M_NO_LIFT);
        resume();
        break;
    case E_WARM:
        tell(M_WARM);
        resume();
        break;
    case E_CODE:
        memcpy(code_view, codes + 7 * (uint8_t)(play.cam_y >> 6), 7);
        tell(M_CODE);
        resume();
        sp_far16(rules_code, SP_BANK16(BANK_RULES));
        break;
    default:
        break;
    }
    if (play.time_up)
        return R_NO_TIME;
    return cheats() ? R_WON : NONE;
}

static uint8_t stage_play(void)
{
    uint8_t seen, now, r;

    sp_far16(stage_open, SP_BANK16(BANK_VIEW));
    sp_mmu_slot_map(2, PAGE_STAGE);
    sp_far16(rules_open, SP_BANK16(BANK_RULES));
    clock_open();
    curtain = 0;
    new_place = 1;
    sp_far16(view_look, SP_BANK16(BANK_VIEW));
    part = 0;
    seen = frames;
    for (;;) {
        sp_far16(view_make, SP_BANK16(BANK_VIEW));
        while (frames == seen)
            ;
        sp_scanline_wait(130);
        sp_far16(view_show, SP_BANK16(BANK_VIEW));
        now = frames;
        part += (uint8_t)((uint8_t)(now - seen) > 3 ? 3 : now - seen) * (is_60hz ? 5 : 6);
        seen = now;
        while (part >= PASS) {
            part -= PASS;
            if (is_down(5))
                pause_game();
            keys = keys_now();
            sound_wanted = NO_SOUND;
            sp_far16(rules_run, SP_BANK16(BANK_RULES));
            if (sound_wanted != NO_SOUND)
                ask_effect = sound_wanted;
            sp_far16(view_look, SP_BANK16(BANK_VIEW));
            r = handle();
            if (r != NONE)
                return r;
            if (event)
                seen = frames;
        }
    }
}

/* All stages in order. The player loses, or sees the end. */
static void game_play(void)
{
    uint8_t r;

    memset(score, 0, sizeof score);
    lives = 3;
    continues = 1;
    memset(play.clock, '0', sizeof play.clock);
    arrests = stage_n = weak_aim = weak_turn = 0;
    for (;;) {
        ammo[1] = ammo[2] = ammo[3] = gun = 0;
        tell(M_ORDERS);
        switch (stage_n) {
        case 1:
        case 4:
            sp_far16(puzzle_play, SP_BANK16(BANK_FRONT));
            r = R_WON;                  /* the game goes on, with or without the memory */
            break;
        case 2:
        case 5:
            sp_far16(range_play, SP_BANK16(BANK_FRONT));
            r = R_WON;
            break;
        default:
            r = stage_play();
            outcome = 1;
            break;
        }
        if (r != R_WON) {
            tell(r == R_NO_LIFE ? M_LOST : M_LATE);
            if (!game_goes_on)
                return;
            memset(score, 0, sizeof score);
            lives = 3;
            continue;
        }
        tell(M_WON);
        if (stage_n % 3 == 0)
            ++lives;
        if (++stage_n == 7) {
            tell(M_ENDING);
            return;
        }
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    is_60hz = (ZXN_READ_REG(REG_PERIPHERAL_1) & 0x04) != 0;
    if (sp_far16(data_load, SP_BANK16(BANK_VIEW)))
        for (;;)
            ;                           /* the card has failed since the start-up */
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), on_frame);
    for (;;) {
        sp_far16(menu_run, SP_BANK16(BANK_FRONT));
        game_play();
        game_over = 1;
    }
}
