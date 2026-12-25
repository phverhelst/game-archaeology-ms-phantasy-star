// Compares every text decoded by the explorer with what the original code shows,
// letter by letter, then plays every scene. Usage: node tests/dialogue.js ROM [path to Chrome]
const { chromium } = require("playwright");
const path = require("path");
(async () => {
  const [rom, chrome] = process.argv.slice(2);
  const browser = await chromium.launch(chrome ? { executablePath: chrome } : {});
  const page = await browser.newPage(), errors = [];
  page.on("pageerror", e => errors.push(e.message));
  await page.goto("file://" + path.resolve(__dirname, "../explorer/index.html"));
  await page.setInputFiles("#file", rom);
  await page.click("#shelf .go");
  const [same, different, first] = await page.evaluate(() => {
    // Waypoints in the original code: letter, inserted name, number, line breaks, pages.
    const A = JP ? { l: 0x34F2, n: 0x3494, num: 0x33F8, nl: 0x3397, nl2: 0x353A, cl: 0x3381, snl: 0x34C5, spg: 0x34D0, story: 0x34A5, go: 0x333F, lo: 0x3365, end: 0x58 }
      : { l: 0x33D6, n: 0x336C, num: 0x3298, nl: 0x3235, nl2: 0x3420, cl: 0x3223, snl: 0x33A2, spg: 0x33B2, story: 0x337D, go: 0x31D4, lo: 0x31FA, end: 0x65 };
    const names = X(0x7DA3) < 0 ? 0x8000 : 0x7DA3, trim = s => s.replace(/[ 　]+\n/g, "\n").replace(/^[\s　]+|[\s　]+$/g, "");
    let ok = 0; const bad = [];
    for (const l of T.lines.values()) {
      const story = l.key.startsWith("1:"), m = new Machine(l.bank), z = m.z;
      m.irq = 1; m.ctl = 0x80; m.ram[0x1FFC] = 0x80; m.call(X(0x3A4)); z.iff = 1;
      m.ram[0x2C2] = 0; m.ram[0x2C4] = 0x24; m.ram.set([JP ? 1 : 65, JP ? 1 : 65, A.end], 0x2C8); m.ram[0x2C5] = 7;
      let t = "", end = z.cyc + FRAME, inside = false, f = 0;
      z.sp = 0xCAF0; m.ram[0xAF0] = 0xF0; m.ram[0xAF1] = 0xDF; z.setPair(2, l.a); z.pc = story ? A.story : A.go; m.write(0xFFFF, l.bank);
      for (let n = 0; z.pc !== HOME && n < 3e7; n++) {
        const hl = z.pair(2);
        if (z.pc === A.l && !inside) { const c = m.read(hl); t += JP ? KANA[c] : letter(c); }
        if (z.pc === A.n) { if (!inside) t += hl === 0xC2C8 ? "[monster]" : hl >= names && hl < 0xC000 ? "[item]" : "[character]"; inside = true; }
        if (inside && z.pc === A.lo) inside = false;
        if (z.pc === A.num) t += "[number]";
        if ((z.pc === A.nl || z.pc === A.nl2) && !inside) t += "\n";
        if (z.pc === A.cl || story && z.pc === A.spg) t += "\n— next page —\n";
        if (story && z.pc === A.snl) t += "\n";
        z.step();
        if (z.cyc >= end) { end += FRAME; f++; m.pad = f & 2 ? 32 : 0; m.status |= 128; if (z.iff) { z.iff = 0; z.push(z.pc); z.pc = 0x38; z.cyc += 13; } }
      }
      trim(t) === trim(l.text) ? ok++ : bad.push([l.label, t, l.text]);
    }
    return [ok, bad.length, bad.slice(0, 5)];
  });
  console.log(`${same} identical texts, ${different} different`, first);
  const stuck = await page.evaluate(() => {
    const out = [];
    for (const e of T.all) {
      if (e.service) continue; // shops and churches wait for a refusal
      T.life = { ...structuredClone(NEWGAME), party: 1, gold: 5000 };
      const R = prepare(e);
      let over = false;
      for (let f = 0; f < 18000 && !over; f++) { R.m.pad = f > 120 && f % 24 < 3 ? (f < 2500 ? 32 : f < 5000 ? 16 : f % 48 < 24 ? 2 : 32) : 0; over = frameOf(R.m, R.done); }
      if (!over) out.push(hex(e.id, 2));
    }
    return out;
  });
  console.log(`182 scenes played, ${stuck.length} without an end`, stuck, errors);
  await browser.close();
  process.exit(different || errors.length ? 1 : 0);
})();
