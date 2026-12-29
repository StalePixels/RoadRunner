/* src/rules on this computer, for test/rules/rules.py. */
#include <string.h>
#include "rules/rules.h"
uint8_t orig_memory[65536];
uint16_t asked[16];
uint8_t asks;
void sound_ask(uint16_t r) { if (asks < 16) asked[asks++] = r; }
void h_load(const uint8_t *m) { memcpy(orig_memory, m, 65536); memcpy(start_data, m + 0xD3A0, sizeof start_data); }
/* the things as the original keeps them: 32 bytes each */
void h_things(uint8_t *o)
{
    int i;
    memset(o, 0, 32 * THINGS);
    for (i = 0; i < THINGS; i++, o += 32) {
        thing_t *p = things + i;
        o[0] = p->flags; o[1] = p->type; o[2] = p->x; o[3] = p->w; o[4] = p->y; o[5] = p->h; o[6] = p->frame;
        o[7] = p->art; o[8] = p->art >> 8; o[9] = p->dx; o[10] = p->dy; o[11] = p->dir; o[12] = p->timer; o[13] = p->item;
        o[14] = p->cool; o[15] = p->bits; o[16] = p->state; o[18] = p->wait; o[19] = p->loops; o[20] = p->base;
        o[21] = p->script; o[22] = p->script >> 8;
    }
}
/* the state in the order of rules.py's list */
void h_state(uint8_t *o)
{
    uint8_t s[] = { game.scene, game.lives, game.energy, game.shown_energy, game.score[0], game.score[1], game.score[2],
        game.minutes + '0', game.tens + '0', game.seconds + '0', game.tick, game.passes, game.passes >> 8, game.item, game.item_time,
        game.jump, game.stride, game.chase, game.caught, game.scroll, game.events, game.events >> 8 };
    memcpy(o, s, sizeof s);
}
void h_set(int scene, int energy, int lives) { rules_new_game(); game.scene = scene; game.energy = energy; game.lives = lives; game.fire_held = game.stride = 0; }
void h_noise(int v) { rule_noise = v; }
void h_poke(int n, int v) { if (n == 0) game.energy = v; else if (n == 1) game.cheat = v; }
