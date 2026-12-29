/* Loads everything, once. The player's file gives the pictures of the
 * original, one bit for each pixel. The NEX has the masks: a mask is the
 * finished pixel XOR all bits set where the original has a set bit. tools/own.py
 * makes them. Interrupts are off. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "mem/mem.h"
#include "game.h"
#include "setup/art.h"

typedef struct {
    uint16_t address;
    uint8_t columns, rows, pattern, slice;
} row_t;

static const row_t sprite_rows[SPRITES] = { SPRITE_ROWS };
static const struct { uint16_t address; uint8_t columns, rows; } fall_rows[FALLS] = { FALL_ROWS };
static const uint8_t sprite_colours[128] = { SPRITE_COLOURS };

/* two set bits of the original as two pixels of 4 bits */
static const uint8_t pair[4] = { 0x00, 0x0F, 0xF0, 0xFF };

extern uint8_t load_buffer[384];            /* main memory: a file call cannot reach a bank */

static uint8_t seek(uint32_t at)
{
    return sp_nex_data_seek(at - ART_SIZE) != 0;
}

/* Puts the game's memory at 0x0000, from the page of an address on. Returns
 * where the address is. */
static const uint8_t *game_at(uint16_t address)
{
    slot0(G_PAGE(address));
    slot1(G_PAGE(address) + 1);
    return (const uint8_t *)G_OFS(address);
}

static uint8_t sprites_load(void)
{
    static uint8_t cell[128];
    const row_t *r;
    const uint8_t *s, *m;
    uint8_t *d;
    uint8_t n, c, cx, y, k, bits;
    uint8_t wide, high, id, across, down;
    uint16_t size;

    if (seek(0))
        return 1;
    for (n = 0, r = sprite_rows; n != SPRITES; ++n, ++r) {
        wide = r->columns << 2;
        size = (uint16_t)wide * r->rows;
        if (sp_nex_data_read(load_buffer, size) != size)
            return 1;
        s = game_at(r->address);
        across = (r->columns + 1) >> 1;
        down = (r->rows + 15) >> 4;
        id = r->pattern;
        for (high = 0; high != down; ++high)
            for (cx = 0; cx != across; ++cx, ++id) {
                memset(cell, 0x33, 128);            /* index 3 is transparent */
                for (y = 0; y != 16 && (high << 4) + y < r->rows; ++y)
                    for (c = cx << 1; c != (cx << 1) + 2 && c != r->columns; ++c) {
                        k = (high << 4) + y;
                        m = load_buffer + (uint16_t)k * wide + (c << 2);
                        /* an odd row goes from right to left */
                        bits = s[((uint16_t)k * r->columns + (y & 1 ? r->columns - 1 - c : c)) * 2 + 1];
                        d = cell + (y << 3) + ((c & 1) << 2);
                        d[0] = m[0] ^ pair[bits >> 6];
                        d[1] = m[1] ^ pair[bits >> 4 & 3];
                        d[2] = m[2] ^ pair[bits >> 2 & 3];
                        d[3] = m[3] ^ pair[bits & 3];
                    }
                slot2(PAGE_PATTERNS + (id >> 6));
                memcpy((uint8_t *)0x4000 + ((uint16_t)(id & 63) << 7), cell, 128);
                slot2(10);
            }
        slot0(0xFF);
        slot1(0xFF);
    }
    return 0;
}

static void unmask8(uint8_t *d, uint8_t bits)
{
    uint8_t n = 8;

    do {
        if (bits & 0x80)
            *d = ~*d;
        ++d;
        bits <<= 1;
    } while (--n);
}

/* Reads one page of masks to `page`, in slot 3. */
static uint8_t page_read(uint8_t page, uint16_t size)
{
    uint8_t bad;

    slot3(page);
    bad = sp_nex_data_read((void *)0x6000, size) != size;
    return bad;
}

/* A scene from its map of tiles. A room has its numbers turned: the low 5 bits
 * are the high part. */
static uint8_t scene_load(uint8_t page, uint32_t at, uint16_t map, uint8_t stride, uint8_t strips, uint8_t down, uint8_t turned)
{
    uint8_t n, r, v, y, left, some;
    const uint8_t *t;
    uint8_t *d;
    uint16_t strip = (uint16_t)down << 8;

    if (seek(at))
        return 1;
    for (n = 0; n < strips; n += 4, ++page) {
        some = strips - n < 4 ? strips - n : 4;
        slot3(page);
        for (left = 0; left != some; ++left)
            if (sp_nex_data_read((uint8_t *)0x6000 + ((uint16_t)left << 11), strip) != strip)
                goto bad;
        for (left = 0; left != some; ++left) {
            d = (uint8_t *)0x6000 + ((uint16_t)left << 11);
            for (r = 0; r != down; ++r) {
                v = game_at(map)[(uint16_t)r * stride + n + left];
                if (turned)
                    v = v << 3 | v >> 5;
                t = game_at(0x6300) + ((uint16_t)v << 5);
                for (y = 0; y != 16; ++y, d += 16, t += 2) {
                    unmask8(d, t[0]);
                    unmask8(d + 8, t[1]);
                }
            }
        }
        slot0(0xFF);
        slot1(0xFF);
    }
    slot3(11);
    return 0;
bad:
    slot3(11);
    return 1;
}

/* The pictures of the fall. `step` is 2 when the original has AND bytes. */
static void unsnake(uint8_t *d, uint16_t address, uint8_t columns, uint8_t rows, uint8_t step)
{
    const uint8_t *s = game_at(address) + step - 1;
    uint8_t y, c;

    for (y = 0; y != rows; ++y) {
        for (c = 0; c != columns; ++c, s += step)
            unmask8(d + ((y & 1 ? columns - 1 - c : c) << 3), *s);
        d += (uint16_t)columns << 3;
    }
    slot0(0xFF);
    slot1(0xFF);
}

static uint8_t falls_load(void)
{
    uint8_t n;
    uint8_t *d = (uint8_t *)0x6000;

    if (seek(ART_FALL) || page_read(PAGE_FALL, 6400))
        return 1;
    unsnake(d, 0xC3D9, 10, 80, 1);
    if (page_read(PAGE_FALLS, (uint16_t)(ART_SIZE - ART_FALLS)))
        return 1;
    for (n = 0; n != FALLS; ++n) {
        unsnake(d, fall_rows[n].address, fall_rows[n].columns, fall_rows[n].rows, 2);
        d += (uint16_t)fall_rows[n].columns * fall_rows[n].rows << 3;
    }
    slot3(11);
    return 0;
}

/* --- the tiles of the tilemap: ink 1 to 8 by row, 9 black, 10 empty bar ------- */

static uint8_t *tile_out;

static void tile_row(uint8_t bits, uint8_t ink)
{
    uint8_t n = 4, v;

    do {
        v = 0;
        if (bits & 0x80)
            v = ink << 4;
        if (bits & 0x40)
            v |= ink;
        *tile_out++ = v;
        bits <<= 2;
    } while (--n);
}

/* The frame, drawn as two lines: 8 pieces from the corner at the top left,
 * clockwise from left to right and down, as the original numbers them. */
static const uint8_t frame_rows[8][8] = {
    { 0xFF, 0xFF, 0xC0, 0xDF, 0xDF, 0xD8, 0xDB, 0xDB },     /* top left */
    { 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFF },     /* top */
    { 0xFF, 0xFF, 0x03, 0xFB, 0xFB, 0x1B, 0xDB, 0xDB },     /* top right */
    { 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB },     /* left */
    { 0xDB, 0xDB, 0xD8, 0xDF, 0xDF, 0xC0, 0xFF, 0xFF },     /* bottom left */
    { 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFF },     /* bottom */
    { 0xDB, 0xDB, 0x1B, 0xFB, 0xFB, 0x03, 0xFF, 0xFF },     /* bottom right */
    { 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB, 0xDB },     /* right */
};

static void tiles_make(void)
{
    static uint8_t letter[8];
    const uint8_t *rom;
    uint8_t c, y;

    slot2(PAGE_TILES);
    tile_out = (uint8_t *)0x4000;
    memset(tile_out, 0, 0x2000);
    tile_out += 32 * 32;
    /* The Next's own ROM has the font. The original makes each letter wider
     * by a pixel. */
    for (c = 32, rom = (const uint8_t *)0x3D00; c != 128; ++c)
        for (y = 1; y != 9; ++y, ++rom)
            tile_row(*rom | *rom << 1, y);
    for (c = 'A'; c != 'Z' + 1; ++c) {
        memcpy(letter, (const uint8_t *)0x3C00 + ((uint16_t)c << 3), 8);
        for (y = 0; y != 16; ++y)
            tile_row(letter[y >> 1] | letter[y >> 1] << 1, (y >> 1) + 1);
    }
    for (c = 0; c != 8; ++c)
        for (y = 0; y != 8; ++y)
            tile_row(frame_rows[c][y], c == 1 || c == 5 ? y + 1 : 6);
    for (y = 0; y != 8; ++y)
        tile_row(0xFF, 9);
    for (c = 0; c != 9; ++c)
        for (y = 0; y != 8; ++y)
            tile_row(y > 0 && y < 7 ? (uint8_t)(0xFF00 >> c) : 0, y + 1);
    slot2(10);
}

/* The ramps of the tilemap: from the top row of a letter to the last one. */
static const uint8_t ramps[12][8] = {
    { 0x92, 0x92, 0x92, 0x6D, 0x6D, 0x49, 0x49, 0x24 },     /* black: grey here, or nobody sees it */
    { 0x7F, 0x5B, 0x37, 0x33, 0x0F, 0x0B, 0x07, 0x03 },     /* blue */
    { 0xF6, 0xF2, 0xEE, 0xEA, 0xE8, 0xE4, 0xE0, 0xC0 },     /* red */
    { 0xFF, 0xF7, 0xF3, 0xEF, 0xEB, 0xE7, 0xC7, 0xA3 },     /* magenta */
    { 0xDE, 0xBD, 0x9D, 0x7C, 0x5C, 0x3C, 0x18, 0x14 },     /* green */
    { 0xFF, 0xDF, 0xBF, 0x7F, 0x5F, 0x3F, 0x1B, 0x17 },     /* cyan */
    { 0xFF, 0xFE, 0xFD, 0xFC, 0xFC, 0xF8, 0xF4, 0xF0 },     /* yellow */
    { 0xFF, 0xFF, 0xFF, 0xDB, 0xDB, 0xDB, 0xB6, 0xB6 },     /* white */
    { 0x40, 0x40, 0x40, 0x20, 0x20, 0x20, 0x00, 0x00 },     /* the lives, on the sun */
    { 0xFF, 0xFE, 0xFD, 0xFC, 0xF8, 0xF4, 0xF0, 0xEC },     /* the numbers of the panel */
    { 0xDD, 0xDD, 0xBE, 0x7C, 0x5C, 0x3C, 0x18, 0x14 },     /* the energy */
    { 0xF6, 0xF6, 0xF2, 0xEC, 0xE8, 0xE4, 0xC0, 0xA0 },     /* and when it is low */
};

static void colours_set(void)
{
    uint8_t n, k;

    ZXN_NEXTREG(0x43, 0x30);                    /* the first palette of the tilemap */
    for (n = 0; n != 12; ++n) {
        ZXN_NEXTREGA(0x40, n << 4);
        ZXN_NEXTREG(0x41, 0);
        for (k = 0; k != 8; ++k)
            ZXN_NEXTREGA(0x41, ramps[n][k]);
        ZXN_NEXTREG(0x41, 0);                   /* 9: black */
    }
    ZXN_NEXTREG(0x43, 0x20);                    /* the first palette of the sprites */
    ZXN_NEXTREG(0x40, 0);
    for (n = 0; n != 128; ++n)
        ZXN_NEXTREGA(0x44, sprite_colours[n]);
    ZXN_NEXTREG(0x43, 0x00);
}

void *setup_run(void)
{
    if (load_group(GROUP_GAME) != SPO_OK || load_group(GROUP_TUNES) != SPO_OK)
        return (void *)SPO_READ;
    if (sprites_load()
        || scene_load(PAGE_ROOM, ART_ROOM0, 0x5D00, 16, 14, 8, 1)
        || scene_load(PAGE_ROOM + 4, ART_ROOM1, 0x5D80, 16, 14, 8, 1)
        || scene_load(PAGE_ROAD, ART_ROAD0, 0x5E00, 32, 32, 8, 0)
        || scene_load(PAGE_ROAD + 8, ART_ROAD1, 0x5F00, 32, 32, 8, 0)
        || scene_load(PAGE_GORGE, ART_GORGE, 0xD415, 5, 5, 5, 1)
        || falls_load())
        return (void *)SPO_PROGRAM;
    tiles_make();
    sp_far8(audio_load, PAGE_AUDIO);
    layer2_clear();
    text_clear();
    if (load_palette(SET_PLAY, RPC_SELECT_LAYER_2_PALETTE_0) != SPO_OK)
        return (void *)SPO_PROGRAM;
    colours_set();
    /* tilemap 40x32, over the sprites, over Layer 2 */
    ZXN_NEXTREG(0x6E, 0x20);
    ZXN_NEXTREG(0x6F, 0x80);
    ZXN_NEXTREG(0x4C, 0);
    ZXN_NEXTREG(0x6B, 0x80);
    ZXN_NEXTREG(0x68, 0x80);                    /* no ULA */
    ZXN_NEXTREG(0x4A, 0);
    ZXN_NEXTREG(0x4B, 0xE3);
    ZXN_NEXTREG(0x15, 0x51);                    /* sprites on, the first on top, order USL */
    ZXN_NEXTREGA(0x08, ZXN_READ_REG(0x08) | 0x02);      /* three AY chips */
    return (void *)SPO_OK;
}
