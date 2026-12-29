/* The things on hardware sprites. setup.c has cut every picture into patterns
 * of 16x16. Pattern memory holds 128 of them, and is a cache here. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "copper/copper.h"
#include "sprite/sprite.h"
#include "play/play.h"
#include "setup/art.h"

typedef struct {
    uint16_t address;
    uint8_t columns, rows, pattern, slice;
} row_t;

static const row_t rows[SPRITES] = { SPRITE_ROWS };     /* by address */

#define NOWHERE 0xFF

static uint8_t slot_of[PATTERNS];           /* the place in pattern memory, or NOWHERE */
static uint8_t has[128];                    /* the pattern of a place */
static uint8_t used[128];                   /* the number of the picture that used it last */
static uint8_t now, hand;
static uint8_t sent[128], sends;            /* places to fill at the next view_show */
uint8_t sprites[128 * 5];                   /* the attributes */
uint8_t view_count, view_missed;
static uint8_t shown;                       /* sprites on the screen */

static struct { uint8_t on, x, y; } last[THINGS];

void view_init(void)
{
    view_reset();
}

void view_reset(void)
{
    memset(slot_of, NOWHERE, sizeof slot_of);
    memset(has, NOWHERE, sizeof has);
    memset(used, 0, sizeof used);
    now = 1;
    hand = sends = view_count = 0;
    shown = 128;
    view_show();
}

void view_clip(uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1)
{
    sp_spr_clip_set(x0, x1, y0, y1);
}

void view_begin(void)
{
    view_count = 0;
    if (!++now) {
        memset(used, 0, sizeof used);
        now = 1;
    }
}

/* A place for a pattern. One that this picture uses is not taken. */
static uint8_t place(uint8_t pattern)
{
    uint8_t s = slot_of[pattern], n;

    if (s == NOWHERE) {
        n = 128;
        do {
            s = hand;
            hand = (hand + 1) & 127;
            if (used[s] != now)
                break;
        } while (--n);
        if (!n)
            return NOWHERE;
        if (has[s] != NOWHERE)
            slot_of[has[s]] = NOWHERE;
        has[s] = pattern;
        slot_of[pattern] = s;
        sent[sends++] = s;
    }
    used[s] = now;
    return s;
}

static const row_t *find(uint16_t address)
{
    uint8_t low = 0, high = SPRITES, mid;

    while (low != high) {
        mid = (low + high) >> 1;
        if (rows[mid].address < address)
            low = mid + 1;
        else
            high = mid;
    }
    return low != SPRITES && rows[low].address == address ? &rows[low] : 0;
}

void view_picture(uint16_t address, int16_t x, int16_t y, uint8_t mirror)
{
    const row_t *r = find(address);
    uint8_t *a = sprites + (uint16_t)view_count * 5;
    uint8_t cx, across, down, id, s;
    int16_t px;

    if (!r)
        return;
    x += 32;
    y += 32;
    across = (r->columns + 1) >> 1;
    down = (r->rows + 15) >> 4;
    id = r->pattern;
    if (mirror)
        x += (r->columns << 3) - 16;
    do {
        px = x;
        for (cx = across; cx; --cx, ++id) {
            if (view_count == 128 || (s = place(id)) == NOWHERE) {
                view_missed = 1;
                continue;
            }
            a[0] = px;
            a[1] = y;
            a[2] = r->slice << 4 | mirror << 3 | ((uint8_t)(px >> 8) & 1);
            a[3] = 0xC0 | s >> 1;
            a[4] = 0x80 | (s & 1) << 6 | ((uint8_t)(y >> 8) & 1);
            a += 5;
            ++view_count;
            if (mirror)
                px -= 16;
            else
                px += 16;
        }
        y += 16;
    } while (--down);
}

/* void send(const uint8_t *from, uint16_t n)
 * {
 *     while (n--) z80_outp(0x57, *from++);
 * } */
static void send(const uint8_t *from, uint16_t n) __z88dk_callee __naked
{
    (void)from; (void)n;
    __asm
        pop     bc
        pop     hl
        pop     de
        push    bc
        ld      bc, 0x0057
    send_byte:
        outi
        inc     b
        dec     de
        ld      a, d
        or      e
        jr      nz, send_byte
        ret
    __endasm;
}

void view_show(void)
{
    uint8_t n, s, id;
    uint8_t *a = sprites + (uint16_t)view_count * 5;

    for (n = 0; n != sends; ++n) {
        s = sent[n];
        id = has[s];
        slot1(PAGE_PATTERNS + (id >> 6));
        sp_spr_4bpp_pattern_upload(s, 1, (const uint8_t *)0x2000 + ((uint16_t)(id & 63) << 7));
    }
    slot1(0xFF);
    sends = 0;
    /* those of the last picture that this one does not have */
    for (n = view_count; n < shown; ++n, a += 5) {
        a[0] = a[1] = a[2] = a[4] = 0;
        a[3] = 0x40;
    }
    n = view_count > shown ? view_count : shown;
    z80_outp(0x303B, 0);
    if (n)
        send(sprites, (uint16_t)n * 5);
    shown = view_count;
}

/* --- the things ---------------------------------------------------------------- */

void view_keep(void)
{
    uint8_t i;
    const thing_t *p = things;

    for (i = 0; i != THINGS; ++i, ++p) {
        last[i].on = p->flags & F_ON && !(p->state & T_AWAY);
        last[i].x = p->x;
        last[i].y = p->y;
    }
}

uint8_t part(uint8_t f, uint8_t n)
{
    return (uint16_t)f * n >> 5;
}

/* From a to b, f of 32. A long way is a jump. */
static uint8_t between(uint8_t a, uint8_t b, uint8_t f)
{
    uint8_t d = b - a;

    if (d <= 24)
        return a + part(f, d);
    d = -d;
    if (d <= 24)
        return a - part(f, d);
    return b;
}

static void thing_view(uint8_t i, uint8_t f, uint8_t top)
{
    const thing_t *p = &things[i];
    uint8_t x = p->x, y = p->y, k, flags = p->flags, back = 0, mirror = (flags & F_MIRROR) != 0;
    uint16_t art = p->art;
    int16_t px, py;

    if (!(flags & F_ON) || p->state & T_AWAY)
        return;
    if (last[i].on) {
        x = between(last[i].x, x, f);
        y = between(last[i].y, y, f);
    }
    if (!(flags & F_ONE)) {
        if (flags & F_COUNT) {
            k = p->frame >> 2 & 3;
        } else if (flags & F_BY_Y) {
            k = y >> 2 & 1;
        } else {
            /* the odd pictures have the thing 4 pixels to the right */
            back = x & 4;
            if (flags & F_TWO)
                k = mirror ? !back : back != 0;
            else
                k = mirror ? 3 - ((x + 8) >> 2 & 3) : x >> 2 & 3;
        }
        art = ORIG_WORD(art + (k << 1));
    }
    px = (int16_t)x - back;
    if (mirror)
        px += 8;
    py = y >= 0xC0 ? (int16_t)y - 256 : y;
    view_picture(art, px, py + top, mirror);
}

void view_pair(uint8_t f)
{
    thing_view(3, f, 0);
    thing_view(2, f, 0);
}

void view_things(uint8_t f, uint8_t top)
{
    uint8_t i;

    if (!(game.item == 8 && game.item_time & 1))    /* he flickers while nothing hurts him */
        thing_view(PLAYER, f, top);
    for (i = THINGS - 1; i; --i)
        thing_view(i, f, top);
}

/* --- the scroll of the play area ------------------------------------------------ */

static uint16_t scroll_list[4] = {
    SP_COPPER_MOVE(0x16, 0), SP_COPPER_WAIT(PLAY_BOTTOM, 40), SP_COPPER_MOVE(0x16, 0), SP_COPPER_HALT
};

void scroll_init(void)
{
    ZXN_NEXTREG(0x17, 0);
    ZXN_NEXTREG(0x71, 0);
    ZXN_NEXTREG(0x64, 0);
    sp_copper_mode(SP_COPPER_STOP);
    sp_copper_load(0, scroll_list, 4);
    sp_copper_mode(SP_COPPER_FRAME);
}

void scroll_set(uint8_t x)
{
    scroll_list[0] = SP_COPPER_MOVE(0x16, x);
    sp_copper_load(0, scroll_list, 1);
}
