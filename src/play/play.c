/* A game from the title to its end, and the loop of a scene. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "play/play.h"

uint16_t pass_room, pass_road;
uint16_t frames_late;                          /* frames with no new picture, for a test */
uint8_t pass_keys;                      /* the keys of the pass, for a test */
static uint8_t before;                  /* the frame of the last picture */
static uint16_t world, world_was;       /* the left edge of a run, in pixels */
static uint8_t bar_shown, bar_low;

void *play_init(void)
{
    slot0(G_PAGE(0xD3A0));
    memcpy(start_data, (const void *)G_OFS(0xD3A0), sizeof start_data);
    slot0(0xFF);
    view_init();
    scroll_init();
    return 0;
}

void clock_wait(uint16_t *t)
{
    uint8_t n;

    n = frames - before;
    if (!n) {
        frame_wait();
        n = 1;
    } else if (n > 1) {
        frames_late += n - 1;
        if (n > 3)
            n = 3;
    }
    before = frames;
    *t += (uint16_t)n << 8;
}

/* --- the panel ------------------------------------------------------------------ */

static void panel_numbers(void)
{
    uint8_t i, v;
    uint8_t *c = CELL(10, 19);

    for (i = 0; i != 3; ++i) {
        v = game.score[i];
        c[0] = '0' + (v >> 4);
        c[2] = '0' + (v & 15);
        c += 4;
    }
    *CELL(1, 20) = '0' + game.lives;
    c = CELL(19, 21);
    c[0] = '0' + game.minutes;
    c[4] = '0' + game.tens;
    c[6] = '0' + game.seconds;
    v = game.shown_energy;
    if (v == bar_shown)
        return;
    bar_shown = v;
    bar_low = v < 8 ? A_LOW : A_BAR;
    c = CELL(10, 21);
    for (i = 0; i != 6; ++i) {
        c[0] = T_BAR + (v > 8 ? 8 : v);
        c[1] = bar_low;
        v = v > 8 ? v - 8 : 0;
        c += 2;
    }
}

static void panel_start(void)
{
    static const uint8_t line[8] = { 0, 100, 102, 98, 66, 66, 64, 0 };
    uint8_t y;

    slot0(PAGE_L2 + 4);
    for (y = 0; y != 8; ++y)
        sp_dma_fill((void *)((uint16_t)(8 + y) << 8), 256u, line[y]);
    slot0(0xFF);
    panel_draw(PIC_PANEL_RUNNER, 0, 144);
    panel_draw(PIC_PANEL_MIDDLE, 56, 144);
    panel_draw(PIC_PANEL_COYOTE, 192, 144);
    text_fill(10, 19, 6, '0', A_LED);
    text_fill(1, 20, 1, '0', A_LIVES);
    text_fill(19, 21, 4, ':', A_LED);
    bar_shown = 0xFF;
    panel_numbers();
}

/* --- the scene -------------------------------------------------------------------- */

static uint8_t road_page(void)
{
    return game.scene & 2 ? PAGE_ROAD + 8 : PAGE_ROAD;
}

/* Column n of a run, counted from its start. A run repeats after 31 columns,
 * and Layer 2 has room for 16. */
static void road_column(uint8_t n)
{
    strip_draw(road_page(), n % 31, n << 4, PLAY_Y, PLAY_H);
}

static void scene_draw(void)
{
    uint8_t n;

    if (game.scene & 1) {
        world = world_was = 0;
        for (n = 0; n != 16; ++n)
            road_column(n);
        scroll_set((uint8_t)(0 - PLAY_X));
        for (n = 1; n != 17; ++n) {             /* the edges of the play area */
            text_fill(0, n, 2, T_SOLID, 0);
            text_fill(30, n, 2, T_SOLID, 0);
        }
    } else {
        for (n = 0; n != 14; ++n)
            strip_draw(game.scene & 2 ? PAGE_ROOM + 4 : PAGE_ROOM, n, PLAY_X + (n << 4), PLAY_Y, PLAY_H);
    }
}

static uint8_t scene_play(void)
{
    uint8_t r, f, odd;
    uint16_t t = 0, length;

    rules_map();
    rules_scene();
    rules_unmap();
    odd = game.scene & 1;
    length = odd ? pass_road : pass_room;
    panel_start();
    scene_draw();
    view_clip(PLAY_X, PLAY_RIGHT, PLAY_Y, PLAY_BOTTOM);
    view_keep();
    before = frames;
    for (;;) {
        if (key_row(ROW_A) & 0x08) {            /* F: a pause until fire */
            fx_hush = 1;
            fire_wait();
            before = frames;
        }
        rule_noise = ZXN_READ_REG(0x1F) ^ frames * 37;
        world_was = world;
        rules_map();
        view_keep();
        pass_keys = keys_read();
        r = rules_pass(pass_keys);
        rules_unmap();
        if (r)
            break;
        panel_numbers();
        if (odd) {
            world += 4;
            if (!(world & 15))
                road_column((world >> 4) + 14);
        }
        rules_map();
        do {
            f = (uint32_t)t * 32 / length;
            view_begin();
            view_things(f, PLAY_Y);
            clock_wait(&t);
            if (odd)
                scroll_set(world_was + part(f, world - world_was) - PLAY_X);
            view_show();
        } while (t < length);
        rules_unmap();
        t -= length;
    }
    fx_hush = 1;
    return r;
}

void *play_run(void)
{
    static uint8_t started;
    uint8_t r;

    /* 3 frames of 1/50 s in a room, and 3.12 in a run, as the original takes */
    pass_room = hertz60 ? 922 : 768;
    pass_road = hertz60 ? 959 : 799;
    if (!started) {
        started = 1;
        menu();
    }
    rules_new_game();
    music_play(MUSIC_TITLE);
    demo();
    for (;;) {
        ready_page();
        r = scene_play();
        if (r == PASS_DONE) {
            if (game.scene & 1)
                meeting();
            done_page();
            if (++game.scene == 8) {
                won_page();
                break;
            }
            continue;
        }
        if (!--game.lives)
            break;
        lost_page(r == PASS_CAUGHT);
        game.energy = 8;
    }
    over_page();
    return 0;
}
