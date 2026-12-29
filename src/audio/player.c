#include <stdint.h>

#include "audio/player.h"

uint8_t music_ay[AY_REGS], fx_ay[AY_REGS];

/* --- the tunes -------------------------------------------------------------- */

typedef struct {
    uint8_t on, again;
    uint16_t base, at;          /* a list of values, and the next one */
} list_t;

typedef struct {
    uint16_t order;             /* the numbers of its patterns */
    uint16_t back;              /* after a call of a part */
    uint16_t next;              /* its commands */
    uint8_t called, left, note, loud, shift, volume;
    list_t vol, tone, noise;
} part_t;

/* Parts in the order in which they run. The second has AY channel C, and the
 * third, which can have noise, channel B. */
static part_t parts[3];
static uint8_t playing, loud, mixer = 0x3F;
static const uint8_t channel[3] = { 0, 2, 1 };
static const uint8_t song_list[3] = { 0, 4, 2 };
static const uint16_t patterns[3] = { 0xC854, 0xC86C, 0xC860 };

#define word(p) ((uint16_t)((p)[0] | (p)[1] << 8))

/* The next pattern of part n. Returns 0 at the end of the tune. */
static uint8_t pattern(uint8_t n)
{
    part_t *p = &parts[n];
    uint8_t v = *TUNE(p->order);

    ++p->order;
    if (v == 0xFF) {
        v = *TUNE(p->order);
        if (v == 0xFF && !n)
            return 0;
        p->order -= v;
        v = *TUNE(p->order);
        ++p->order;
    }
    p->next = word(TUNE(patterns[n] + (v << 1)));
    return 1;
}

void music_start(uint8_t tune)
{
    uint8_t n;
    uint16_t list = 0xC827 + tune * 6;

    playing = 0;
    for (n = 0; n != 3; ++n) {
        parts[n].order = word(TUNE(list + song_list[n]));
        pattern(n);
        parts[n].called = 0;
        parts[n].left = 1;
    }
    if (!parts[2].noise.base)       /* no tune sets it: the player starts with it */
        parts[2].noise.base = word(TUNE(0xC6DC));
    playing = loud = 1;
}

void music_stop(void)
{
    playing = 0;
}

static uint8_t list_next(list_t *l)
{
    uint8_t v;

    if (l->again) {
        l->again = 0;
        l->at = l->base;
    }
    while ((v = *TUNE(l->at)) == 0x80)
        l->at -= *TUNE(l->at + 1);
    ++l->at;
    return v;
}

#define MIX(set, clear) mixer = (mixer | (set)) & ~(clear)

/* The commands of part n up to the next one that takes time. */
static uint8_t commands(uint8_t n)
{
    part_t *p = &parts[n];
    const uint8_t *c;
    uint8_t op, tone = 1 << channel[n], noise = 8 << channel[n];

    for (;;) {
        c = TUNE(p->next);
        op = c[0];
        ++p->next;
        switch (op) {
        case 0x00: p->loud = c[1]; ++p->next; continue;
        case 0x03: p->shift = 7 - (c[1] >> 2); ++p->next; continue;
        case 0x06: p->vol.base = word(c + 1); p->next += 2; continue;
        case 0x09: p->tone.base = word(c + 1); p->next += 2; continue;
        case 0x12: p->back = p->next + 2; p->called = 1; p->next = word(c + 1); continue;
        case 0x2D:
            if (!pattern(n))
                return 0;
            continue;
        case 0x2A:                              /* longer */
            break;
        case 0x27:                              /* the note again */
            p->vol.again = p->tone.again = p->noise.again = 1;
            break;
        case 0x30:                              /* a note */
            p->vol.again = p->tone.again = 1;
            /* fall through */
        case 0x21:                              /* a note that goes on */
            p->vol.on = p->tone.on = 1;
            p->noise.on = 0;
            p->note = c[1];
            ++p->next;
            MIX(noise, tone);
            break;
        case 0x0C:
            if (n == 2) {
                p->noise.base = word(c + 1);
                p->next += 2;
                continue;
            }
            /* fall through */
        case 0x0F:
            if (p->called) {
                p->called = 0;
                p->next = p->back;
            }
            continue;
        case 0x1B:
        case 0x1E:
            if (n == 2) {                       /* a note with noise */
                if (op == 0x1B)
                    p->vol.again = p->tone.again = p->noise.again = 1;
                p->vol.on = p->tone.on = p->noise.on = 1;
                p->note = c[1];
                ++p->next;
                MIX(0, noise | tone);
                break;
            }
            p->vol.again = p->tone.again = 1;
            break;
        case 0x24:
            if (n == 2) {                       /* noise */
                p->vol.again = p->noise.again = 1;
                p->vol.on = p->noise.on = 1;
                p->tone.on = 0;
                MIX(tone, noise);
                break;
            }
            p->vol.again = p->tone.again = 1;
            break;
        case 0x15:
        case 0x18:                              /* silence */
            p->vol.on = p->tone.on = 0;
            p->volume = 0;
            break;
        default:
            continue;
        }
        p->left = *TUNE(p->next);
        ++p->next;
        return 1;
    }
}

void music_tick(void)
{
    uint8_t n, v;
    uint16_t period;
    part_t *p;

    if (!playing) {
        if (loud) {
            music_ay[8] = music_ay[9] = music_ay[10] = 0;
            loud = 0;
        }
        return;
    }
    for (n = 0, p = parts; n != 3; ++n, ++p) {
        if (!--p->left && !commands(n)) {
            playing = 0;
            music_tick();
            music_ay[7] = mixer;
            return;
        }
        if (p->vol.on) {
            v = list_next(&p->vol) + p->loud;
            p->volume = v & 0x80 ? 0 : v;
        }
        if (p->tone.on) {
            v = list_next(&p->tone) + p->note;
            period = word(TUNE(0xC000 + (v << 1))) >> p->shift;
            v = channel[n] << 1;
            music_ay[v] = period;
            music_ay[v + 1] = period >> 8;
        }
        if (p->noise.on)
            music_ay[6] = list_next(&p->noise);
        music_ay[8 + channel[n]] = p->volume;
    }
    music_ay[7] = mixer;
}

/* --- the effects ------------------------------------------------------------- */

/* A count runs down to 0, then the value moves and the count starts again. */
typedef struct {
    uint8_t on, mask, life;
    uint16_t period;
    uint8_t slide_left, slide_wait, swing_left, swing_wait;
    uint16_t slide, swing;
    uint8_t vol_left, vol_wait, noise_left, noise_wait;
    uint16_t vol, noise;
} fx_t;

static fx_t effects[3];
static uint8_t fx_mixer = 0x3F;

void fx_start(uint16_t record)
{
    const uint8_t *r = FX(record);
    fx_t *f = effects;
    uint8_t n = 0, mask = r[0];

    while (f->on && n != 2) {
        ++f;
        ++n;
        mask = mask << 1 | 1;
    }
    if (n == 2)
        fx_mixer |= 0x24;
    f->on = 1;
    f->mask = mask & 0x3F;
    fx_mixer &= f->mask;
    f->life = r[1];
    f->slide_left = f->swing_left = f->vol_left = f->noise_left = 1;
    f->slide_wait = r[4];
    f->slide = word(r + 5);
    f->swing_wait = r[7];
    f->swing = word(r + 8);
    f->period = word(r + 2) - (f->swing >> 1);
    f->vol_wait = r[10];
    f->vol = word(r + 11);
    f->noise_wait = r[13];
    f->noise = word(r + 14);
}

void fx_stop(void)
{
    effects[0].on = effects[1].on = effects[2].on = 0;
    fx_mixer = 0x3F;
    fx_ay[8] = fx_ay[9] = fx_ay[10] = 0;
    fx_ay[7] = 0x3F;
}

void fx_tick(void)
{
    fx_t *f;
    uint8_t n, v;

    for (n = 0, f = effects; n != 3; ++n, ++f) {
        if (!f->on)
            continue;
        if (!f->life--) {
            f->on = 0;
            fx_mixer |= ~f->mask & 0x3F;
            continue;
        }
        if (!--f->slide_left) {
            f->slide_left = f->slide_wait;
            f->period += f->slide;
        }
        if (!--f->swing_left && f->swing_wait != 0xFF) {
            f->swing_left = f->swing_wait;
            f->period += f->swing;
            /* the high byte has no carry from the low one */
            v = f->swing >> 8;
            f->swing = (uint8_t)~v << 8 | (uint8_t)-(uint8_t)f->swing;
        }
        v = n << 1;
        fx_ay[v] = f->period;
        fx_ay[v + 1] = f->period >> 8;
        if (!--f->vol_left) {
            f->vol_left = f->vol_wait;
            fx_ay[8 + n] = *FX(f->vol);
            f->vol = (f->vol & 0xFF00) | (uint8_t)(f->vol + 1);
        }
        if (!--f->noise_left) {
            f->noise_left = f->noise_wait;
            fx_ay[6] = *FX(f->noise);
            f->noise = (f->noise & 0xFF00) | (uint8_t)(f->noise + 1);
        }
    }
    fx_ay[7] = fx_mixer;
}
