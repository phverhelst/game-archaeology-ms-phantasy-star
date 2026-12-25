// Compares the movement rules described in docs/characters.md with the original code.
// node tests/movement.js rom/ps1.sms [chrome]   needs Playwright and Chrome
const { chromium } = require("playwright"), path = require("path");
(async () => {
  const b = await chromium.launch({ executablePath: process.argv[3] || "/usr/bin/google-chrome" }), p = await b.newPage(), errors = [];
  p.on("pageerror", e => errors.push(e.message));
  await p.goto("file://" + path.resolve(__dirname, "../explorer/index.html"));
  await p.setInputFiles("#file", process.argv[2]); await p.click("#shelf .go"); await p.click("#t-walk");
  console.log(await p.evaluate(() => {
    stopWalk(); const out = [], STEP = [[0, -1], [0, 1], [-1, 0], [1, 0]];
    // 1. Passability: routine $74E4 against the rule, on random cells.
    const m = new Machine(3), z = m.z, R = m.ram; m.ram[0x1FFC] = m.ctl = 0x80;
    for (const [name, v] of RIDES) {
      let n = 0, bad = 0, ex = "";
      for (let pl = 0; pl < 3; pl++) {
        if (v === 12 && pl !== 2) continue; const g = sheet(pl).grid, at_ = (x, y) => g[((y + 96) % 96) * 128 + ((x + 128) % 128)];
        for (let k = 0; k < 1500; k++) {
          const x = Math.random() * 128 | 0, y = Math.random() * 96 | 0; teleport(m, pl, (y / 12 | 0) << 4 | y % 12, x); R[0x308] = pl;
          const o = word(X(0x0B6A) + 0) && SHEETS[B.crc] + 14 * pl; R[0x260] = rom[o]; R[0x261] = rom[o + 1]; R[0x262] = rom[o + 2]; m.irq = 0; m.call(X(0x723D));
          for (let d = 0; d < 4; d++) {
            R[0x30E] = v; const [dx, dy] = STEP[d];
            const cells = !v ? [[x + dx, y + dy]] : dx ? [[x + (dx < 0 ? -2 : 1), y - 1], [x + (dx < 0 ? -2 : 1), y]] : [[x - 1, y + (dy < 0 ? -2 : 1)], [x, y + (dy < 0 ? -2 : 1)]];
            const want = cells.some(([a, c]) => { let q = at_(a, c); if (v === 12 && q >= 0xD8 && q < 0xE0) q = 0xD7; return attr(pl, q) & (v === 8 ? 10 : 1); });
            const keep = R.slice(0xC00, 0x1000); z.r[7] = 2 * (d + 1); m.call(X(0x74E4)); const got = !(z.r[6] & 64); R.set(keep, 0xC00);
            n++; if (got !== !!want) { bad++; ex ||= ` e.g. planet ${pl} (${x}, ${y}) ${WAYS[d]} game ${got} rule ${want}`; }
          }
        }
      }
      out.push(`${name}: ${n} moves tested, ${bad} differences${ex}`);
    }
    // 2. Speed and images: the whole game walks in the four directions.
    for (const [name, v] of RIDES.slice(0, 2)) {
      P.at = [0, 0x36, 72]; P.ride = 0; P.crew = [1, 1, 1, 1]; walkFrom(); stopWalk(); const w = P.m;
      if (v) { const why = board(v); if (why) { out.push(name + ": " + why); continue; } goMain(w); settle(w, 9); }
      for (let k = 0; k < 100; k++) { w.pad = 0; walkFrame(w); }
      let best = ""; for (const [key, d] of [[1, 0], [2, 1], [4, 2], [8, 3]]) {
        const from = whereIs(w); w.pad = key; const imgs = [], pos = () => (w.ram[0x301] | w.ram[0x302] << 8) + 2048 * 0 + w.ram[0x305] + 192 * w.ram[0x306], a = pos();
        for (let k = 0; k < 32; k++) { walkFrame(w); imgs.push(w.ram[0x810]); } const px = Math.abs(pos() - a); w.pad = 0; for (let k = 0; k < 40; k++) walkFrame(w);
        best += ` ${WAYS[d]} ${px} px in 32 frames, images ${[...new Set(imgs)].join(",")};`;
      }
      out.push(name + ":" + best);
    }
    // 3. Every image drawn is the one the game sends to the video processor.
    const D = castData(), w = P.m = boot(3); let same = 0, all = 0; const bus = (o, len, to) => { all++; let ok = true; for (let k = 0; k < len; k++) if (w.vram[to + k] !== rom[o + k]) ok = false; same += ok; };
    CAST.forEach(([, , send, h, n], i) => { for (let k = 0; k < n; k++) { w.write(0xFFFF, 28); w.z.r[2] = k; w.call(X(send)); bus(D.heroes[i].base + k * 64 * h, 64 * h, [0x3540, 0x3600, 0x36C0, 0x3780][i]); } });
    for (let k = 0; k < 14; k++) { w.ram[0x202] = 9; w.z.r[2] = k; w.call(X(0x6293)); bus(D.cars + 512 * k, 512, 0x3540); }
    // 4. Random battles: number of battles after walking for a long time.
    const fightCount = (on, cave, frames) => {
      setFights(on); let traps = 0, fights = 0, rolls = 0;
      let trip = 0; const start = () => { const gates = [...$("wplace").options].map(o => o.value.split(",").map(Number)).filter(a => a[0] < 3); P.at = gates[trip++ % gates.length];  P.ride = 0; P.crew = [1, 1, 1, 1]; walkFrom(); stopWalk(); const w = P.m; if (cave) { w.ram[0x30D] = 0; w.ram[0x30C] = 0xA2; w.ram[0x30A] = 1; w.ram[0x315] = 1; w.ram[0x202] = 10; goMain(w); for (let k = 0; k < 200; k++) walkFrame(w); } const st = w.z.step.bind(w.z), back = cave ? X(0x0F3C) + 31 : X(0x5F63) + 0x4D; w.z.step = () => { if (w.z.pc === X(0x05B1) && w.z.read2(w.z.sp) === back) rolls++; st(); }; return w; };
      let w = start(); const want = cave ? 11 : 9;
      for (let f = 0; f < frames; f++) {
        w.pad = cave ? (f % 48 < 6 ? 8 : 1) : (f % 64 ? w.pad || 1 : [1, 2, 4, 8][(Math.random() * 4) | 0]); walkFrame(w);
        const fight = w.ram[0x29D]; if (fight) { if (!cave && w.ram[0x2E6] === 0x19 && w.ram[0x2E5] >= 0xC3 && w.ram[0x2E5] < 0xC7) traps++; else fights++; } if (fight || w.ram[0x202] !== want || f % 1500 === 1499) w = start();
      }
      return `${fights} battles for ${rolls} rolls${traps ? ` and ${traps} sand traps` : ""}`;
    };
    for (const [n, c] of [["map", false], ["dungeon", true]]) out.push(`${n}: setting none, ${fightCount(0, c, 60000)}; as in the game, ${fightCount(1, c, 60000)}`);
    setFights(0);
    out.push(`images: ${same} identical out of ${all}`);
    return out.join("\n");
  }), errors);
  await b.close();
})();
