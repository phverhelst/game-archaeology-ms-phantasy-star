/* Reference for the explorer's JavaScript Z80, the sound driver and the math
   routines. USA/Europe Rev 3 ROM.
   Build: gcc -O2 -I path/to/z80 tests/cpu_reference.c path/to/z80/z80.c -o cpu_reference
   Usage: cpu_reference ROM
   "P" lines: sound, frames, bytes sent, CRC, cycles
   "R" lines: routine, trial, 6 input registers | 5 registers, flags, cycles, instructions, RAM CRC, video CRC
   On standard error: comparison of the math routines with ordinary arithmetic. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"

static uint8_t rom[0x80000], ram[0x2000], vram[0x4000], page[3], addr_lo, status;
static int first = 1, code;
static uint16_t vaddr;
static unsigned long vwrites;
static uint8_t psg[1 << 16]; static int npsg;
static uint8_t ahead, ctl, sram[0x4000]; /* save memory */

static uint8_t rd(void *u, uint16_t a) {
    (void)u;
    if (a < 0x400) return rom[a];
    if (a >= 0x8000 && a < 0xC000 && ctl & 8) return sram[a & 0x3FFF];
    if (a < 0xC000) return rom[(page[a >> 14] & 31) * 0x4000 + (a & 0x3FFF)];
    return ram[a & 0x1FFF];
}
static void wr(void *u, uint16_t a, uint8_t v) {
    (void)u;
    if (a >= 0xC000) ram[a & 0x1FFF] = v;
    else if (a >= 0x8000 && ctl & 8) sram[a & 0x3FFF] = v;
    if (a == 0xFFFC) ctl = v;
    if (a >= 0xFFFD) page[a - 0xFFFD] = v;
}
static uint8_t in(z80 *z, uint8_t p) {
    (void)z;
    if (p >= 0xC0) return 0xFF;
    if (p >= 0x80) { uint8_t s = status; first = 1; if (p & 1) { status = 0; return s; }
        s = ahead; ahead = vram[vaddr]; vaddr = (vaddr + 1) & 0x3FFF; return s; }
    return p & 1 ? 0 : 0;
}
static void out(z80 *z, uint8_t p, uint8_t v) {
    (void)z;
    if (p >= 0x40 && p < 0x80 && npsg < 1 << 16) psg[npsg++] = v;
    if (p < 0x80 || p >= 0xC0) return;
    if (!(p & 1)) { first = 1; if (code != 3) { vram[vaddr] = v; vwrites++; } vaddr = (vaddr + 1) & 0x3FFF; return; }
    if (first) addr_lo = v; else { vaddr = (v & 63) << 8 | addr_lo; code = v >> 6; if (!code) { ahead = vram[vaddr]; vaddr = (vaddr + 1) & 0x3FFF; } }
    first = !first;
}
static z80 z;
static unsigned long ninst;
static unsigned crc(const uint8_t *p, int n, unsigned c) {
    c = ~c;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
    return ~c;
}
static void boot(int bank) {
    memset(&z, 0, sizeof z); z80_init(&z); memset(ram, 0, sizeof ram); memset(vram, 0, sizeof vram); memset(sram, 0, sizeof sram);
    z.read_byte = rd; z.write_byte = wr; z.port_in = in; z.port_out = out; z.r = 0; z.sp = 0xCAF0;
    z.sf = z.zf = z.yf = z.hf = z.xf = z.pf = z.nf = z.cf = 0;
    page[0] = 0; page[1] = 1; page[2] = bank; ram[0x1FFD] = 0; ram[0x1FFE] = 1; ram[0x1FFF] = bank;
    first = 1; vaddr = 0; code = 0; addr_lo = 0; status = 0; npsg = 0; ctl = 0; ahead = 0;
}
static int call(uint16_t pc, unsigned long limit) {
    z.sp = 0xCAF0; ram[0xAF0] = 0xF0; ram[0xAF1] = 0xDF; z.pc = pc;
    while (z.pc != 0xDFF0 && limit--) { z80_step(&z); ninst++; }
    return z.pc == 0xDFF0;
}
static uint32_t seed = 1;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void sethl(unsigned v) { z.h = v >> 8; z.l = v; }
static void setde(unsigned v) { z.d = v >> 8; z.e = v; }
static void setbc(unsigned v) { z.b = v >> 8; z.c = v; }

int main(int c, char **v) {
    FILE *f = c > 1 ? fopen(v[1], "rb") : 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom || crc(rom, sizeof rom, 0) != 0x00BEF1D7) {
        fprintf(stderr, "The USA/Europe Rev 3 ROM is needed.\n"); return 1;
    }
    for (int id = 0x81; id < 0xD5; id++) {
        if (id == 0x95) id = 0xA0;
        boot(12); call(0x8000, 1000000); npsg = 0; ram[4] = id;
        unsigned long t = z.cyc; unsigned k = 0; int n = 0, frames = id < 0xA0 ? 4000 : 300;
        for (int i = 0; i < frames; i++) {
            npsg = 0; call(0x8043, 1000000);
            uint8_t mark = npsg; k = crc(psg, npsg, k); k = crc(&mark, 1, k); n += npsg;
        }
        printf("P %d %d %d %u %lu\n", id, frames, n, k, z.cyc - t);
    }
    /* Routines without waits, random registers. Random work RAM, except the stack and the banks. */
    static const uint16_t list[] = {0x0429, 0x044C, 0x04FE, 0x05B1, 0x0998, 0x0A31, 0x1279, 0x12D4, 0x15C2, 0x17BA, 0x187D,
        0x18F2, 0x1BCE, 0x1BB9, 0x2A6D, 0x297A, 0x277F, 0x282E, 0x0346, 0x0363, 0x0390, 0x03A4, 0x40C5, 0x4117, 0x413A,
        0x5818, 0x5853, 0x588B, 0x589E, 0x5FD8, 0x615A, 0x687A, 0x6B62, 0x6B8E, 0x6BCA, 0x6BE9, 0x6C46, 0x6D56, 0x6D7F, 0x6E64,
        0x723D, 0x733A, 0x73D0, 0x744B, 0x7764, 0x7B5F, 0x7B92, 0x7BEE, 0x7C18, 0x8043, 0x8234, 0x8812};
    for (unsigned i = 0; i < sizeof list / sizeof *list; i++) for (int t = 0; t < 40; t++) {
        unsigned s = 1 + 1000 * i + t; seed = s * 2654435761u | 1; boot(list[i] >= 0x8000 ? 12 : 3);
        for (int a = 0; a < 0x1F00; a++) if (a < 0xA00 || a >= 0xB00) ram[a] = rnd() >> 24;
        unsigned A = rnd() >> 24, BC = rnd() >> 16, DE = rnd() >> 16, HL = rnd() >> 16, IX = 0xC400 + (rnd() >> 24), IY = 0xC400 + (rnd() >> 24);
        if (list[i] == 0x0346 || list[i] == 0x0363 || list[i] == 0x0390) { BC &= 0x0FFF; BC |= 0x0101; }
        z.a = A; setbc(BC); setde(DE); sethl(HL); z.ix = IX; z.iy = IY; ninst = 0; unsigned long y = z.cyc;
        int ok = call(list[i], 200000);
        unsigned k = crc(ram, 0xA00, 0); k = crc(ram + 0xB00, 0x1400, k);
        printf("R %d %d %u %u %u %u %u %u | %d %d %d %d %d %d %d %lu %lu %u %u\n", list[i], t, A, BC, DE, HL, IX, IY, ok, z.a, z.b << 8 | z.c,
               z.d << 8 | z.e, z.h << 8 | z.l, z.sp, z.sf << 7 | z.zf << 6 | z.hf << 4 | z.pf << 2 | z.nf << 1 | z.cf, z.cyc - y, ninst, k, crc(vram, 0x4000, 0));
    }
    /* Math against ordinary arithmetic */
    unsigned long bad[4] = {0}, n16 = 0, nd = 0, nr = 0; boot(2);
    for (int h = 0; h < 256; h++) for (int e = 0; e < 256; e++) { z.h = h; z.l = 0; z.d = 7; z.e = e; call(0x0429, 1000); bad[0] += (z.h << 8 | z.l) != h * e; }
    for (; n16 < 200000; n16++) { unsigned a = rnd() >> 16, b = rnd() >> 16; setbc(a); setde(b); call(0x044C, 1000);
        bad[1] += ((uint32_t)(z.d << 8 | z.e) << 16 | z.h << 8 | z.l) != (uint32_t)a * b; }
    for (; nd < 200000; nd++) { unsigned a = rnd() >> 16, b = 1 + rnd() % 255; sethl(a); z.e = b; call(0x04FE, 1000); bad[2] += (unsigned)(z.h << 8 | z.l) != a / b; }
    unsigned s = 0x733C; ram[0x20C] = s & 255; ram[0x20D] = s >> 8;
    unsigned long period = 0;
    do { call(0x05B1, 1000); nr++; unsigned g = ram[0x20C] | ram[0x20D] << 8;
        unsigned h = s >> 8, l = s & 255, x = 0; /* incoming bit */
        #define RR(q) (((q) >> 1 | (q) << 7) & 255)
        x = RR(RR(h)) ^ h; x = RR(x) ^ l; x = RR(RR(RR(RR(x)))) ^ l;
        s = (s * 2 + (x & 1)) & 0xFFFF; if (!s) s = 0x733C;
        bad[3] += s != g; if (s == 0x733C && !period) period = nr;
    } while (nr < 200000);
    fprintf(stderr, "Multiply8 65536 cases, %lu differences\nMultiply16 %lu cases, %lu differences\nDivide %lu cases, %lu differences\nRandom %lu draws, %lu differences, period %lu\n",
            bad[0], n16, bad[1], nd, bad[2], nr, bad[3], period);
    return 0;
}
