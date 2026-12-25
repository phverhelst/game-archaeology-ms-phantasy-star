"""Z80 disassembler, decoding the x/y/z fields of the opcode byte."""
R = "b c d e h l (hl) a".split()
RP, RP2 = "bc de hl sp".split(), "bc de hl af".split()
CC = "nz z nc c po pe p m".split()
ALU = "add a,|adc a,|sub |sbc a,|and |xor |or |cp ".split("|")
ROT = "rlc rrc rl rr sla sra sll srl".split()
X0Z7 = "rlca rrca rla rra daa cpl scf ccf".split()
BLOCK = {(4, 0): "ldi", (5, 0): "ldd", (6, 0): "ldir", (7, 0): "lddr",
         (4, 1): "cpi", (5, 1): "cpd", (6, 1): "cpir", (7, 1): "cpdr",
         (4, 2): "ini", (5, 2): "ind", (6, 2): "inir", (7, 2): "indr",
         (4, 3): "outi", (5, 3): "outd", (6, 3): "otir", (7, 3): "otdr"}


def decode(read, pc):
    """(size, text, kind, target); kind: '' next, 'jp', 'jc' (conditional), 'call', 'cc', 'ret', 'rc', 'jr'…"""
    start, idx = pc, None
    op = read(pc)
    pc += 1
    if op in (0xDD, 0xFD):
        idx, op = "ix" if op == 0xDD else "iy", read(pc)
        pc += 1
    hx = lambda n, w: "$%0*X" % (w, n)

    def word():
        nonlocal pc
        v = read(pc) | read(pc + 1) << 8
        pc += 2
        return v

    def byte():
        nonlocal pc
        pc += 1
        return read(pc - 1)

    def mem():
        d = byte()
        return "(%s%s%d)" % (idx, "-" if d > 127 else "+", 256 - d if d > 127 else d)

    def reg(i, other=False):
        if idx and i == 6:
            return mem()
        if idx and not other and i in (4, 5):
            return idx + "hl"[i - 4]
        return R[i]

    pair = lambda t, i: idx if idx and i == 2 else t[i]
    hl = idx or "hl"
    kind, target = "", None
    x, y, z = op >> 6, op >> 3 & 7, op & 7
    p, q = y >> 1, y & 1
    if op == 0xCB:
        m = mem() if idx else None
        op = byte()
        x, y, z = op >> 6, op >> 3 & 7, op & 7
        r = m or R[z]
        t = "%s %s" % (ROT[y], r) if x == 0 else "%s %d,%s" % (("bit", "res", "set")[x - 1], y, r)
    elif op == 0xED:
        op = byte()
        x, y, z = op >> 6, op >> 3 & 7, op & 7
        p, q = y >> 1, y & 1
        t = "db $ED," + hx(op, 2)
        if x == 2 and (y, z) in BLOCK:
            t = BLOCK[y, z]
        elif x == 1:
            if z == 0:
                t = "in %s,(c)" % R[y]
            elif z == 1:
                t = "out (c),%s" % R[y]
            elif z == 2:
                t = "%s hl,%s" % ("adc" if q else "sbc", RP[p])
            elif z == 3:
                a = hx(word(), 4)
                t = "ld %s,(%s)" % (RP[p], a) if q else "ld (%s),%s" % (a, RP[p])
            elif z == 4:
                t = "neg"
            elif z == 5:
                t, kind = "reti" if y == 1 else "retn", "ret"
            elif z == 6:
                t = "im " + "0012"[y & 3].replace("0", "0")
            else:
                t = ("ld i,a", "ld r,a", "ld a,i", "ld a,r", "rrd", "rld", "nop", "nop")[y]
    elif x == 1:
        t = "halt" if op == 0x76 else "ld %s,%s" % ((lambda a: (a, reg(z, y == 6)))(reg(y, z == 6)))
    elif x == 2:
        t = ALU[y] + reg(z)
    elif x == 0:
        if z == 0:
            if y == 0:
                t = "nop"
            elif y == 1:
                t = "ex af,af'"
            else:
                d = byte()
                target = pc + (d - 256 if d > 127 else d) & 0xFFFF
                t = ("djnz " if y == 2 else "jr " if y == 3 else "jr %s," % CC[y - 4]) + hx(target, 4)
                kind = "jp" if y == 3 else "jc"
        elif z == 1:
            t = "add %s,%s" % (hl, pair(RP, p)) if q else "ld %s,%s" % (pair(RP, p), hx(word(), 4))
        elif z == 2:
            if p < 2:
                m = "(%s)" % RP[p]
                t = "ld a," + m if q else "ld %s,a" % m
            else:
                m, r = "(%s)" % hx(word(), 4), hl if p == 2 else "a"
                t = "ld %s,%s" % ((r, m) if q else (m, r))
        elif z == 3:
            t = ("dec " if q else "inc ") + pair(RP, p)
        elif z in (4, 5):
            t = ("inc " if z == 4 else "dec ") + reg(y)
        elif z == 6:
            r = reg(y)
            t = "ld %s,%s" % (r, hx(byte(), 2))
        else:
            t = X0Z7[y]
    else:
        if z == 0:
            t, kind = "ret " + CC[y], "rc"
        elif z == 1:
            if not q:
                t = "pop " + pair(RP2, p)
            else:
                t = ("ret", "exx", "jp (%s)" % hl, "ld sp," + hl)[p]
                kind = ("ret", "", "ret", "")[p]
        elif z == 2:
            target, kind = word(), "jc"
            t = "jp %s,%s" % (CC[y], hx(target, 4))
        elif z == 3:
            if y == 0:
                target, kind = word(), "jp"
                t = "jp " + hx(target, 4)
            elif y in (2, 3):
                t = ("out (%s),a" if y == 2 else "in a,(%s)") % hx(byte(), 2)
            else:
                t = {4: "ex (sp)," + hl, 5: "ex de,hl", 6: "di", 7: "ei"}[y]
        elif z == 4:
            target, kind = word(), "cc"
            t = "call %s,%s" % (CC[y], hx(target, 4))
        elif z == 5:
            if not q:
                t = "push " + pair(RP2, p)
            else:
                target, kind = word(), "call"
                t = "call " + hx(target, 4)
        elif z == 6:
            t = ALU[y] + hx(byte(), 2)
        else:
            target, kind = y * 8, "call"
            t = "rst $%02X" % target
    return pc - start, t, kind, target
