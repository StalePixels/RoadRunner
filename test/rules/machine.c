/* The original in a small Spectrum: a Z80, 64K, the keys, and bank 3 of a 128K.
 * test/rules/original.py drives it. */
#include <stdlib.h>
#include <string.h>
#include "z80/z80.h"

static z80 cpu;
static uint8_t ram[65536], bank3[16384], bank0[16384];
static uint8_t keys[8], kempston, paged;
static int32_t rnd = -1;            /* the next value of R, or -1 for the real one */
static unsigned char ay[16], ay_reg;
static unsigned long outs;
static uint32_t beep_at[200000];
static int beeps;

uint8_t *m_ram(void) { return ram; }
uint8_t *m_bank3(void) { return bank3; }
uint8_t *m_keys(void) { return keys; }
uint8_t *m_ay(void) { return ay; }
uint32_t *m_beeps(void) { return beep_at; }
int m_beep_count(int clear) { int n = beeps; if (clear) beeps = 0; return n; }
void m_kempston(int v) { kempston = v; }
void m_random(int v) { rnd = v; }
unsigned long m_cycles(void) { return cpu.cyc; }
int m_reg(int n)
{
    switch (n) {
    case 0: return cpu.pc;  case 1: return cpu.sp; case 2: return cpu.ix;
    case 3: return cpu.a;   case 4: return cpu.h << 8 | cpu.l;
    case 5: return cpu.d << 8 | cpu.e; case 6: return cpu.b << 8 | cpu.c;
    case 7: return cpu.iff1; case 8: return cpu.cf; case 9: return cpu.halted;
    }
    return -1;
}
void m_jump(int pc) { cpu.pc = pc; }

static uint8_t rd(void *u, uint16_t a) { return ram[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { if (a >= 0x4000) ram[a] = v; }
static uint8_t in(z80 *z, uint8_t p)
{
    uint8_t high = 0, v = 0x1f;
    int i;
    if (p == 0x1f) return kempston;
    if (p == 0xfd) return ay[ay_reg];
    if (p != 0xfe) return 0xff;
    /* IN A,(n) has A on the high half of the bus, IN r,(C) has B */
    high = ram[(uint16_t)(z->pc - 2)] == 0xdb ? z->a : z->b;
    for (i = 0; i < 8; i++)
        if (!(high >> i & 1)) v &= ~keys[i];
    return v | 0xa0;
}
static void page(uint8_t v)
{
    if ((v & 7) == (paged & 7)) { paged = v; return; }
    if ((paged & 7) == 3) memcpy(bank3, ram + 0xc000, 16384); else memcpy(bank0, ram + 0xc000, 16384);
    memcpy(ram + 0xc000, (v & 7) == 3 ? bank3 : bank0, 16384);
    paged = v;
}
static void out(z80 *z, uint8_t p, uint8_t v)
{
    if (p == 0xfe) { if (beeps < 200000) beep_at[beeps++] = (uint32_t)cpu.cyc << 1 | (v >> 4 & 1); return; }
    if (p == 0xfd) {
        if (z->b == 0x7f) page(v);
        else if (z->b == 0xff) ay_reg = v & 15;
        else if (z->b == 0xbf) ay[ay_reg] = v;
    }
}
/* The instructions of the Next that zsdcc uses. Returns 1 when it was one. */
static int next_step(void)
{
    uint8_t *p = ram + cpu.pc;
    uint16_t hl = cpu.h << 8 | cpu.l, de = cpu.d << 8 | cpu.e, bc = cpu.b << 8 | cpu.c, n = p[2] | p[3] << 8;
    int size = 2, b = cpu.b & 31;

    if (p[0] != 0xed) return 0;
    switch (p[1]) {
    case 0x23: cpu.a = cpu.a << 4 | cpu.a >> 4; break;
    case 0x27: b = cpu.a & p[2]; cpu.zf = !b; cpu.sf = b >> 7; cpu.cf = 0; size = 3; break;
    case 0x28: de <<= b; break;
    case 0x29: de = (int16_t)de >> b; break;
    case 0x2a: de = b > 15 ? 0 : de >> b; break;
    case 0x30: de = cpu.d * cpu.e; break;
    case 0x31: hl += cpu.a; break;
    case 0x32: de += cpu.a; break;
    case 0x33: bc += cpu.a; break;
    case 0x34: hl += n; size = 4; break;
    case 0x35: de += n; size = 4; break;
    case 0x36: bc += n; size = 4; break;
    case 0x8a: cpu.sp -= 2; ram[cpu.sp] = p[3]; ram[(uint16_t)(cpu.sp + 1)] = p[2]; size = 4; break;
    default: return 0;
    }
    cpu.h = hl >> 8; cpu.l = hl; cpu.d = de >> 8; cpu.e = de; cpu.b = bc >> 8; cpu.c = bc;
    cpu.pc += size; cpu.cyc += 8;
    return 1;
}
static unsigned long next_int;
static void m_reset_time(void) { next_int = 0; }
void m_init(void)
{
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
    memset(ram, 0, sizeof ram); memset(bank3, 0, sizeof bank3); memset(keys, 0, sizeof keys);
    memset(ay, 0, sizeof ay); ay[7] = 0x3f;
    kempston = 0; paged = 0x10; rnd = -1; beeps = 0; m_reset_time();
}
/* Runs until PC is one of the stops, or for `limit` T-states. Returns the PC. */
int m_run(const uint16_t *stop, int n, unsigned long limit, int frame)
{
    unsigned long end = cpu.cyc + limit;
    int i, first = 1;
    while (cpu.cyc < end) {
        if (!first && !cpu.halted)
            for (i = 0; i < n; i++) if (cpu.pc == stop[i]) return cpu.pc;
        first = 0;
        if (cpu.cyc >= next_int) { next_int += frame; if (next_int < cpu.cyc) next_int = cpu.cyc + frame; z80_gen_int(&cpu, 0xff); }
        else if (cpu.int_pending && cpu.cyc > next_int - frame + 32) cpu.int_pending = 0;
        if (rnd >= 0 && cpu.pc == 0xe93e) cpu.r = rnd - 2;  /* LD A,R there gives rnd */
        if (!next_step()) z80_step(&cpu);
    }
    return -1;
}
void m_state(uint8_t *p) { memcpy(p, &cpu, sizeof cpu); p += sizeof cpu; memcpy(p, ram, 65536); p += 65536; memcpy(p, bank3, 16384); p += 16384; memcpy(p, bank0, 16384); }
