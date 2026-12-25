// Measures what a frame costs in each game mode, at 60 and 50 Hz (docs/architecture.md).
// node tests/timing.js rom/ps1.sms [chrome]   needs Playwright and Chrome
const { chromium } = require("playwright"), path = require("path");
(async () => {
  const b = await chromium.launch({ executablePath: process.argv[3] || "/usr/bin/google-chrome" }), p = await b.newPage();
  await p.goto("file://" + path.resolve(__dirname, "../explorer/index.html"));
  await p.setInputFiles("#file", process.argv[2]); await p.click("#shelf .go");
  console.log(await p.evaluate(() => {
    const run = (name, setup, frames, pad, tries = 0) => {
      const m = prepare(T.all.find(e => e.key === "s1")).m, z = m.z, R = (a, v) => m.ram[a & 0x1FFF] = v;
      z.sp = 0xCB00; z.pc = X(0xAF); z.iff = 1; setup(R);
      const mode = m.ram[0x202] | 1, jobs = {}; let wait = 0, irq = 0, all = 0, low = 0xCB00, views = [], last = 0, end = z.cyc;
      for (let f = 0; f < frames; f++) {
        m.pad = pad(f); end += FRAME; const on = f > frames / 3 && m.ram[0x202] === mode && (mode === 13 || !m.ram[0x29D]);
        while (z.cyc < end) { const c = z.cyc, pc = z.pc; z.step(); if (on) { all += z.cyc - c; if (pc >= X(0x52) && pc < X(0x52) + 10) wait += z.cyc - c; if (z.sp > 0xC000) low = Math.min(low, z.sp); } }
        m.status |= 128; if (!z.iff) continue;
        const job = m.ram[0x208], ret = z.pc, sp = z.sp, c0 = z.cyc, v0 = m.video;
        z.iff = 0; z.halt = 0; z.push(z.pc); z.pc = 0x38; z.cyc += 13;
        while (!(z.pc === ret && z.sp === sp) && z.cyc - c0 < 3e5) z.step();
        if (on) { const j = jobs[job] ||= [0, 0, 0, 0]; j[0]++; j[1] += z.cyc - c0; j[2] = Math.max(j[2], z.cyc - c0); j[3] += m.video - v0; irq += z.cyc - c0; all += z.cyc - c0; if (job === 12) { if (last) views.push(f - last); last = f; } }
      }
      if (name.endsWith("turning") && views.length < 60 && tries < 40) return run(name, setup, frames, pad, tries + 1); // an encounter interrupted the run
      const pc = n => Math.round(100 * n / all) + "%";
      return `${HZ} Hz, ${name}: waiting ${pc(wait)}, interrupt ${pc(irq)}, game ${pc(all - wait - irq)}, stack ${0xCB00 - low} bytes` +
        (views.length ? `, one view every ${(views.reduce((a, v) => a + v) / views.length).toFixed(2)} frames (${views.length})` : "") +
        Object.entries(jobs).map(([k, j]) => `\n    job ${k}: ${j[0]} times, ${Math.round(j[1] / j[0])} cycles (max ${j[2]}), ${Math.round(j[3] / j[0])} video bytes`).join("");
    };
    const map = R => { R(0xC202, 8); R(0xC308, 4); R(0xC309, 4); R(0xC301, 16); R(0xC302, 6); R(0xC305, 0); R(0xC306, 1); R(0xC313, 16); R(0xC314, 6); R(0xC311, 0); R(0xC312, 1); };
    const cave = R => { R(0xC202, 10); R(0xC30D, 0); R(0xC30C, 0xA2); R(0xC30A, 1); R(0xC315, 1); };
    const out = [];
    for (const hz of [60, 50]) {
      setRate(hz);
      out.push(run("map, standing", map, 400, () => 0), run("map, walking", map, 700, f => [1, 8, 2, 4][(f / 60 | 0) % 4]),
        run("dungeon, standing", cave, 500, () => 0), run("dungeon, turning", cave, 700, f => f > 100 ? 8 : 0),
        run("battle", R => { R(0xC202, 12); R(0xC29E, 1); R(0xC29D, 255); R(0xC2E6, 8); }, 1600, f => f % 30 < 3 ? 32 : 0));
    }
    return out.join("\n");
  }));
  await b.close();
})();
