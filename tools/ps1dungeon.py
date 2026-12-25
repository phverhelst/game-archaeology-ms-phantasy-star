#!/usr/bin/env python3
"""First-person dungeons of Phantasy Star (Master System).

    python3 tools/ps1dungeon.py ROM                      measures
    python3 tools/ps1dungeon.py ROM -o extracted         writes the 38 images and the maps
    python3 tools/ps1dungeon.py ROM --check reference    compares with the original code

The reference file comes from tests/dungeon_reference.c.
The formats are described in docs/dungeons.md.
"""
import argparse
import os
import struct
import zlib

from ps1gfx import load_rom, rgb, rom_offset

DUNGEONS, IMAGES = 61, 38
WIDTH, HEIGHT = 32, 24                       # screen, in tiles
# Code addresses: (USA/Europe Rev 3, Japan). The data in banks 3 and 15
# sits at the same places in both versions.
CODE = {0x00BEF1D7: dict(images=0x705F, patches=0x6E8B, doors=0x6E75, cells=0x6C06),
        0x6605D36A: dict(images=0x7302, patches=0x712E, doors=0x7118, cells=0x6EA9)}
LAYOUTS, PALETTES, PROPS, OBJECTS = 0x3DF6E, 0xF5B9, 0xF619, 0xEF5C
PATCH_BANK = 6
CELLS = " #<>+KM?*"                          # map symbols


def unpack_tiles(rom, pos):
    """RLE by rows of 3 bytes; the 4th plane is the OR of the other three."""
    out = bytearray()
    while rom[pos]:
        control = rom[pos]
        n = control & 0x7F
        pos += 1
        for i in range(n):
            a, b, c = rom[pos:pos + 3]
            out += bytes((a, b, c, a | b | c))
            if control & 0x80:
                pos += 3
        if not control & 0x80:
            pos += 3
    return bytes(out), pos + 1


def unpack_map(rom, pos):
    """Low bytes of the tilemap, then high bytes, each in RLE."""
    halves = []
    for _ in range(2):
        out = bytearray()
        while rom[pos]:
            n = rom[pos] & 0x7F
            if rom[pos] & 0x80:
                out += rom[pos + 1:pos + 1 + n]
                pos += 1 + n
            else:
                out += rom[pos + 1:pos + 2] * n
                pos += 2
        pos += 1
        halves.append(out)
    return bytearray(b for pair in zip(*halves) for b in pair), pos


class Dungeons:
    def __init__(self, rom):
        self.rom, self.code = rom, CODE[zlib.crc32(rom)]

    def layout(self, n):
        """The 256 cells of a floor, half a byte per cell."""
        data = self.rom[LAYOUTS + n * 128:][:128]
        return [v for b in data for v in (b >> 4, b & 15)]

    def palette(self, n, lit=True):
        """Backdrop colours 0 to 15. Without light: palette 0."""
        k = self.rom[PROPS + 4 * n + 2] + 1 if lit else 0
        p = self.rom[PALETTES + 8 * k:][:8]
        return bytes((p[0], 0, 0, 0, 0, 0, 0, 0, p[1])) + p[1:8]

    def image_pointers(self, i):
        tb, ta, mb, ma = struct.unpack_from("<BHBH", self.rom, self.code["images"] + 6 * i)
        return rom_offset(tb, ta), rom_offset(mb, ma)

    def ahead(self, cells, pos, direction, k):
        """Relative cell k: 1 ahead, 2-3 its sides, 4 two steps away, etc."""
        step = self.rom[self.code["cells"] + 16 * direction + k]
        return cells[(pos + step) & 255] & 7

    def view(self, cells, pos, direction, image):
        """(tiles, tilemap, image number actually chosen, pieces added)"""
        rom = self.rom
        if image == 0 and self.ahead(cells, pos, direction, 1):
            image = 6
        t, m = self.image_pointers(image)
        tiles, _ = unpack_tiles(rom, t)
        tilemap, _ = unpack_map(rom, m)
        added = []

        def paste(dest, rows, width, src):
            s = rom_offset(PATCH_BANK, src)
            for y in range(rows):
                o = dest - 0xD000 + 64 * y
                tilemap[o:o + width] = rom[s + y * width:][:width]
            added.append(src)

        if image == 6:
            what = self.ahead(cells, pos, direction, 1)
            if 2 <= what < 7:                # stairs or door, straight ahead
                src, = struct.unpack_from("<H", rom, self.code["doors"] + 2 * (what - 2))
                paste(0xD114, 18, 24, src)
        elif image < 6:
            p = self.code["patches"] + 78 * image
            for depth in range(3):           # from nearest to farthest
                front = self.ahead(cells, pos, direction, 4 + 3 * depth)
                sides = [self.ahead(cells, pos, direction, 2 + 3 * depth + s) for s in (0, 1)]
                if front:
                    for wanted in (True, 2 <= front < 7):
                        dest, rows, width, src = struct.unpack_from("<HBBH", rom, p)
                        if wanted:
                            paste(dest, rows, width, src)
                        p += 6
                else:
                    p += 12
                rows, width = rom[p:p + 2]
                p += 2
                for side in sides:           # side opening
                    dest, open_front, closed_front = struct.unpack_from("<HHH", rom, p)
                    if not side:
                        paste(dest, rows, width, closed_front if front else open_front)
                    p += 6
                if front:
                    break                    # a wall hides the rest
        return tiles, tilemap, image, added

    def render(self, tiles, tilemap):
        w = WIDTH * 8
        px = bytearray(w * HEIGHT * 8)
        for cell in range(WIDTH * HEIGHT):
            e = tilemap[2 * cell] | tilemap[2 * cell + 1] << 8
            t = (e & 0xFF) * 32              # two buffers: only the low byte matters here
            for y in range(8):
                row = tiles[t + (7 - y if e & 0x400 else y) * 4:][:4]
                if len(row) < 4:
                    continue
                for x in range(8):
                    bit = x if e & 0x200 else 7 - x
                    px[(cell // WIDTH * 8 + y) * w + cell % WIDTH * 8 + x] = sum(
                        (row[k] >> bit & 1) << k for k in range(4))
        return px

    def objects(self):
        pos = OBJECTS
        while self.rom[pos] != 0xFF:
            yield struct.unpack_from("<BBHBBB", self.rom, pos)
            pos += 7


def png(path, px, w, palette, scale=1):
    h = len(px) // w
    raw = b"".join((b"\0" + b"".join(px[i:i + 1] * scale for i in range(y * w, y * w + w))) * scale
                   for y in range(h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n"
                + chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 3, 0, 0, 0))
                + chunk(b"PLTE", b"".join(map(rgb, palette)))
                + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def check(d, path):
    """Video memory and tilemap must be identical to the game's."""
    good = bad = palettes = 0
    cycles = []
    cache = {}
    for line in open(path):
        if line[0] == "P":
            _, n, colors = line.split()
            assert d.palette(int(n)) == bytes.fromhex(colors), "palette " + n
            palettes += 1
            continue
        n, pos, direction, image, vram, tmap, t = line.split()
        n, pos, direction, image = int(n), int(pos), int(direction), int(image)
        if n not in cache:
            cache[n] = d.layout(n) if n >= 0 else [1] * 256
        tiles, tilemap, _, _ = d.view(cache[n], pos, direction, image)
        full = bytearray(0x4000)
        base = 0x2000 if image & 1 else 0
        full[base:base + len(tiles)] = tiles
        ok = zlib.crc32(full) == int(vram, 16) and zlib.crc32(tilemap) == int(tmap, 16)
        good, bad = good + ok, bad + (not ok)
        if not ok and bad < 6:
            print("difference:", line.strip())
        cycles.append(int(t))
    print("%d views identical to the original code, %d differences; %d identical palettes"
          % (good, bad, palettes))
    print("decoding one image: %d to %d Z80 cycles" % (min(cycles), max(cycles)))
    return bad == 0


def measure(d):
    rom, code = d.rom, d.code
    tiles, maps = {}, {}
    for i in range(IMAGES):
        t, m = d.image_pointers(i)
        raw, end = unpack_tiles(rom, t)
        tiles[t] = (len(raw), end - t)
        m_raw, end = unpack_map(rom, m)
        assert len(m_raw) == 0x600
        maps[m] = end - m
    pieces = set()
    for i in range(6):
        for depth in range(3):
            p = code["patches"] + 78 * i + 26 * depth
            for k in (0, 6):
                _, r, w, s = struct.unpack_from("<HBBH", rom, p + k)
                pieces |= set(range(s, s + r * w))
            r, w = rom[p + 12:p + 14]
            for k in (14, 20):
                _, a, b = struct.unpack_from("<HHH", rom, p + k)
                for s in (a, b):
                    pieces |= set(range(s, s + r * w))
    for i in range(11):
        s, = struct.unpack_from("<H", rom, code["doors"] + 2 * i)
        pieces |= set(range(s, s + 18 * 24))
    raw = sum(a for a, _ in tiles.values())
    packed = sum(b for _, b in tiles.values())
    layouts = DUNGEONS * 128
    total = packed + sum(maps.values()) + len(pieces) + layouts
    print("%d image numbers, %d distinct tilemaps and %d distinct tile sets" % (IMAGES, len(maps), len(tiles)))
    print("decoded tiles          : %6d bytes" % raw)
    print("tiles in ROM           : %6d bytes" % packed)
    print("tilemaps in ROM        : %6d bytes" % sum(maps.values()))
    print("wall pieces, doors     : %6d bytes" % len(pieces))
    print("maps of the %d floors  : %6d bytes" % (DUNGEONS, layouts))
    print("total                  : %6d bytes, %.1f%% of the cartridge" % (total, 100 * total / len(rom)))
    kinds = [0] * 4
    for o in d.objects():
        kinds[o[3]] += 1
    print("objects: %d item chests, %d money chests, %d battles, %d scenes" % tuple(kinds))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("rom")
    ap.add_argument("-o", "--out")
    ap.add_argument("--check", metavar="REFERENCE")
    args = ap.parse_args()
    rom = load_rom(args.rom)
    if zlib.crc32(rom) not in CODE:
        ap.error("unknown version, CRC32 %08X" % zlib.crc32(rom))
    d = Dungeons(rom)
    if args.check:
        raise SystemExit(not check(d, args.check))
    measure(d)
    if args.out:
        os.makedirs(args.out, exist_ok=True)
        for i in range(IMAGES):
            t, m = d.image_pointers(i)
            px = d.render(unpack_tiles(rom, t)[0], unpack_map(rom, m)[0])
            png(os.path.join(args.out, "dungeon-image-%02d.png" % i), px, WIDTH * 8, d.palette(0), 2)
        with open(os.path.join(args.out, "dungeons.txt"), "w") as f:
            f.write("# wall  < up  > down  + door  K locked  M magic  ? false wall  * object  X exit\n")
            for n in range(DUNGEONS):
                cells = d.layout(n)
                f.write("\n%02X\n" % n)
                for y in range(16):
                    f.write("".join("*" if v == 8 else CELLS[v & 7] if v < 8 else "X"
                                    for v in cells[y * 16:y * 16 + 16]) + "\n")


if __name__ == "__main__":
    main()
