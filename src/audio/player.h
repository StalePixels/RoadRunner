/* The tunes and the effects, from the data in the player's file. docs/map.md
 * has both formats. sound_tick runs 50 times a second.
 *
 * TUNE(a) is where address a of the original's bank 3 is, from 0xC000 on, and
 * FX(a) where an address of its effects is, 0x6D00 to 0x6DFF.
 */
#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>

/* tune_base and fx_base are the data's place less its old address. With
 * tune_data + (a - 0xC000) in one expression, zsdcc loses the high byte of a. */
extern const uint8_t *tune_base, *fx_base;
#define TUNE(a) (tune_base + (a))
#define FX(a)   (fx_base + (a))

#define AY_REGS 11
extern uint8_t music_ay[AY_REGS], fx_ay[AY_REGS];

void music_start(uint8_t tune);     /* 0 the title, 1 get ready, 2 game over */
void music_stop(void);
void music_tick(void);              /* fills music_ay */
void fx_start(uint16_t record);
void fx_stop(void);
void fx_tick(void);                 /* fills fx_ay */

#endif
