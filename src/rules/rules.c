#include <stdint.h>
#include <string.h>

#include "rules/rules.h"

thing_t things[THINGS];
state_t game;
uint8_t rule_noise;
uint8_t start_data[0x8E];

#define hero things[PLAYER]
#define scrolls() (game.scene & 1)

/* pictures and tables of the original */
#define ART_RUN     0x7D0A
#define ART_JUMP    0x7D12
#define ART_FAST    0x7D1A
#define ART_PECK    0x94E1
#define ART_DUCK    0x95A1
#define ART_GOOD    0x7DBE
#define ART_BAD     0x7DC6
#define ART_BURST   0x7DAE
#define ART_PUFF    0x7DB6
#define ART_200     0xBCA1
#define ART_400     0xBCC9
#define SCRIPT_CAUGHT 0x8E76

/* sounds */
#define SND_PECK  0x6D55
#define SND_ITEM  0x6D65
#define SND_STEP  0x6D75
#define SND_JUMP  0x6D95
#define SND_SEED  0x6DA5
#define SND_BURST 0x6DB5

/* game.item */
#define I_DOUBLE_SPEED  1
#define I_HALF_SPEED    2
#define I_DOUBLE_POINTS 3
#define I_DOUBLE_ENERGY 4
#define I_ENERGY        5
#define I_LIFE          6
#define I_DOUBLE_JUMP   7
#define I_SAFE          8
#define I_STUN          9

/* starts of the jump curves at 0x5B00 */
#define JUMP_NORMAL 0x4F
#define JUMP_SHORT  0x63
#define JUMP_SLOW   0x6E
#define JUMP_HIGH   0x95

static uint8_t rnd(void)
{
    uint8_t a = game.tick, c = rule_noise ^ (uint8_t)game.passes;

    a = (a << 3 | a >> 5) ^ c;
    game.chance = a << 1 | a >> 7;
    return game.chance;
}

static void score_add(uint8_t hundreds, uint8_t units)
{
    uint8_t add[3], i = 3, carry = 0, low, v;

    add[0] = 0; add[1] = hundreds; add[2] = units;
    while (i--) {
        low = (game.score[i] & 15) + (add[i] & 15) + carry;
        v = (game.score[i] >> 4) + (add[i] >> 4);
        if (low > 9) { low -= 10; ++v; }
        carry = v > 9;
        if (carry) v -= 10;
        game.score[i] = v << 4 | low;
    }
}

static void energy_add(uint8_t n)
{
    if (game.cheat)
        return;
    if (game.item == I_DOUBLE_ENERGY)
        n <<= 1;
    n += game.energy;
    if (n >= 0xF0)
        n = 0;
    else if (n >= 0x2F)
        n = 0x2F;
    game.energy = n;
}

/* Two spans of 8-bit numbers. The ends wrap, as in the original. */
static uint8_t spans(uint8_t a, uint8_t al, uint8_t b, uint8_t bl)
{
    if (a >= b)
        return (uint8_t)(b + bl) > a;
    return (uint8_t)(a + al) > b;
}

static uint8_t touch(const thing_t *a, const thing_t *b)
{
    if (a->flags & F_GHOST || (b->flags & (F_ON | F_GHOST)) != F_ON)
        return 0;
    return spans(a->x, a->w, b->x, b->w) && spans(a->y, a->h, b->y, b->h);
}

/* Makes a thing from template `kind`. Returns 0 when none of the n places
 * from p on is free. */
static uint8_t make(thing_t *p, uint8_t n, uint8_t kind, uint8_t x, uint8_t y, uint8_t bits, uint16_t script)
{
    const uint8_t *t;

    while (p->flags & F_ON) {
        if (!--n)
            return 0;
        ++p;
    }
    t = ORIG(ORIG_WORD(0x7B00 + (uint8_t)(kind << 1)));
    p->flags = t[0];
    p->type = t[1];
    p->x = x;
    p->w = t[2];
    p->base = p->y = y;
    if (bits & B_NEAR_Y)
        p->y += hero.y;
    p->h = t[3];
    p->frame = 0;
    p->art = t[4] | t[5] << 8;
    p->dx = p->dy = 2;
    p->dir = 0;
    p->timer = t[6];
    p->item = t[7];
    p->cool = 0;
    p->bits = bits;
    p->state = p->wait = p->loops = 0;
    p->script = script;
    return 1;
}

/* --- the player ------------------------------------------------------------ */

static void hero_stands(void)
{
    hero.flags &= ~F_ONE;
    hero.art = ART_RUN;
}

/* WORKAROUND(z88dk bank-static-local-init): the plain form is a static in
 * hero_pecks. In a bank, its first values would never get there. */
static thing_t beak = { F_ON, 0, 0, 8, 0, 8 };

static void hero_pecks(void)
{
    sound_ask(SND_PECK);
    hero.bits |= P_PECK;
    hero.flags |= F_ONE;
    hero.cool = 4;
    hero.art = ART_PECK;
    beak.x = hero.flags & F_MIRROR ? hero.x : hero.x + 12;
    beak.y = hero.y + 24;
    if (touch(&beak, &things[SEED]))
        things[SEED].bits |= 1;
}

static uint8_t hero_pass(uint8_t keys)
{
    uint8_t v;

    if (!game.energy) {
        if (!game.caught)
            return PASS_STARVED;
        if (!things[COYOTE].flags)
            return PASS_CAUGHT;
        keys = 0;
    } else if (hero.bits & P_HIT) {
        if (--hero.timer) {
            keys = hero.flags & F_MIRROR ? K_LEFT : K_RIGHT;
            goto forced;
        }
        hero.bits &= ~P_HIT;
        hero.dx = 4;
    }
    if (scrolls())
        keys &= K_UP;
    if (game.item == I_STUN)
        keys &= K_RIGHT | K_LEFT | K_DOWN;
forced:
    if (hero.bits & P_PECK) {
        if (--hero.cool)
            return PASS_ON;
        hero.bits &= ~P_PECK;
        hero_stands();
        return PASS_ON;
    }
    if (hero.bits & P_DUCK) {
        hero.bits &= ~P_DUCK;
        hero_stands();
    }
    if (!(hero.bits & (P_HIT | P_JUMP)) && keys & K_DOWN) {
        hero.bits |= P_DUCK;
        hero.flags |= F_ONE;
        hero.art = ART_DUCK;
        return PASS_ON;
    }
    if (keys & (K_RIGHT | K_LEFT)) {
        if (keys & K_RIGHT) {
            hero.flags &= ~F_MIRROR;
            v = hero.x + hero.dx;
        } else {
            hero.flags |= F_MIRROR;
            v = hero.x - hero.dx;
        }
        if (v >= 0x10 && v < 0xE0) {
            hero.x = v;
            if (!(hero.bits & P_JUMP)) {
                game.stride += hero.dx;
                if (game.stride >= 16) {
                    game.stride = 0;
                    sound_ask(SND_STEP);
                }
            }
        }
    }
    if (hero.bits & P_HIT)
        return PASS_ON;
    if (!(hero.bits & P_JUMP) && keys & K_UP) {
        hero.wait = game.jump;
        hero.bits |= P_JUMP;
        hero.art = ART_JUMP;
        hero.frame = 0;
        sound_ask(SND_JUMP);
    }
    if (hero.bits & P_JUMP) {
        v = *ORIG(0x5B00 + hero.wait);
        if (v == 0x80) {
            hero.bits &= ~P_JUMP;
            hero.art = scrolls() ? ART_FAST : ART_RUN;
        } else {
            ++hero.wait;
            hero.y += v;
        }
        return PASS_ON;
    }
    if (scrolls()) {
        hero.frame = (hero.frame + 2) & 15;
        return PASS_ON;
    }
    /* one peck for each press. The press is kept from scene to scene. */
    v = game.fire_held;
    game.fire_held = (keys & K_FIRE) != 0;
    if (game.fire_held && !v)
        hero_pecks();
    return PASS_ON;
}

/* --- the seed -------------------------------------------------------------- */

static void seed_pass(void)
{
    thing_t *p = &things[SEED];
    uint8_t v;

    if (scrolls())
        return;
    if (!(p->flags & F_ON)) {
        if (--p->cool)
            return;
        p->flags = F_ON | F_COUNT;
        p->frame = 0;
        p->timer = 0x70;
        v = rnd() & 0xF8;
        p->x = (uint8_t)(v + 0x18) < 0x28 ? 0x50 : v;
        if ((game.chance & 15) < 8) {
            p->bits &= ~S_BAD;
            p->art = ART_GOOD;
            sound_ask(SND_SEED);
        } else {
            p->bits |= S_BAD;
            p->art = ART_BAD;
        }
    }
    if (--p->timer) {
        if (!(p->bits & 1))
            return;
        p->bits &= ~1;
        if (p->bits & S_BAD) {
            energy_add(0xFF);
        } else {
            energy_add(1);
            score_add(0, 0x10);
        }
        if (++p->frame != 16)
            return;
    }
    p->flags = 0;
    p->cool = 0x50;
}

/* --- the things of the level ------------------------------------------------ */

static void events_pass(void)
{
    const uint8_t *e;

    for (;;) {
        e = ORIG(game.events);
        if (e[0] != (uint8_t)game.passes || e[1] != (uint8_t)(game.passes >> 8))
            return;
        /* With no free place the original goes on from the middle of the
         * event, and reads the rest of the list from there. */
        game.events += make(&things[FIRST], 10, e[2], e[3], e[4], e[5], e[6] | e[7] << 8) ? 8 : 2;
    }
}

/* Runs a script to its next wait or direction. Returns 1 when it ends. */
static uint8_t script_run(thing_t *p)
{
    const uint8_t *s;
    uint16_t pc;
    uint8_t v;

    if (p->wait) {
        --p->wait;
        return 0;
    }
    pc = p->script;
    for (;;) {
        s = ORIG(pc);
        switch (s[0]) {
        case 0x10:                              /* wait, with a direction */
            p->wait = s[1] - 1;
            p->dir = s[2];
            p->script = pc + 3;
            return 0;
        case 0x11:                              /* repeat */
            if (!p->loops)
                p->loops = s[1];
            else if (!--p->loops) {
                pc += 3;
                break;
            }
            pc += 2 - s[2];
            break;
        case 0x12:                              /* back */
            pc += 1 - s[1];
            break;
        case 0x13:
            pc = s[1] | s[2] << 8;
            break;
        case 0x14:                              /* speed */
            p->dx = s[1] >> 4;
            p->dy = s[1] & 15;
            pc += 2;
            break;
        case 0x15:                              /* picture */
            p->art = s[1] | s[2] << 8;
            p->flags = s[3];
            p->frame = 0;
            pc += 4;
            break;
        case 0x16:                              /* shape */
            p->type = s[1];
            p->x += s[2];
            p->w = s[3];
            p->y += s[4];
            p->h = s[5];
            pc += 6;
            break;
        case 0x17:
            p->flags ^= F_MIRROR;
            ++pc;
            break;
        case 0x19:                              /* when the player is right of it */
            pc = hero.x >= p->x ? s[1] | s[2] << 8 : pc + 3;
            break;
        case 0x1A:                              /* when the player is near */
            v = hero.x >= p->x ? hero.x - p->x : p->x - hero.x;
            pc = v < s[1] ? s[2] | s[3] << 8 : pc + 4;
            break;
        case 0x1B:                              /* a new thing */
            make(&things[FIRST], 10, s[1], p->x + s[2], p->y + s[3], s[4], s[5] | s[6] << 8);
            pc += 7;
            break;
        case 0x1C:
            return 1;
        case 0x1E:                              /* the flags of another thing, by its old address */
            things[(uint8_t)(s[1] - 0x80) >> 5].flags = s[3];
            pc += 4;
            break;
        case 0x1F:
            things[3].flags = 0;
            return 1;
        default:
            p->dir = s[0];
            p->script = pc + 1;
            return 0;
        }
    }
}

static void item_taken(thing_t *p)
{
    uint8_t v = p->item;

    if (v) {
        game.item = v;
        switch (v) {
        case I_ENERGY:
            energy_add(16);
            break;
        case I_LIFE:
            if (game.lives != 9)
                ++game.lives;
            break;
        case I_DOUBLE_SPEED:
            hero.dx = 8;
            game.jump = JUMP_SHORT;
            game.item_time = 0x70;
            break;
        case I_HALF_SPEED:
            hero.dx = 2;
            game.jump = JUMP_SLOW;
            game.item_time = 0x70;
            break;
        case I_DOUBLE_JUMP:
            game.jump = JUMP_HIGH;
            /* fall through */
        default:
            game.item_time = 0x70;
        }
    }
    p->flags = F_GHOST | F_ONE | F_ON;
    p->h = 10;
    p->timer = 16;
    p->bits |= B_TIMED;
    p->art = ART_200;
    v = 2;
    if (game.item == I_DOUBLE_POINTS) {
        p->art = ART_400;
        v = 4;
    }
    score_add(v, 0);
    sound_ask(SND_ITEM);
}

static void leaves(thing_t *p)
{
    if (p->bits & B_RETURN) {
        p->state |= T_AWAY;
        p->cool = p->timer;
    } else {
        p->flags = 0;
    }
}

static void burst(thing_t *p, uint16_t art)
{
    p->art = art;
    p->flags = (p->flags | F_GHOST | F_COUNT) & ~F_ONE;
    p->frame = 0;
    p->state |= T_ENDING;
    p->type = 2;
    sound_ask(SND_BURST);
}

static void ends(thing_t *p)
{
    if (p->bits & B_BURSTS)
        burst(p, ART_BURST);
    else
        leaves(p);
}

static void throws(thing_t *p)
{
    const uint8_t *t;

    if (p->cool) {
        --p->cool;
        return;
    }
    if ((uint8_t)(hero.x - p->x + 0x40) & 0x80)
        return;
    if (rnd() < 0x90)
        return;
    t = ORIG(ORIG_WORD(game.throws + (game.chance & 6)));
    if (make(&things[8], 4, t[0], p->x + 8, p->y + 16, t[1], t[2] | t[3] << 8))
        p->cool = 0x1C;
}

static void thing_pass(thing_t *p)
{
    uint8_t v, hit, d;

    if (p->flags & F_CHASE) {
        /* the less energy, the faster he comes */
        if (!game.cheat && !--game.chase) {
            game.chase = game.energy;
            v = p->x + 2;
            if (v != 0xE0)
                p->x = v;
        }
        goto meet;
    }
    if (p->state & T_AWAY) {
        if (--p->cool)
            return;
        p->flags &= ~F_GHOST;
        p->state &= ~T_AWAY;
        p->x = p->dir & 1 ? 0 : 0xF0;
        p->y = hero.y + p->base;
    }
    if (p->state & T_ENDING) {
        if (p->frame != 15)
            goto meet;
        score_add(game.item == I_DOUBLE_POINTS ? 2 : 1, 0);
        leaves(p);
        return;
    }
    if (p->bits & B_SCRIPT && script_run(p)) {
        ends(p);
        return;
    }
    if (p->bits & B_TIMED && !--p->timer) {
        ends(p);
        return;
    }
    d = p->dir;
    if (d & 3) {
        v = d & 1 ? p->x + p->dx : p->x - p->dx;
        if (v >= 0xF0 && v < 0xF8) {
            leaves(p);
            return;
        }
        p->x = v;
    }
    if (d & 12) {
        v = d & 4 ? p->y + p->dy : p->y - p->dy;
        if (v >= 0x70) {
            burst(p, p->bits & B_BURSTS ? ART_BURST : ART_PUFF);
            return;
        }
        p->y = v;
    }
meet:
    v = hero.y;
    if (hero.bits & P_DUCK)
        hero.y += 8;
    hit = touch(p, &hero);
    hero.y = v;
    if (hit) {
        if (p->bits & B_KNOCKS) {
            if (!(hero.bits & (P_JUMP | P_PECK | P_DUCK))) {
                hero.bits |= P_HIT;
                hero.timer = 2;
                hero.dx = 8;
            }
        } else if (p->bits & B_ITEM) {
            item_taken(p);
            if (scrolls()) {
                leaves(p);
                return;
            }
        } else if (game.item != I_SAFE) {
            if (p->flags & F_CHASE) {
                game.energy = 0;
                game.caught = 1;
                p->flags &= ~F_CHASE;
                p->bits |= B_SCRIPT;
                p->script = SCRIPT_CAUGHT;
            } else {
                energy_add(p->item);
                p->flags |= F_GHOST;
            }
        }
    }
    if (p->flags & F_COUNT)
        p->frame = (p->frame + 1) & 15;
    if (p->bits & B_THROWS)
        throws(p);
}

void rules_things(void)
{
    thing_t *p;

    for (p = &things[FIRST]; p != &things[THINGS]; ++p)
        if (p->flags & F_ON)
            thing_pass(p);
}

/* --- energy, item and clock ------------------------------------------------- */

static uint8_t clock_pass(void)
{
    if (!game.energy || --game.tick)
        return 0;
    game.tick = 17;
    if (game.seconds) {
        --game.seconds;
        return 0;
    }
    game.seconds = 9;
    if (game.tens) {
        --game.tens;
        return 0;
    }
    game.tens = 5;
    if (game.minutes) {
        --game.minutes;
        return 0;
    }
    return 1;
}

uint8_t rules_pass(uint8_t keys)
{
    uint8_t v;

    ++game.passes;
    if (scrolls()) {
        game.scroll = (game.scroll + 4) & 15;
        if (!game.scroll)
            game.column = game.column == 30 ? 0 : game.column + 1;
    }
    v = hero_pass(keys);
    if (v)
        return v;
    seed_pass();
    events_pass();
    rules_things();
    if (game.shown_energy < game.energy)
        ++game.shown_energy;
    else if (game.shown_energy > game.energy)
        --game.shown_energy;
    if (game.item_time && !--game.item_time) {
        game.item = 0;
        hero.dx = 4;
        game.jump = JUMP_NORMAL;
    }
    return clock_pass() ? PASS_DONE : PASS_ON;
}

/* --- starts ------------------------------------------------------------------ */

/* A start record has the fields from the flags to the speed. */
static void set(thing_t *p, uint16_t from)
{
    const uint8_t *s = START(from);

    p->flags = s[0]; p->type = s[1]; p->x = s[2]; p->w = s[3]; p->y = s[4]; p->h = s[5];
    p->frame = s[6]; p->art = s[7] | s[8] << 8; p->dx = s[9];
}

void rules_new_game(void)
{
    game.scene = 0;
    game.score[0] = game.score[1] = game.score[2] = 0;
    game.lives = 3;
    game.energy = 8;
}

void rules_scene(void)
{
    const uint8_t *s = START(0xD3D5 + (game.scene << 3));
    uint8_t odd = scrolls();

    memset(things, 0, sizeof things);
    game.scroll = game.column = game.item = game.item_time = 0;
    game.passes = 0;
    game.shown_energy = game.caught = 0;
    game.chase = game.energy;
    set(&hero, odd ? 0xD3AA : 0xD3A0);
    if (odd) {
        set(&things[COYOTE], 0xD3C3);
        things[COYOTE].art = START(0xD3CC + game.scene)[0] | START(0xD3CD + game.scene)[0] << 8;
    }
    set(&things[SEED], 0xD3B4);
    things[SEED].timer = START(0xD3B4)[12];
    things[SEED].cool = START(0xD3B4)[14];
    game.jump = JUMP_NORMAL;
    game.minutes = 1;
    game.tens = odd ? 0 : 3;
    game.seconds = 0;
    game.tick = 17;
    game.map = s[0] | s[1] << 8;
    game.events = s[2] | s[3] << 8;
    game.throws = s[4] | s[5] << 8;
}

void rules_meeting(void)
{
    thing_t *p = &things[COYOTE];

    memset(&things[3], 0, sizeof(thing_t) * (THINGS - 3));
    p->flags = 0;
    p->bits = B_SCRIPT;
    p->type = 0;
    p->script = 0x8E60;
    p->x = 0x58;
    p->y = 0x48;
    p = &things[3];
    set(p, 0xD3A0);
    p->type = 0;
    p->bits = B_SCRIPT;
    p->script = 0x8E3B;
    p->x = 0x58;
    p->y = 0x48;
}
