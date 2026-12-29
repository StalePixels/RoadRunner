/* What the parts of the program share: pages, the screen, keys and sound. The
 * functions are in main memory, in screen.c and main.c. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"

/* --- pages. AGENTS.md has the plan ----------------------------------------- */
#define PAGE_L2       18        /* 6 pages */
#define PAGE_TILES    14        /* the tilemap's tiles. Its map is at 0x6000 */
#define PLAY_BANK     12        /* pages 24 and 25 */
#define PAGE_AUDIO    31
#define SETUP_BANK    16        /* pages 32 and 33 */
#define PAGE_GAME     48        /* the original from 0x5B00 on, 5 pages; the panel is in 53 and 54 */
#define PAGE_TUNES    55
#define PAGE_PATTERNS 56        /* 4 pages, 64 patterns each */
#define PAGE_ROOM     60        /* 4 pages for each of 2 */
#define PAGE_ROAD     68        /* 8 pages for each of 2 */
#define PAGE_GORGE    84        /* 2 pages */
#define PAGE_FALL     86
#define PAGE_FALLS    87

/* Page and offset of an address of the original. */
#define G_PAGE(a) ((uint8_t)(PAGE_GAME + (((a) - 0x5B00) >> 13)))
#define G_OFS(a)  (((a) - 0x5B00) & 0x1FFF)

#define slot0(p) ZXN_WRITE_MMU0(p)
#define slot1(p) ZXN_WRITE_MMU1(p)
#define slot2(p) ZXN_WRITE_MMU2(p)
#define slot3(p) ZXN_WRITE_MMU3(p)
#define slots_back() do { slot0(0xFF); slot1(0xFF); slot2(10); slot3(11); } while (0)

/* --- the play area on the screen ------------------------------------------- */
#define PLAY_X 16
#define PLAY_Y 8
#define PLAY_W 224
#define PLAY_H 128
#define PLAY_RIGHT  239          /* its last pixel and its last row */
#define PLAY_BOTTOM 135

/* --- the tilemap. Column 0 is the first one of the 256 pixels ---------------- */
#define T_BIG    128            /* A to Z, two rows high: upper, lower */
#define T_FRAME  180            /* the frame: 8 pieces, in the original's order from '#' */
#define T_SOLID  188            /* black */
#define T_BAR    189            /* 0 to 8 pixels of the bar */
#define CELL(col, row) ((uint8_t *)0x6000 + ((((row) + 4) * 40 + (col) + 4) << 1))
#define INK(n)   ((uint8_t)((n) << 4))     /* 0 to 7: the Spectrum's colours */
#define A_LIVES  0x80
#define A_LED    0x90
#define A_BAR    0xA0
#define A_LOW    0xB0

/* Copies `rows` rows of 16 pixels, each row 256 after the last one. */
void copy16(const uint8_t *src, uint8_t *dst, uint8_t rows) __z88dk_callee;
/* A strip of 16 pixels of a scene. y + rows is 192 at most. */
void strip_draw(uint8_t page, uint8_t n, uint8_t x, uint8_t y, uint8_t rows);
/* A picture of 8-bit pixels in one page. Index 227 is transparent if `holes`. */
void picture_draw(uint8_t page, uint16_t off, uint8_t w, uint8_t h, uint8_t x, uint8_t y, uint8_t holes);
void panel_draw(uint8_t pic, uint8_t x, uint8_t y);
void layer2_clear(void);
void text_clear(void);
void text_fill(uint8_t col, uint8_t row, uint8_t n, uint8_t tile, uint8_t attr);
/* Prints a text of the original. Returns the address after it. */
uint16_t text_print(uint16_t address);
extern uint8_t *text_at;                    /* the cell after the last text */
void text_ink(uint8_t ink);                 /* the colour for a text that sets none */
void char_put(uint8_t col, uint8_t row, uint8_t c, uint8_t attr);

/* --- time, keys and sound ---------------------------------------------------- */
extern volatile uint8_t frames;             /* one for each frame */
extern uint8_t hertz60;
void frame_wait(void);

typedef struct {
    uint8_t stick;                          /* 1: a Kempston joystick */
    uint8_t keys[5];                        /* left, right, up, down, fire: the original's codes */
} control_t;
extern control_t control;
uint8_t keys_read(void);                    /* K_* of rules.h */
uint8_t key_row(uint8_t n);                 /* the 5 keys of half row n: 0 is CAPS SHIFT. 1 is down */
#define ROW_SPACE 7
#define ROW_A     1

#define MUSIC_TITLE 0
#define MUSIC_READY 1
#define MUSIC_OVER  2
#define ASK_NONE    0xFF
#define ASK_STOP    0xFE
extern volatile uint8_t music_ask, fx_hush;
extern volatile uint16_t fx_asked[4];
extern volatile uint8_t fx_in, fx_out;
#define music_play(n) (music_ask = (n))
#define music_quiet() (music_ask = ASK_STOP)

/* Page audio: runs in the interrupt, 50 times a second. */
void *audio_tick(void);
void *audio_load(void);

/* Bank setup: loads everything. Returns SPO_OK or an error. */
void *setup_run(void);
/* Bank play: the whole game. */
void *play_init(void);
void *play_run(void);

#endif
