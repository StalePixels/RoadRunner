/* Bank play: the rules, the view and the pages between the scenes. */
#ifndef PLAY_PLAY_H
#define PLAY_PLAY_H

#include <stdint.h>
#include "game.h"
#include "rules/rules.h"

/* The rules and the view read the game's tables at 0x4000. The tilemap is
 * then out of reach. */
#define rules_map()   do { slot2(PAGE_GAME); slot3(PAGE_GAME + 1); } while (0)
#define rules_unmap() do { slot2(10); slot3(11); } while (0)

/* --- view.c ------------------------------------------------------------------ */
extern uint8_t view_missed;                 /* sprites or patterns with no place, for a test */
extern uint8_t view_count;                  /* sprites of the last picture */
void view_init(void);
void view_reset(void);                      /* hides all sprites and forgets the patterns */
void view_clip(uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1);
void view_begin(void);
/* A picture of the original, with its top left corner at x, y of the screen. */
void view_picture(uint16_t address, int16_t x, int16_t y, uint8_t mirror);
/* The things between the last pass and this one: f is 0 to 32. */
void view_keep(void);                       /* before a pass: where they are now */
void view_things(uint8_t f, uint8_t top);
void view_pair(uint8_t f);                  /* only the two of the scene after a run */
void view_show(void);                       /* after the beam: patterns, then attributes */
uint8_t part(uint8_t f, uint8_t n);         /* n * f / 32 */
void scroll_init(void);
void scroll_set(uint8_t x);                 /* for the play area, from the next frame on */

/* --- pages.c ----------------------------------------------------------------- */
void dissolve(void);                        /* the screen goes to black, 8 steps */
void menu(void);
void demo(void);                            /* the title pages, until fire */
void ready_page(void);
void done_page(void);
void lost_page(uint8_t caught);
void won_page(void);
void over_page(void);
void meeting(void);
void fire_wait(void);
/* The time for the next picture: waits, and adds what has gone by to *t. */
void clock_wait(uint16_t *t);
extern uint16_t pass_room, pass_road;       /* the length of a pass, in 1/256 frames */

#endif
