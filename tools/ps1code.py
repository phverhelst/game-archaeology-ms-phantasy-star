"""Inventory of the code of Phantasy Star (Master System, USA/Europe Rev 3).

Follows the code from its entry points and 17 jump tables, then compares it with
the catalogue code/routines.tsv. Same trace as the explorer's Code tab.

Usage: python3 tools/ps1code.py ROM            summary by area
       python3 tools/ps1code.py ROM 05B1       code of one routine
       python3 tools/ps1code.py ROM --all      all the code, on standard output
The code shown comes from your ROM: do not commit it to the repository."""
import collections
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from z80dis import decode  # noqa: E402

ENTRIES = [0, 0x38, 0x66, 8, 0x8000, 0x801F, 0x8043]
SCRIPTS = (0x4773, 182)
TABLES = [(0xBE, 20), (0x18F, 12), (0x1912, 5), (0x1A8A, 18), (0x12C4, 8), (0x1A66, 18),
          (0x1C97, 5), (0x1DFE, 19), (0x21FB, 3), (0x220A, 64), (0x3C2A, 20), (0x5827, 22),
          (0x621F, 5), (0x63B8, 11), SCRIPTS, (0x82E5, 5), (0x8530, 18)]
CATALOGUE = pathlib.Path(__file__).resolve().parent.parent / "code" / "routines.tsv"


def reader(rom):
    """Banks 0 and 1 are fixed; the only other code is the sound driver, in bank 12."""
    return lambda a: rom[a] if a < 0x8000 else rom[12 * 0x4000 + a - 0x8000]


def trace(read):
    code, called, targets = {}, set(), collections.defaultdict(set)
    todo = list(ENTRIES)
    for table, n in TABLES:
        for i in range(n):
            t = read(table + 2 * i) | read(table + 2 * i + 1) << 8
            todo.append(t)
            targets[t].add(table)
    while todo:
        a = todo.pop()
        while a not in code:
            code[a] = size, _, kind, to = decode(read, a)
            if to is not None:
                todo.append(to)
                if kind in ("call", "cc"):
                    called.add(to)
            if kind in ("jp", "ret"):
                break
            a += size
    return code, called, targets


def body(code, entry, others):
    seen, todo = set(), [entry]
    while todo:
        a = todo.pop()
        while a in code and a not in seen and (a == entry or a not in others):
            seen.add(a)
            size, _, kind, to = code[a]
            if kind in ("jp", "jc") and to is not None:
                todo.append(to)
            if kind in ("jp", "ret"):
                break
            a += size
    return sorted(seen)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    read = reader(pathlib.Path(sys.argv[1]).read_bytes())
    code, called, targets = trace(read)
    rows = [l.split("\t") for l in CATALOGUE.read_text(encoding="utf-8").splitlines() if l[0] != "#"]
    known = {int(r[0], 16): r for r in rows}
    line = lambda a: "%04X  %-12s %s" % (a, " ".join("%02X" % read(a + i) for i in range(code[a][0])), code[a][1])
    if len(sys.argv) > 2:
        if sys.argv[2] == "--all":
            return print("\n".join(line(a) for a in sorted(code)))
        entry = int(sys.argv[2], 16)
        if entry in known:
            print("%s: %s\n" % (known[entry][1], known[entry][4]))
        return print("\n".join(line(a) for a in body(code, entry, set(known) | set(targets))))
    scripts = {a for a, t in targets.items() if t == {SCRIPTS[0]}} - called
    want = (called | set(targets) | set(ENTRIES[:4])) - scripts
    print("%d instructions, %d bytes of code" % (len(code), sum(c[0] for c in code.values())))
    print("%d routines to catalogue, %d inhabitant scripts" % (len(want), len(scripts)))
    print("Missing from the catalogue: %s" % (" ".join("%04X" % a for a in sorted(want - set(known))) or "none"))
    print("Extra in the catalogue: %s" % (" ".join("%04X" % a for a in sorted(set(known) - want)) or "none"))
    states = collections.Counter(r[3] for r in rows)
    print("State: %d checked, %d read, %d uncertain" % (states["V"], states["R"], states["?"]))
    for name, n in collections.Counter(r[2] for r in rows).most_common():
        print("  %-12s %d" % (name, n))


main()
