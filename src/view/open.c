/* Loads a platform stage: the original's banks, the page of its map and tables, the sprite
 * tiles, and both Layer 2 screens. The addresses are in docs/map.md. */
#include <arch/zxn.h>
#include <z80.h>
#include <string.h>

#include "copper/copper.h"
#include "mem/mem.h"
#include "spooge.h"
#include "view.h"

/* the first page of each bank of the original, gfx/pictures.json */
#define ORIG_5      48
#define ORIG_2      50
#define ORIG_0      52
#define ORIG_4      58
#define ORIG_6      60

#define TO_AT       0x2000U             /* slot 1 */

static uint8_t copper_runs;
static uint16_t small;                  /* the next free byte for a small table */

/* Bytes of an original bank, from offset `from` in it, to page PAGE_STAGE. `to` is an
 * address as it is in play, 0x4000 and up. */
static void take(uint8_t page, uint16_t from, uint16_t to, uint16_t n)
{
    uint16_t part_n;

    sp_mmu_slot_map(1, PAGE_STAGE);
    page += (uint8_t)(from >> 13);
    from &= 0x1FFF;
    while (n) {
        part_n = 0x2000 - from;
        if (part_n > n)
            part_n = n;
        sp_mmu_slot_map(3, page++);
        memcpy((void *)(to - 0x4000U + TO_AT), (const void *)(DATA_AT + from), part_n);
        to += part_n;
        n -= part_n;
        from = 0;
    }
}

static const uint8_t *table(uint8_t page, uint16_t from, uint16_t n)
{
    uint16_t at = small;

    take(page, from, at, n);
    small += n;
    return (const uint8_t *)at;
}

static void take_tables(void)
{
    static const uint16_t map_from[3] = { 0x140C, 0x21CC, 0x306C };
    static const uint16_t map_len[3] = { 0xDC0, 0xEA0, 0xF80 };
    static const uint8_t columns[3] = { 32, 48, 64 };
    static const uint16_t stages[3] = { 0xFB75, 0xFB9A, 0xFBBF };
    static const uint16_t spawn_from[3] = { 0x3185, 0x3395, 0x3401 };
    static const uint8_t spawn_n[3] = { 0x58, 0x12, 2 };
    static const uint16_t weak_from[3] = { 0x3A25, 0x3A43, 0x3A52 };
    static const uint8_t weak_n[3] = { 10, 5, 1 };
    uint8_t s = stage_n / 3;

    small = STAGE_SMALL;
    take(ORIG_6, map_from[s], STAGE_MAP, map_len[s]);
    take(ORIG_0, 0x0A00, STAGE_BANK0, 0x7E0);
    take(ORIG_5, spawn_from[s], STAGE_SPAWNS, 6 * (uint16_t)spawn_n[s]);
    take(ORIG_4, 0x0000, STAGE_SIZES, 4 * CODES);
    map = (uint8_t *)STAGE_MAP;
    map_size = map_len[s];
    column = columns[s];
    bank0 = (const uint8_t *)STAGE_BANK0;
    stage = (const stage_t *)(STAGE_BANK0 + (stages[s] - 0xF780U));
    jump_steps = (const int8_t *)(STAGE_BANK0 + (0xFC2A - 0xF780U));
    gun_table = (const uint8_t *)(STAGE_BANK0 + (0xFD82 - 0xF780U));
    sprite_sizes = (const uint8_t *)STAGE_SIZES;
    spawns = (uint8_t *)STAGE_SPAWNS;
    spawn_count = spawn_n[s];
    weak = table(ORIG_5, weak_from[s], 3 * (uint16_t)weak_n[s]);
    weak_count = weak_n[s];
    moves = table(ORIG_2, 0x18D4, 38);
    drops = table(ORIG_2, 0x20B0, 32);
    gun_ammo = table(ORIG_2, 0x20F5, 4);
    beam_tiles = table(ORIG_2, 0x12C6, 48);
    switch_list_on = table(ORIG_2, 0x3BCF, 56);
    switch_list_off = table(ORIG_2, 0x3C51, 56);
    if (stage_n == 3) {
        hooks = (hook_t *)table(ORIG_5, 0x38E0, 13 * (HOOKS + MINES));
        mines = hooks + HOOKS;
    } else if (stage_n == 6) {
        codes = (uint8_t *)table(ORIG_2, 0x1ACA, 49);
        crowd = table(ORIG_2, 0x22AF, 68);
        glow_cells = table(ORIG_2, 0x08BE, 38);
    }
}

/* The picture of a sprite code. Some codes have none, or share one. */
static uint16_t picture_of(uint8_t code)
{
    uint16_t n;

    if (code == C_HOOK)
        return PIC_GUNMEN_HOOK;
    if (code == C_MINE)
        return PIC_GUNMEN_MINE;
    if (code == C_BURST)
        return PIC_GUNMEN_BURST;
    if (code < BIG_CODES)
        return PIC_GUNMEN_S00 + code;
    n = PIC_MEN_S38 + (code - BIG_CODES);
    if (code > 0x6B)
        --n;
    if (code > 0x7B)
        --n;
    if (code >= 0xC4)
        n -= 3;                         /* C0 to C3 are one picture */
    return n;
}

static uint8_t is_cut(uint8_t code)
{
    if (code == C_HOOK || code == C_MINE || code == C_BURST)
        return 1;
    return !HAS_COPIES(code) || code >= 0xC4 || !(code & 3);
}

/* Each picture becomes tiles of 16 x 16 with 4 bits a pixel. */
static void cut_sprites(void)
{
    pic_t pic;
    uint16_t tile = 0;
    uint8_t code, r, c, x, y, v;
    const uint8_t *from;
    uint8_t *to;

    for (code = 0; code != CODES; ++code) {
        cuts[code].rows = 0;
        if (!is_cut(code))
            continue;
        pic_get(picture_of(code), &pic);
        cuts[code].first = tile;
        cuts[code].w = (uint8_t)pic.w;
        cuts[code].h = (uint8_t)pic.h;
        cuts[code].cols = (uint8_t)(pic.w + 15) >> 4;
        cuts[code].rows = (uint8_t)(pic.h + 15) >> 4;
        sp_mmu_slot_map(3, pic.page);
        /* a picture has the colours of one group of 16 */
        from = (const uint8_t *)(DATA_AT + pic.off);
        while (*from == PIC_TRANSPARENT)
            ++from;
        cuts[code].colours = *from & 0xF0;
        for (r = 0; r != cuts[code].rows; ++r)
            for (c = 0; c != cuts[code].cols; ++c, ++tile) {
                sp_mmu_slot_map(1, PAGE_TILES + (uint8_t)(tile >> 6));
                to = (uint8_t *)(TO_AT + ((tile & 63) << 7));
                memset(to, 0x33, 128);
                for (y = 0; y != 16 && (uint8_t)(16 * r + y) < cuts[code].h; ++y) {
                    from = (const uint8_t *)(DATA_AT + pic.off + (16 * (uint16_t)r + y) * pic.w + 16 * c);
                    for (x = 0; x != 16; x += 2, from += 2, ++to) {
                        if ((uint8_t)(16 * c + x) >= cuts[code].w)
                            continue;
                        v = *to & 0x0F;
                        if (from[0] != PIC_TRANSPARENT)
                            v |= (uint8_t)(from[0] << 4);
                        else
                            v |= 0x30;
                        if (from[1] != PIC_TRANSPARENT)
                            v = (v & 0xF0) | (from[1] & 0x0F);
                        *to = v;
                    }
                }
            }
    }
}

static void clear_page(uint8_t page)
{
    sp_mmu_slot_map(1, page);
    memset((void *)TO_AT, 0, 0x2000);
}

/* Every group has pages of its own, so one load is enough for the whole game. */
void *data_load(void)
{
    static const uint8_t groups[] = { GROUP_DATA5, GROUP_PANEL, GROUP_STAGE0, GROUP_GUNMEN, GROUP_MEN, GROUP_STAGE36,
        GROUP_MESSAGE, GROUP_SCENES, GROUP_DATA3 };
    uint8_t i, r;


    for (i = 0; i != sizeof groups; ++i) {
        r = load_group(groups[i]);
        if (r != SPO_OK)
            return (void *)(uint16_t)r;
    }
    r = load_palette(SET_MEN, RPC_SELECT_SPRITES_PALETTE_0);
    if (r != SPO_OK)
        return (void *)(uint16_t)r;
    cut_sprites();
    return 0;
}

void *stage_open(void)
{
    pic_t pic;
    uint8_t i;

    take_tables();
    for (i = 0; i != 3; ++i) {
        pic_get((stage_n == 0 ? PIC_STAGE0_STAGE0_0 : stage_n == 3 ? PIC_STAGE36_STAGE3_0 : PIC_STAGE36_STAGE6_0) + i, &pic);
        tile_page[i] = pic.page;
    }
    return view_resume();
}

/* The hardware and both screens, at the start and after a message. */
void *view_resume(void)
{
    uint8_t i;

    sp_copper_mode(SP_COPPER_STOP);
    for (i = 0; i != 6; ++i)
        clear_page(PAGE_WORLD + i);
    world_forget();
    things_forget();
    panel_open();

    ZXN_NEXTREG(0x70, 0);               /* 256 x 192, 8 bits */
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x03);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 191);
    /* sprites only over the play area */
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 127);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, PIC_TRANSPARENT);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    /* sprites, Layer 2, ULA; sprite 0 is on top */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x41);
    z80_outp(0x123B, 0x02);
    copper_runs = 0;
    return 0;
}

void *view_look(void)
{
    things_look();
    new_place = 0;
    return 0;
}

void *view_make(void)
{
    things_place();
    world_draw();
    return 0;
}

void *view_show(void)
{
    sp_copper_load(0, copper_list, COPPER_LIST);
    if (!copper_runs) {
        copper_runs = 1;
        sp_copper_mode(SP_COPPER_FRAME);
    }
    things_send();
    panel_draw();
    return 0;
}
