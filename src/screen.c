/* Drawing that any bank can call. It uses slots 0 to 3 and puts them back. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "game.h"

/* void copy16(src, dst, rows)
 * {
 *     do { memcpy(dst, src, 16); src += 16; dst += 256; } while (--rows);
 * } */
void copy16(const uint8_t *src, uint8_t *dst, uint8_t rows) __z88dk_callee __naked
{
    (void)src; (void)dst; (void)rows;
    __asm
        pop     bc
        pop     hl
        pop     de
        dec     sp
        pop     af              ; A = rows
        push    bc
    copy16_row:
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ldi
        ex      de, hl
        ld      bc, 240
        add     hl, bc
        ex      de, hl
        dec     a
        jp      nz, copy16_row
        ret
    __endasm;
}

void strip_draw(uint8_t page, uint8_t n, uint8_t x, uint8_t y, uint8_t rows)
{
    const uint8_t *s = (const uint8_t *)0x2000 + ((uint16_t)(n & 3) << 11);
    uint8_t some;

    slot1(page + (n >> 2));
    do {
        some = 32 - (y & 31);
        if (some > rows)
            some = rows;
        slot0(PAGE_L2 + (y >> 5));
        copy16(s, (uint8_t *)((uint16_t)(y & 31) << 8 | x), some);
        s += (uint16_t)some << 4;
        y += some;
        rows -= some;
    } while (rows);
    slot0(0xFF);
    slot1(0xFF);
}

void picture_draw(uint8_t page, uint16_t off, uint8_t w, uint8_t h, uint8_t x, uint8_t y, uint8_t holes)
{
    const uint8_t *s = (const uint8_t *)0x2000 + off;
    uint8_t *d;
    uint8_t n, v;

    slot1(page);
    do {
        slot0(PAGE_L2 + (y >> 5));
        d = (uint8_t *)((uint16_t)(y & 31) << 8 | x);
        if (holes) {
            n = w;
            do {
                v = *s++;
                if (v != PIC_TRANSPARENT)
                    *d = v;
                ++d;
            } while (--n);
        } else {
            memcpy(d, s, w);
            s += w;
        }
        ++y;
    } while (--h);
    slot0(0xFF);
    slot1(0xFF);
}

void panel_draw(uint8_t n, uint8_t x, uint8_t y)
{
    static pic_t pic;

    pic_get(n, &pic);
    picture_draw(pic.page, pic.off, pic.w, pic.h, x, y, 0);
}

void layer2_clear(void)
{
    uint8_t p;

    for (p = 0; p != 6; p += 2) {
        slot0(PAGE_L2 + p);
        slot1(PAGE_L2 + 1 + p);
        sp_dma_fill((void *)0x0000, 0x4000, 0);
    }
    slot0(0xFF);
    slot1(0xFF);
}

/* --- the tilemap -------------------------------------------------------------- */

void text_clear(void)
{
    memset((uint8_t *)0x6000, 0, 2560);
}

void text_fill(uint8_t col, uint8_t row, uint8_t n, uint8_t tile, uint8_t attr)
{
    uint8_t *c = CELL(col, row);

    do {
        *c++ = tile;
        *c++ = attr;
    } while (--n);
}

void char_put(uint8_t col, uint8_t row, uint8_t c, uint8_t attr)
{
    uint8_t *p = CELL(col, row);

    p[0] = c;
    p[1] = attr;
}

static uint8_t ink_now;
uint8_t *text_at;

void text_ink(uint8_t ink)
{
    ink_now = INK(ink);
}

/* docs/map.md has the codes. The Spectrum's attribute gives the colour. */
uint16_t text_print(uint16_t address)
{
    const uint8_t *s = (const uint8_t *)0x4000 + G_OFS(address), *start = s;
    uint8_t *c = CELL(0, 0);
    uint8_t v, big = 0, frame = 0, upper = ink_now, lower = ink_now;

    slot2(G_PAGE(address));
    for (;;) {
        v = *s++;
        switch (v) {
        case 0:
            c = CELL(s[0], s[1]);
            s += 2;
            continue;
        case 1:
            upper = INK(*s & 7);
            ++s;
            big = 0;
            continue;
        case 2:
            big = 1;
            if (*s++ != 0xFF) {
                upper = INK(s[-1] & 7);
                lower = INK(*s & 7);
                ++s;
            }
            continue;
        case 3:
            big = 0;
            continue;
        case 4:
            frame = s[1] != 0x3C;               /* another font than the ROM's */
            s += 2;
            continue;
        }
        if (big && (v & 0x7F) >= 'A') {
            c[0] = T_BIG + (((v & 0x7F) - 'A') << 1);
            c[80] = c[0] + 1;
        } else {
            c[0] = v & 0x7F;
            if (frame && c[0] != ' ')
                c[0] += T_FRAME - '#';
        }
        c[1] = upper;
        if (big)
            c[81] = lower;
        c += 2;
        if (v & 0x80)
            break;
    }
    slot2(10);
    text_at = c;
    return address + (uint16_t)(s - start);
}
