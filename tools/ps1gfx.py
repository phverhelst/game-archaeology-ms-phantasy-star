#!/usr/bin/env python3
"""Story pictures of Phantasy Star (Master System).

    python3 tools/ps1gfx.py ROM              measures and checks
    python3 tools/ps1gfx.py ROM -o extracted also writes the PNGs

ROM: a .sms file, or a .zip containing one. Standard library only.
The formats are described in docs/pictures.md.
"""
import argparse
import os
import struct
import zipfile
import zlib

BANK = 0x4000
COLS, ROWS = 20, 12          # size of a picture, in tiles
MAP_SIZE = COLS * ROWS * 2
FIRST_TILE = 256             # loaded at VRAM $2000 = tile 256
COUNT = 9
MAP_BANK = 24                # tilemaps of every picture

# CRC32 -> (name, address of the picture table)
VERSIONS = {
    0x00BEF1D7: ("USA/Europe Rev 3", 0x471E),
    0x6605D36A: ("Japan", None),   # None: table found by signature
}


def load_rom(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            name = next(n for n in z.namelist() if n.lower().endswith(".sms"))
            return z.read(name)
    with open(path, "rb") as f:
        return f.read()


def rom_offset(bank, addr):
    """Address seen by the Z80 in the $8000-$BFFF window -> position in ROM."""
    return bank * BANK + addr - 0x8000


def find_table(rom, known):
    if known is not None:
        return known
    # bank 31, data $8000, tilemap $A890; then bank 30, $8000, $AA70
    sig = bytes.fromhex("1f008090a8" "1e008070aa")
    pos = rom.find(sig)
    if pos < 0 or rom.find(sig, pos + 1) >= 0:
        raise ValueError("picture table missing or ambiguous")
    return pos


def decode_tiles(rom, pos):
    """Four bitplanes, each in RLE. Returns (VRAM bytes, end position)."""
    planes = []
    for _ in range(4):
        out = bytearray()
        while True:
            control = rom[pos]
            pos += 1
            if control == 0:
                break
            n = control & 0x7F
            if control & 0x80:           # n literal bytes
                out += rom[pos:pos + n]
                pos += n
            else:                        # one byte repeated n times
                out += rom[pos:pos + 1] * n
                pos += 1
        planes.append(out)
    if len({len(p) for p in planes}) != 1 or len(planes[0]) % 8:
        raise ValueError("inconsistent bitplanes")
    vram = bytearray(4 * len(planes[0]))
    for i, plane in enumerate(planes):
        vram[i::4] = plane
    return bytes(vram), pos


def illustrations(rom, table):
    for i in range(COUNT):
        bank, data, tilemap = struct.unpack_from("<BHH", rom, table + 5 * i)
        start = rom_offset(bank, data)
        vram, end = decode_tiles(rom, start + 16)
        m = rom_offset(MAP_BANK, tilemap)
        yield {
            "index": i, "bank": bank, "addr": data, "offset": start,
            "palette": rom[start:start + 16], "vram": vram,
            "packed": end - start - 16, "map_offset": m,
            "map": struct.unpack_from("<%dH" % (COLS * ROWS), rom, m),
        }


def render(pic):
    """Image as colour indexes, 160 x 96."""
    w = COLS * 8
    px = bytearray(w * ROWS * 8)
    for cell, entry in enumerate(pic["map"]):
        tile = (entry & 0x1FF) - FIRST_TILE
        cx, cy = cell % COLS * 8, cell // COLS * 8
        for y in range(8):
            sy = 7 - y if entry & 0x400 else y
            row = pic["vram"][tile * 32 + sy * 4:][:4]
            for x in range(8):
                bit = x if entry & 0x200 else 7 - x
                px[(cy + y) * w + cx + x] = sum(
                    (row[p] >> bit & 1) << p for p in range(4))
    return px


def rgb(c):
    """Master System colour %00BBGGRR."""
    return bytes((c >> s & 3) * 85 for s in (0, 2, 4))


def write_png(path, px, palette, scale=4):
    w, h = COLS * 8, ROWS * 8
    raw = bytearray()
    for y in range(h):
        line = b"".join(px[y * w + x:y * w + x + 1] * scale for x in range(w))
        raw += (b"\0" + line) * scale

    def chunk(tag, body):
        return (struct.pack(">I", len(body)) + tag + body
                + struct.pack(">I", zlib.crc32(tag + body)))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n"
                + chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 3, 0, 0, 0))
                + chunk(b"PLTE", b"".join(map(rgb, palette)))
                + chunk(b"IDAT", zlib.compress(bytes(raw)))
                + chunk(b"IEND", b""))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("rom")
    ap.add_argument("-o", "--out", help="folder for the PNGs")
    args = ap.parse_args()
    rom = load_rom(args.rom)
    crc = zlib.crc32(rom)
    if crc not in VERSIONS:
        ap.error("unknown version, CRC32 %08X" % crc)
    name, known = VERSIONS[crc]
    table = find_table(rom, known)
    print("%s, CRC32 %08X, table at $%04X" % (name, crc, table))
    if args.out:
        os.makedirs(args.out, exist_ok=True)
    print(" n bank address   ROM      tiles  raw    packed  saved")
    packed = raw = 0
    for p in illustrations(rom, table):
        n = len(p["vram"]) // 32
        used = {e & 0x1FF for e in p["map"]}
        assert max(used) == FIRST_TILE + n - 1, "tilemap and tiles disagree"
        packed += p["packed"]
        raw += len(p["vram"])
        print("%2d   %2d    $%04X  $%05X    %3d   %5d   %5d   %4.1f%%" % (
            p["index"], p["bank"], p["addr"], p["offset"], n, len(p["vram"]),
            p["packed"], 100 - 100 * p["packed"] / len(p["vram"])))
        if args.out:
            write_png(os.path.join(args.out, "picture-%d.png" % p["index"]),
                      render(p), p["palette"])
    extra = COUNT * (MAP_SIZE + 16)
    total = packed + extra
    print("tiles    : %d bytes, %d once packed (%.1f%% saved)" % (
        raw, packed, 100 - 100 * packed / raw))
    print("tilemaps and palettes: %d bytes" % extra)
    print("total    : %d bytes, %.2f%% of the cartridge" % (total, 100 * total / len(rom)))


if __name__ == "__main__":
    main()
