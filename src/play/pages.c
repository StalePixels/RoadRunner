/* The pages before, between and after the scenes. The texts are in the player's
 * file: a page prints them by their address. docs/map.md has the list. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "input/input.h"
#include "play/play.h"
#include "setup/art.h"

#define TEXT_MENU     0xF148
#define TEXT_KEYS     0xF262
#define TEXT_TITLE    0xCEB5
#define TEXT_ICONS    0xCFA7
#define TEXT_READY    0xD10C
#define TEXT_DONE     0xD123
#define TEXT_OVER     0xD134
#define TEXT_WON      0xD140
#define TEXT_WINDOW   0xD176
#define TEXT_FRAME_R  0xD1E9            /* the frame of each portrait */
#define TEXT_FRAME_C  0xD234
#define TEXT_STARVED  0xD281
#define TEXT_CAUGHT   0xD2EF
#define CONTROLS      0xF028            /* 3 records of 8 bytes */
#define KEY_NAMES     0xF000
#define ICON_FIRST    0xB5E1

/* Clears about half of the pixels of a page at 0x0000. Each row has a step of
 * its own, so no two rows lose the same pixels. Its C:
 *     for each row: step = random() | 1;
 *         for each pixel: n += step; if (parity((n ^ n >> 1) & 0x24)) *p = 0; */
static void dissolve_page(void) __naked
{
    __asm
        ld      hl, 0
        ld      e, a
    dissolve_row:
        ld      a, r
        add     a, d
        rlca
        xor     h
        or      1
        ld      d, a
    dissolve_pixel:
        ld      a, e
        add     a, d
        ld      e, a
        rrca
        xor     e
        and     0x24
        jp      pe, dissolve_keep
        ld      (hl), 0
    dissolve_keep:
        inc     l
        jp      nz, dissolve_pixel
        inc     h
        bit     5, h
        jp      z, dissolve_row
        ret
    __endasm;
}

void dissolve(void)
{
    uint8_t n, p, f, r = 1;
    uint8_t *c;
    uint16_t k;

    view_begin();
    view_show();
    for (n = 0; n != 8; ++n) {
        f = frames;
        for (p = 0; p != 6; ++p) {
            slot0(PAGE_L2 + p);
            dissolve_page();
        }
        slot0(0xFF);
        c = (uint8_t *)0x6000;
        for (k = 1280; k; --k, c += 2) {
            r = r * 5 + 1 + (uint8_t)k;
            if (r & 0x40)
                *c = 0;
        }
        while ((uint8_t)(frames - f) < 5)
            ;
    }
    layer2_clear();
    text_clear();
    scroll_set(0);
    view_reset();
    text_ink(6);
}

void fire_wait(void)
{
    while (!(keys_read() & K_FIRE))
        frame_wait();
}

static void no_keys_wait(void)
{
    uint8_t n;

    do
        for (n = 0; n != 8 && !key_row(n); ++n)
            ;
    while (n != 8);
}

/* --- the menu -------------------------------------------------------------------- */

static uint8_t menu_row, menu_col;

static void control_take(uint8_t n)
{
    const uint8_t *r = (const uint8_t *)0x4000 + G_OFS(CONTROLS + (n << 3));
    uint16_t a;

    slot2(G_PAGE(CONTROLS));
    a = (r[0] | r[1] << 8) - 0x5800;
    menu_row = a >> 5;
    menu_col = a & 31;
    control.stick = r[2];
    if (n)
        memcpy(control.keys, r + 3, 5);
    slot2(10);
}

static uint8_t one_key(void)
{
    uint8_t row, k, found = 0xFF;

    for (row = 0; row != 8; ++row) {
        k = key_row(row);
        if (!k)
            continue;
        if (found != 0xFF || k & (k - 1))
            return 0xFF;                    /* two keys */
        found = 7 - row;
        while (!(k & 0x10)) {
            k <<= 1;
            found += 8;
        }
    }
    return found;
}

static void keys_choose(void)
{
    uint8_t n, i, k;

    text_print(TEXT_KEYS);
    no_keys_wait();
    memset(control.keys, 0xFF, 5);
    for (n = 0; n != 5; ++n) {
        do {
            k = one_key();
            for (i = 0; i != n; ++i)
                if (control.keys[i] == k)
                    k = 0xFF;
        } while (k == 0xFF);
        control.keys[n] = k;
        slot2(G_PAGE(KEY_NAMES));
        i = ((const uint8_t *)0x4000)[G_OFS(KEY_NAMES) + k];
        slot2(10);
        char_put(17, 3 + n, i, INK(6));
    }
    no_keys_wait();
}

void menu(void)
{
    static const uint8_t defaults[5] = { 0x1A, 0x22, 0x25, 0x26, 0x20 };
    uint8_t n, k, ink = 7, step = 0xFF, wait = 0;
    uint8_t *c;

    game.cheat = 0;
    control_take(0);
    memcpy(control.keys, defaults, 5);
    text_ink(7);
    text_print(TEXT_MENU);
    for (;;) {
        frame_wait();
        if (!(++wait & 3)) {
            ink += step;
            if (!ink || ink == 7)
                step = -step;
        }
        for (n = 11, c = CELL(menu_col, menu_row) + 1; n; --n, c += 2)
            *c = INK(ink);
        /* H, E, L and P */
        if (key_row(6) & 0x10 && key_row(2) & 0x04 && key_row(6) & 0x02 && key_row(5) & 0x01) {
            game.cheat = 1;
            ZXN_NEXTREG(0x4A, 0xFF);
            frame_wait();
            ZXN_NEXTREG(0x4A, 0);
        }
        k = key_row(3);
        if (k & 1)
            break;
        if (k & 0x0E) {
            n = k & 2 ? 0 : k & 4 ? 1 : 2;
            if (n == 1 && sp_joy1_read())
                continue;                       /* no joystick there */
            text_ink(7);
            text_fill(10, 3, 11, 0, INK(7));
            text_print(TEXT_MENU);
            control_take(n);
            if (!n) {
                keys_choose();
                text_print(TEXT_MENU);
            }
        }
        if (keys_read() & K_FIRE)
            break;
    }
}

/* --- the title pages --------------------------------------------------------------- */

static uint8_t ten_seconds(void)
{
    uint16_t n = hertz60 ? 600 : 500;

    do {
        frame_wait();
        if (keys_read() & K_FIRE)
            return 1;
    } while (--n);
    return 0;
}

void demo(void)
{
    uint8_t n;

    for (;;) {
        dissolve();
        text_print(text_print(TEXT_TITLE));
        panel_draw(PIC_PANEL_RUNNER, 8, 40);
        panel_draw(PIC_PANEL_COYOTE, 184, 112);
        no_keys_wait();
        if (ten_seconds())
            return;
        dissolve();
        text_print(TEXT_ICONS);
        view_clip(0, 255, 0, 191);
        view_begin();
        for (n = 0; n != 9; ++n)
            view_picture(ICON_FIRST + ((uint16_t)n << 6), 40, 32 + (n << 4), 0);
        view_show();
        if (ten_seconds())
            return;
    }
}

/* --- between the scenes --------------------------------------------------------------- */

void ready_page(void)
{
    dissolve();
    music_play(MUSIC_READY);
    text_print(TEXT_READY);
    text_at[0] = '1' + game.scene;
    text_at[1] = INK(6);
    fire_wait();
    dissolve();
    music_quiet();
}

void done_page(void)
{
    dissolve();
    text_print(TEXT_DONE);
    fire_wait();
}

void lost_page(uint8_t caught)
{
    dissolve();
    text_print(caught ? TEXT_FRAME_C : TEXT_FRAME_R);
    panel_draw(caught ? PIC_PANEL_COYOTE : PIC_PANEL_RUNNER, caught ? 96 : 104, 24);
    text_print(caught ? TEXT_CAUGHT : TEXT_STARVED);
    no_keys_wait();
    fire_wait();
}

void won_page(void)
{
    dissolve();
    text_print(TEXT_FRAME_R);
    panel_draw(PIC_PANEL_RUNNER, 104, 24);
    text_print(TEXT_WON);
    fire_wait();
}

void over_page(void)
{
    dissolve();
    text_print(TEXT_OVER);
    music_play(MUSIC_OVER);
    fire_wait();
}

/* --- after a scrolling scene: the Coyote runs off the bridge ----------------------------- */

#define WINDOW_X 88
#define WINDOW_Y 48
#define WINDOW_RIGHT  167
#define WINDOW_BOTTOM 127
#define FALL_LIST 0x7E00                /* 16 records of 6 bytes */

static const struct { uint16_t address; uint8_t columns, rows; } fall_rows[FALLS] = { FALL_ROWS };

static void fall_step(uint8_t n)
{
    const uint8_t *r;
    uint16_t at, address, off = 0;
    uint8_t i, x, y;

    picture_draw(PAGE_FALL, 0, 80, 80, WINDOW_X, WINDOW_Y, 0);
    rules_map();
    r = ORIG(FALL_LIST + n * 6);
    at = r[0] | r[1] << 8;
    address = r[4] | r[5] << 8;
    rules_unmap();
    if (at >= 0x5800)
        return;                                 /* not on the screen */
    x = (at & 31) << 3;
    y = (at >> 8 & 7) | (at >> 2 & 0x38) | (at >> 5 & 0xC0);
    for (i = 0; i != FALLS && fall_rows[i].address != address; ++i)
        off += (uint16_t)fall_rows[i].columns * fall_rows[i].rows << 3;
    if (i != FALLS)
        picture_draw(PAGE_FALLS, off, fall_rows[i].columns << 3, fall_rows[i].rows, x, y, 1);
}

void meeting(void)
{
    uint8_t n;
    uint16_t t = 0;

    dissolve();
    text_print(TEXT_WINDOW);
    for (n = 0; n != 5; ++n)
        strip_draw(PAGE_GORGE, n, WINDOW_X + (n << 4), WINDOW_Y, 80);
    view_clip(WINDOW_X, WINDOW_RIGHT, WINDOW_Y, WINDOW_BOTTOM);
    game.item = 0;
    rules_meeting();
    view_keep();
    while (things[3].flags) {
        rules_map();
        view_keep();
        rules_things();
        do {
            view_begin();
            view_pair((uint32_t)t * 32 / pass_room);
            clock_wait(&t);
            view_show();
        } while (t < pass_room);
        rules_unmap();
        t -= pass_room;
    }
    view_begin();
    view_show();
    for (n = 1; n != 32; ++n) {
        fall_step(n >> 1);
        do
            clock_wait(&t);
        while (t < pass_room);
        t -= pass_room;
    }
    fire_wait();
}
