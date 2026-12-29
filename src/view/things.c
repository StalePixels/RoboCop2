/* What moves: hardware sprites with 4-bit tiles. Pattern RAM is a cache of 128 tiles.
 * Each picture shows a place between the last two passes of the rules. */
#include <arch/zxn.h>
#include <z80.h>
#include <string.h>

#include "mem/mem.h"
#include "view.h"

#define NO_TILE     0xFFFFU
#define FAR         40                  /* a jump of more pixels is no movement */

static void look(look_t *l, uint8_t code, uint8_t face, int16_t x, uint8_t y)
{
    uint8_t native;

    l->code = NONE;
    if (code >= CODES || !cuts[code].rows)
        return;
    native = STAGE_SIZE_BYTE(code) & 0x80;
    l->mirror = face != native;
    if (HAS_COPIES(code) && l->mirror)
        x -= 6;
    l->x = x + now_cam_x;
    l->y = (y >= 0xC0 ? (int16_t)y - 256 : y) + now_cam_y - cuts[code].h + 1;
    l->code = code;
}

/* The hooks and mines of stage 3. They are on level B only. */
static void look_hooks(void)
{
    const hook_t *h = hooks;
    look_t *l = now + 2 + SHOTS + MEN;
    uint8_t i, code;

    for (i = 0; i != HOOKS + MINES; ++i, ++h, ++l) {
        if (!level) {
            l->code = NONE;
            continue;
        }
        code = i < HOOKS ? C_HOOK : h->state ? C_BURST : C_MINE;
        l->mirror = 0;
        l->x = 2 * h->x;
        l->y = h->y - 31 + h->length - cuts[code].h;
        l->code = code;
    }
}

static int16_t screen_x(uint8_t x)
{
    return x >= 0xA0 ? 2 * ((int16_t)x - 256) : 2 * (int16_t)x;
}

void things_look(void)
{
    const thing_t *t;
    look_t *l = was;
    uint8_t i, code;

    was = now;
    now = l;
    look_again = 1;
    was_cam_x = now_cam_x;
    was_cam_y = now_cam_y;
    now_cam_x = 2 * play.cam_x;
    now_cam_y = play.cam_y;
    ++flicker;
    if (shield && (flicker & 1))
        now[0].code = now[1].code = NONE;
    else {
        look(now, play.legs, play.face, 8 * (int16_t)(play.x >> 2), play.y);
        look(now + 1, play.body, play.face, 8 * (int16_t)(body_x >> 2), body_y);
    }
    l = now + 2;
    t = shots;
    for (i = 0; i != SHOTS + MEN; ++i, ++t, ++l) {
        if (i == SHOTS)
            t = men;
        code = t->code;
        if (code == NONE) {
            l->code = NONE;
            continue;
        }
        if (code >= 0x28 && code < 0x51)
            code += (t->frame >> 1) << 2;
        look(l, code, t->face & 0x80, screen_x(t->x - (t->stays ? 0 : moved_x)), t->y - moved_y);
    }
    if (stage_n == 3)
        look_hooks();
    if (new_place) {
        memcpy(was, now, sizeof looks[0]);
        was_cam_x = now_cam_x;
        was_cam_y = now_cam_y;
    }
}

/* The place between a and b. The way is short, so 8 bits are enough for it. */
static int16_t between(int16_t a, int16_t b)
{
    int16_t d = b - a;

    if (!d || d > FAR || d < -FAR)
        return b;
    if (d > 0)
        return a + (uint8_t)(((uint16_t)(uint8_t)d * share) >> 8);
    return a - (uint8_t)(((uint16_t)(uint8_t)-d * share) >> 8);
}

/* A place in pattern RAM for a tile that is not there: one that this picture does not use. */
static uint8_t new_tile(uint16_t tile)
{
    uint8_t s;

    do
        if (++hand == CACHE)
            hand = 0;
    while (used[hand] == stamp);
    s = hand;
    if (owner[s] != NO_TILE)
        slot_of[owner[s]] = NONE;
    owner[s] = tile;
    slot_of[tile] = s;
    fresh_tile[fresh] = tile;
    fresh_slot[fresh++] = s;
    return s;
}

static void put(const look_t *a, const look_t *b)
{
    const cut_t *cut = cuts + b->code;
    const uint8_t *slot = slot_of + cut->first;
    uint8_t *at = attr_at;
    int16_t x = b->x, y = b->y, sx;
    uint8_t c, r, s, how = cut->colours, up;
    int8_t step = 16;

    if (a->code != NONE) {
        x = between(a->x, x);
        /* the feet are what moves evenly: pictures of a step have other heights */
        up = cut->h;
        y = between(a->y + cuts[a->code].h, y + up) - up;
    }
    x -= cam_px;
    y -= cam_py;
    if (b->mirror) {
        x += cut->w - 16;
        step = -16;
        how |= 0x08;
    }
    for (r = cut->rows; r; --r, y += 16) {
        if (y <= -16 || y >= 128) {
            slot += cut->cols;
            continue;
        }
        sx = x;
        for (c = cut->cols; c; --c, ++slot, sx += step) {
            if (sx <= 0 || sx >= 240 || count == SPRITES)
                continue;
            s = *slot;
            if (s == NONE)
                s = new_tile((uint16_t)(slot - slot_of));
            used[s] = stamp;
            ++count;
            *at++ = (uint8_t)sx + 32;
            *at++ = (uint8_t)y + 32;
            *at++ = sx >= 224 ? how | 1 : how;
            *at++ = 0xC0 | (s >> 1);
            *at++ = (s & 1) ? 0xC0 : 0x80;
        }
    }
    attr_at = at;
}

void things_place(void)
{
    const look_t *a = was, *b = now;
    uint8_t i, n = stage_n == 3 ? LOOKS : 2 + SHOTS + MEN;

    share = (uint8_t)(part * 14 + (part >> 2));         /* 256 / 18 */
    cam_px = between(was_cam_x, now_cam_x);
    cam_py = between(was_cam_y, now_cam_y);
    if (!++stamp)
        stamp = 1;
    fresh = 0;
    count = FIXED;
    attr_at = attr[FIXED];
    if (curtain)
        return;                         /* nobody is there while the picture closes */
    for (i = n; i; --i, ++a, ++b)
        if (b->code != NONE)
            put(a, b);
}

static void send(const void *from, uint16_t n, uint8_t port) __naked __z88dk_callee
{
    (void)from;
    (void)n;
    (void)port;
    __asm
        pop af
        pop hl
        pop de
        dec sp
        pop bc
        push af
        ld c, b
    send_more:
        outi
        dec de
        ld a, d
        or e
        jr nz, send_more
        ret
    __endasm;
}

void things_send(void)
{
    uint8_t i;
    uint16_t t;

    for (i = 0; i != fresh; ++i) {
        t = fresh_tile[i];
        sp_mmu_slot_map(3, PAGE_TILES + (uint8_t)(t >> 6));
        z80_outp(0x303B, (fresh_slot[i] >> 1) | ((fresh_slot[i] & 1) ? 0x80 : 0));
        send((const void *)(DATA_AT + ((t & 63) << 7)), 128, 0x5B);
    }
    for (i = count; i < count_before; ++i)
        attr[i][3] = 0x40;              /* hidden, and still five bytes */
    z80_outp(0x303B, 0);
    i = count > count_before ? count : count_before;
    if (i)
        send(attr, 5 * (uint16_t)i, 0x57);
    count_before = count;
}

void things_forget(void)
{
    uint8_t i;
    uint16_t t;

    for (i = 0; i != SLOTS; ++i) {
        owner[i] = NO_TILE;
        used[i] = 0;
    }
    for (t = 0; t != TILES_MAX; ++t)
        slot_of[t] = NONE;
    was = looks[0];
    now = looks[1];
    memset(looks, NONE, sizeof looks);
    for (i = 0; i != SPRITES; ++i)
        attr[i][3] = 0x40;
    stamp = hand = count = 0;
    count_before = SPRITES;
}
