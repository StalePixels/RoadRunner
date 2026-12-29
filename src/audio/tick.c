/* Page audio, 50 times a second in the interrupt: takes what the game asks for
 * and writes the AY chips. The tunes are on the first one, the effects on the
 * second. No other code writes to them. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game.h"
#include "audio/player.h"

static uint8_t tune_data[0x0EBE], fx_data[0x100];
const uint8_t *tune_base, *fx_base;

static void chip_write(uint8_t chip, const uint8_t *ay)
{
    uint8_t r;

    z80_outp(0xFFFD, chip);
    for (r = 0; r != AY_REGS; ++r) {
        z80_outp(0xFFFD, r);
        z80_outp(0xBFFD, ay[r]);
    }
}

void *audio_tick(void)
{
    uint8_t n = music_ask;

    if (n != ASK_NONE) {
        music_ask = ASK_NONE;
        if (n == ASK_STOP)
            music_stop();
        else
            music_start(n);
    }
    if (fx_hush) {
        fx_hush = 0;
        fx_out = fx_in;
        fx_stop();
    }
    while (fx_out != fx_in) {
        fx_start(fx_asked[fx_out]);
        fx_out = (fx_out + 1) & 3;
    }
    music_tick();
    fx_tick();
    chip_write(0xFF, music_ay);
    chip_write(0xFE, fx_ay);
    return 0;
}

/* Copies the data of both from the player's file. Runs once. */
void *audio_load(void)
{
    slot0(PAGE_TUNES);
    memcpy(tune_data, (const void *)0x0000, sizeof tune_data);
    slot0(G_PAGE(0x6D00));
    memcpy(fx_data, (const void *)G_OFS(0x6D00), sizeof fx_data);
    slot0(0xFF);
    tune_base = tune_data;
    tune_base -= 0xC000;
    fx_base = fx_data;
    fx_base -= 0x6D00;
    fx_stop();
    return 0;
}
