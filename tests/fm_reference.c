/* Reference for the FM chip: sound driver of the Japanese version in superzazu's Z80
   core, sound computed by a normal build of emu2413.
   gcc -O2 -I path/to/z80 -I path/to/emu2413 tests/fm_reference.c path/to/z80/z80.c path/to/emu2413/emu2413.c -lm -o fm_reference
   Usage: fm_reference JAPANESE_ROM [frames]
   Each line: sound, FM, PSG bytes, FM writes, PSG CRC, FM CRC, CRC of the FM sound */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "emu2413.h"
static uint8_t rom[0x80000], ram[0x2000], pg[3], reg;
static unsigned npsg, nfm, kpsg, kfm, kpcm;
static OPLL *chip;
static z80 z;
static unsigned crc(unsigned c, uint8_t v) { c = ~c ^ v; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); return ~c; }
static uint8_t rd(void *u, uint16_t a) { (void)u; return a < 0x400 ? rom[a] : a < 0xC000 ? rom[(pg[a >> 14] & 31) * 0x4000 + (a & 0x3FFF)] : ram[a & 0x1FFF]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (a >= 0xC000) ram[a & 0x1FFF] = v; if (a >= 0xFFFD) pg[a - 0xFFFD] = v; }
static uint8_t in(z80 *q, uint8_t p) { (void)q; (void)p; return 255; }
static void out(z80 *q, uint8_t p, uint8_t v) {
    (void)q;
    if (p >= 0x40 && p < 0x80) { npsg++; kpsg = crc(kpsg, v); }
    if (p == 0xF0) reg = v & 63;
    if (p == 0xF1) { nfm++; kfm = crc(crc(kfm, reg), v); OPLL_writeReg(chip, reg, v); }
}
static void call(uint16_t pc) {
    long n = 1000000; z.sp = 0xCAF0; ram[0xAF0] = 0xF0; ram[0xAF1] = 0xDF; z.pc = pc;
    while (z.pc != 0xDFF0 && n--) z80_step(&z);
}
int main(int c, char **v) {
    FILE *f = c > 1 ? fopen(v[1], "rb") : 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 1;
    int frames = c > 2 ? atoi(v[2]) : 1500;
    for (int fm = 0; fm < 2; fm++) for (int id = 0x81; id < 0xD5; id++) {
        if (id == 0x95) id = 0xA0;
        memset(ram, 0, sizeof ram); pg[0] = 0; pg[1] = 1; pg[2] = 12; ram[0x1FFE] = 1; ram[0x1FFF] = 12;
        z80_init(&z); z.read_byte = rd; z.write_byte = wr; z.port_in = in; z.port_out = out;
        chip = OPLL_new(3579545, 3579545 / 72); npsg = nfm = kpsg = kfm = kpcm = 0;
        ram[0] = fm; call(0x8000); npsg = kpsg = 0; ram[4] = id;
        double fps = 3579545.0 / (228 * 262); long pos = 0, n = id < 0xA0 ? frames : 200;
        for (long i = 0; i < n; i++) {
            call(0x8052);
            for (long end = (long)((i + 1) * 49716 / fps + .5); pos < end; pos++) { int16_t s = OPLL_calc(chip); kpcm = crc(crc(kpcm, s), s >> 8); }
        }
        printf("%d %d %u %u %u %u %u\n", id, fm, npsg, nfm, kpsg, kfm, kpcm);
        OPLL_delete(chip);
    }
    return 0;
}
