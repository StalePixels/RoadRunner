/* Start-up, then the game. This file has what must be in main memory at all
 * times: the interrupt, the clock, the keys and the calls for sound. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "input/input.h"
#include "game.h"
#include "rules/rules.h"

volatile uint8_t frames;
uint8_t hertz60;
control_t control;
volatile uint8_t music_ask = ASK_STOP, fx_hush;
volatile uint16_t fx_asked[4];
volatile uint8_t fx_in, fx_out;
uint8_t load_buffer[384];               /* src/setup */

/* 32 bytes on a boundary of 32: hardware IM2 needs that. */
static uint8_t vectors_room[63];

static void frame_interrupt(void)
{
    static uint8_t sixth;

    ++frames;
    if (hertz60 && ++sixth == 6) {          /* 5 ticks in 6 frames are 50 a second */
        sixth = 0;
        return;
    }
    sp_far8(audio_tick, PAGE_AUDIO);
}

void frame_wait(void)
{
    uint8_t f = frames;

    while (f == frames)
        ;
}

void sound_ask(uint16_t record)
{
    uint8_t n = fx_in;

    fx_asked[n] = record;
    fx_in = (n + 1) & 3;
}

uint8_t key_row(uint8_t n)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << n) << 8 | 0xFE) & 0x1F;
}

/* A code of the original: the half row in bits 0 to 2, from SPACE's up, and
 * the key in bits 3 to 5, from the inner one out. */
static uint8_t key_down(uint8_t code)
{
    return key_row(7 - (code & 7)) & (0x10 >> (code >> 3));
}

uint8_t keys_read(void)
{
    uint8_t k = 0;

    if (control.stick)
        return sp_joy1_read() & 0x1F;
    if (key_down(control.keys[0]))
        k = K_LEFT;
    else if (key_down(control.keys[1]))
        k = K_RIGHT;
    if (key_down(control.keys[2]))
        k |= K_UP;
    else if (key_down(control.keys[3]))
        k |= K_DOWN;
    if (key_down(control.keys[4]))
        k |= K_FIRE;
    return k;
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (sp_far16(setup_run, SP_BANK16(SETUP_BANK)) != SPO_OK) {
        ZXN_NEXTREG(0x4A, 0xE0);      /* the card failed: a red screen */
        ZXN_NEXTREG(0x69, 0);
        ZXN_NEXTREG(0x68, 0x80);
        for (;;)
            ;
    }
    sp_far16(play_init, SP_BANK16(PLAY_BANK));
    hertz60 = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors_room + 31) & 0xFFE0), frame_interrupt);
    for (;;)
        sp_far16(play_run, SP_BANK16(PLAY_BANK));
}
