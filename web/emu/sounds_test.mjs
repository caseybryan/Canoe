// SPDX-License-Identifier: GPL-3.0-only
// Canoe: MY SOUNDS in the browser build, a kids build (web/emu/build.sh), in Node:
//   node web/emu/sounds_test.mjs [build/emu/felucca.wasm] [SHOTS_DIR]
// Checks: sounds.js builds the slot tools/sampleio.py does, byte for byte; a sound sent opens MY SOUNDS; the white
// keys play different pieces; it is kept in the flash over a restart; a damaged one is refused. SHOTS_DIR: the
// screens as PPM.
import fs from "fs";
import { execFileSync } from "child_process";
import { storeSectors, restoreSectors } from "./worklet.js";
import { robot, tidy, slotImage, MAX_SAMPLES, HDR, DATA } from "./sounds.js";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), shots = process.argv[3];
const B = { EDIT: 4, HOME: 6, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 }, K1 = 3, K2 = 4, K3 = 5, K4 = 6;
let fails = 0;
const check = (what, ok) => { console.log(`sounds: ${what.padEnd(76)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };

async function device(saved) {
  const { instance } = await WebAssembly.instantiate(bytes, {});
  const ex = instance.exports, mem = ex.memory, d = { ex };
  ex._initialize();
  ex.web_nor_erase();
  const nor = () => new Uint8Array(mem.buffer, ex.web_nor(), ex.web_nor_size());
  if (saved) restoreSectors(nor(), saved);
  ex.web_boot();
  d.render = (ms) => {
    const out = new Float32Array(Math.round(ms * 44.1));
    for (let k = 0; k < out.length; k += 128) {
      const m = Math.min(128, out.length - k);
      ex.web_render(m);
      out.set(new Float32Array(mem.buffer, ex.web_out_l(), m), k);
    }
    return out;
  };
  d.tap = (b) => { ex.web_buttons(1 << b); d.render(60); ex.web_buttons(0); d.render(60); };
  d.turn = (e, n) => { for (let i = 0; i < Math.abs(n); i++) { ex.web_enc(e, Math.sign(n)); d.render(40); } };
  d.key = (k, ms) => { ex.web_keys(1 << k); const a = d.render(ms); ex.web_keys(0); d.render(400); return a; };
  d.put = (k, img) => { new Uint8Array(mem.buffer, ex.web_smp_buf(), img.length).set(img); const rc = ex.web_smp_put(k); d.render(60); return rc; };
  d.keep = () => storeSectors(nor());
  d.shot = (name) => {
    d.render(60);
    if (!shots) return;
    const fb = new Uint16Array(mem.buffer, ex.web_screen(), 57600), p = Buffer.alloc(57600 * 3);
    fb.forEach((v, i) => { const c = (v >> 8 | v << 8) & 0xFFFF; p[3 * i] = (c >> 11) * 255 / 31; p[3 * i + 1] = (c >> 5 & 63) * 255 / 63; p[3 * i + 2] = (c & 31) * 255 / 31; });
    fs.writeFileSync(`${shots}/${name}.ppm`, Buffer.concat([Buffer.from("P6\n240 240\n255\n"), p]));
  };
  d.render(2600);
  return d;
}
const peak = (a) => a.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
const differ = (a, b) => { let s = 0, e = 0; a.forEach((v, i) => { s += (v - b[i]) ** 2; e += v * v; }); return s > e * 0.2; };

const { s } = tidy(robot()), img = slotImage("Robot!", s);
const py = execFileSync("python3", ["-c", `import sys, struct
sys.path.insert(0, "tools")
import sampleio
d = sys.stdin.buffer.read()
h, a = sampleio.user_slot("Robot!", [(list(struct.unpack("<%dh" % (len(d) // 2), d)), 60, 0, 127)])
sys.stdout.buffer.write(h.ljust(512, b"\\0") + a)`], { input: Buffer.from(s.buffer), maxBuffer: 1 << 22 });
check("a slot is tools/sampleio.py's, byte for byte", HDR < DATA && Buffer.from(img).equals(py));
const long = tidy(new Float64Array(400000).fill(0.5));
check("a long sound is cut to what fits, silence is refused", long.cut && long.s.length === MAX_SAMPLES && tidy(new Float64Array(5000)) === null && !tidy(robot()).cut);

const a = await device();
a.tap(B.HOME);
a.shot("band");
a.tap(B.EDIT);
a.shot("beat");
const beat = [0, 2, 4].map((k) => a.key(k, 150));
check("EDIT, no sound sent yet: BEAT, its pieces on the white keys", beat.every((x) => peak(x) > 0.02) && differ(beat[0], beat[1]) && differ(beat[1], beat[2]));
a.turn(K1, -1);
a.shot("empty");
a.tap(B.OCTDN);
check("a damaged sound is refused", (() => { const bad = img.slice(); bad[900] ^= 1; return a.put(0, bad) === 3 && a.ex.web_smp_used() === 0; })());
check("a sound goes in", a.put(0, img) === 0 && a.ex.web_smp_used() === 1);
a.shot("new");
const p = [0, 2, 4, 6, 7, 9, 11, 12].map((k) => a.key(k, 200));
check("it is on the keys, eight pieces, no two the same", p.every((x) => peak(x) > 0.02) && p.every((x, i) => !i || differ(x, p[i - 1])));
a.ex.web_keys(1 << 4); a.render(100); a.shot("playing"); a.ex.web_keys(0); a.render(500);
a.turn(K2, 1); a.shot("cut16");
a.turn(K2, 1); a.shot("hits");
a.turn(K2, -4); a.shot("whole");
const lo = a.key(7, 200), hi = a.key(19, 200), cross = (x) => x.reduce((n, v, i) => n + (i && (v > 0) !== (x[i - 1] > 0)), 0);
check("WHOLE: the keys play it, higher to the right", peak(lo) > 0.02 && peak(hi) > 0.02 && cross(hi) > cross(lo) * 1.4);
a.turn(K2, 2); a.turn(K3, 2); a.turn(K4, 1); a.shot("backward");
a.tap(B.OCTUP); a.shot("kept");
a.tap(B.EDIT); a.tap(B.REC); a.shot("loop"); a.tap(B.REC); a.render(200);
const b = await device(a.keep());
check("kept over a restart", b.ex.web_smp_used() === 1);
if (fails) process.exit(1);
