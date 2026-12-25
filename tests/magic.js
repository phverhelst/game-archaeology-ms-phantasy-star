// Casts the spells with the original code and compares them with the rules shown by the explorer.
// Usage: node tests/magic.js ROM [path to Chrome]
const { chromium } = require("playwright");
const path = require("path");
(async () => {
  const [file, chrome] = process.argv.slice(2);
  const browser = await chromium.launch(chrome ? { executablePath: chrome } : {});
  const page = await browser.newPage(), errors = [];
  page.on("pageerror", e => errors.push(e.message));
  await page.goto("file://" + path.resolve(__dirname, "../explorer/index.html"));
  await page.setInputFiles("#file", file);
  await page.click("#shelf .go");
  const r = await page.evaluate(() => {
    // Display, sounds and waits skipped; the game's randomness is replaced by a uniform draw.
    const skip = new Set([0x31CF, 0x3464, 0x3105, 0x18A9, 0x7BAC, 0x2F93, 0x18CE, 0x30B7].map(X)), rnd = X(0x05B1);
    const cast = (spell, foes, change = () => {}) => {
      const m = new Machine(3), z = m.z, w = (a, v) => { m.ram[a & 0x1FFF] = v };
      for (let i = 0; i < 4; i++) { const o = 0x400 + 16 * i; m.ram.set([1, 100, 100, 0, 0, 10, 200, 100, 60, 60], o); }
      for (let i = 0; i < foes; i++) m.ram.set([1, 200, 0, 0, 0, 0, 200, 0, 50, 20], 0x440 + 16 * i);
      w(0xC2E8, 0x30); w(0xC2E7, 255); w(0xC2E6, 1); w(0xC267, 0); w(0xC2C2, 0); w(0xC29E, 1); change(m, w);
      z.sp = 0xCAF0; w(0xCAF0, 0xF0); w(0xCAF1, 0xDF); z.r[0] = spell; z.pc = X(COMBAT[spell]);
      for (let n = 0; z.pc !== HOME && n < 1e6; n++) {
        if (skip.has(z.pc)) { z.pc = z.pop(); continue; }
        if (z.pc === rnd) { z.r[7] = Math.random() * 256; z.pc = z.pop(); continue; }
        z.step();
      }
      return m;
    };
    const lost = (m, n) => { let s = 0; for (let i = 0; i < n; i++) s += 200 - m.ram[0x441 + 16 * i]; return s; };
    const N = 3000, out = [];
    const spread = (name, k, foes, lo, hi, mean) => { let a = 1e9, b = 0, s = 0, mp = 0; for (let i = 0; i < N; i++) { const m = cast(k, foes), d = lost(m, foes); a = Math.min(a, d); b = Math.max(b, d); s += d; mp = 100 - m.ram[0x402]; }
      out.push([name, `${a} to ${b}, average ${(s / N).toFixed(1)}, cost ${mp}`, a >= lo && b <= hi && Math.abs(s / N - mean) < mean * .03 && mp === W_.cost(k)]); };
    spread("FIRE", 5, 4, 14, 20, 17); spread("WIND", 7, 4, 27, 36, 31.5); spread("THUN, 1", 6, 1, 25, 40, 32.5); spread("THUN, 4", 6, 4, 100, 160, 130);
    const share = (name, k, change, test, want) => { let c = 0; for (let i = 0; i < N; i++) c += test(cast(k, 1, change)) ? 1 : 0; out.push([name, `${(100 * c / N).toFixed(1)}%`, Math.abs(c / N - want) < .03]); };
    share("ROPE, Alis stronger", 8, () => {}, m => m.ram[0x44D] === 3, 1);
    share("ROPE, Alis weaker", 8, (m, w) => w(0xC448, 200), m => m.ram[0x44D] > 0, .75);
    share("ROPE, resistant monster", 8, (m, w) => w(0xC2E8, 0), m => m.ram[0x44D] > 0, 0);
    share("TERR, Alis stronger", 11, () => {}, m => m.ram[0x440] & 64, 0xB2 / 256);
    share("TERR, Alis weaker", 11, (m, w) => w(0xC448, 200), m => m.ram[0x440] & 64, 0);
    share("BYE", 9, () => {}, m => m.ram[0x267] === 5, 1); share("BYE, escape forbidden", 9, (m, w) => w(0xC2E7, 0), m => m.ram[0x267] === 5, 0);
    share("HELP", 10, () => {}, m => m.ram[0x400] & 128, 1); share("HEAL +20", 1, () => {}, m => m.ram[0x401] === 120, 1); share("CURE +80", 2, () => {}, m => m.ram[0x401] === 180, 1);
    share("WALL", 3, () => {}, m => m.ram[0x2EF] === 6, 1); share("PROT", 4, () => {}, m => m.ram[0x2EF] === 0x86, 1);
    return out;
  });
  for (const [n, v, ok] of r) console.log(ok ? "ok   " : "DIFFERENT", n, v);
  console.log(errors);
  await browser.close();
  process.exit(r.every(x => x[2]) && !errors.length ? 0 : 1);
})();
