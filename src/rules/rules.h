/* The rules of the game, from docs/map.md. They change the state and never the
 * screen. They run once for each pass: 3 steps of 1/50 s in a room.
 *
 * The numbers of the game are in the player's file. ORIG(a) is where address a
 * of the original is, for 0x5B00 to 0x9AFF. On the Next, rules_map puts those
 * two pages at 0x4000 before the rules run.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#ifdef HOST
extern uint8_t orig_memory[65536];
#define ORIG(a) (orig_memory + (a))
#else
#define ORIG(a) ((const uint8_t *)((a) - 0x1B00))
#endif
#define ORIG_WORD(a) ((uint16_t)(ORIG(a)[0] | ORIG(a)[1] << 8))

#define THINGS   16
#define PLAYER   0
#define SEED     1              /* the heap of bird seed in a room */
#define FIRST    2              /* the first of those that the level brings */
#define COYOTE   2              /* in a scrolling scene */

/* thing.flags */
#define F_ON     0x01
#define F_ONE    0x02           /* one picture, no animation */
#define F_COUNT  0x04           /* animated by frame */
#define F_BY_Y   0x08           /* animated by y, else by x */
#define F_MIRROR 0x10
#define F_TWO    0x20           /* two pictures by x, not four */
#define F_CHASE  0x40           /* the Coyote behind the player */
#define F_GHOST  0x80           /* touches nothing */

/* thing.bits: what it does. The player uses the first four for his state. */
#define B_SCRIPT 0x01           /* follows a script */
#define B_THROWS 0x02
#define B_BURSTS 0x04           /* bursts on the ground, else a puff */
#define B_TIMED  0x08
#define B_ITEM   0x10
#define B_KNOCKS 0x20
#define B_NEAR_Y 0x40           /* its y counts from that of the player */
#define B_RETURN 0x80           /* comes back after it leaves */
#define P_JUMP   0x01
#define P_PECK   0x02
#define P_DUCK   0x04
#define P_HIT    0x08
#define S_BAD    0x02           /* the seed is bad */

/* thing.state */
#define T_ENDING 0x01
#define T_AWAY   0x04

typedef struct {
    uint8_t flags, type, x, w, y, h, frame;
    uint16_t art;               /* a picture, or a table of pictures, in the original */
    uint8_t dx, dy, dir, timer, item, cool, bits, state, wait, loops, base;
    uint16_t script;
} thing_t;

typedef struct {
    uint8_t scene;              /* 0 to 7. An odd one scrolls */
    uint8_t lives, energy, shown_energy;
    uint8_t score[3];           /* decimal, high digits first */
    uint8_t minutes, tens, seconds, tick;       /* the clock */
    uint16_t passes;
    uint8_t item, item_time, jump, stride;
    uint8_t chase, caught, chance, fire_held, cheat;
    uint8_t scroll, column;     /* 0, 4, 8 or 12 pixels; the map column at the left */
    uint16_t map, events, throws;
} state_t;

extern thing_t things[THINGS];
extern state_t game;
extern uint8_t rule_noise;      /* the free-running number of rnd */
#ifdef HOST
extern uint16_t asked[16];
extern uint8_t asks;
#endif

/* what a pass gives */
#define PASS_ON      0
#define PASS_STARVED 1          /* the energy is gone */
#define PASS_CAUGHT  2          /* the Coyote has him */
#define PASS_DONE    3          /* the clock is at the end */

/* keys */
#define K_RIGHT 0x01
#define K_LEFT  0x02
#define K_DOWN  0x04
#define K_UP    0x08
#define K_FIRE  0x10

void rules_new_game(void);
void rules_scene(void);                 /* starts game.scene */
uint8_t rules_pass(uint8_t keys);
void rules_things(void);                /* the things alone: the scene after a scrolling level */
void rules_meeting(void);               /* that scene, from its start */

/* The start records are outside ORIG: 0xD3A0, 0x8E bytes. */
extern uint8_t start_data[0x8E];
#define START(a) (start_data + ((a) - 0xD3A0))

/* A sound of the original, by the address of its record. In main memory. */
void sound_ask(uint16_t record);

#endif
