// SPDX-License-Identifier: GPL-3.0-only
// Canoe: VERSE AND CHORUS in the browser build, a kids build (web/emu/build.sh), in Node:
//   node web/emu/verse_test.mjs [build/emu/felucca.wasm] [SHOTS_DIR]
// Checks: a chorus made and changed with the panel alone, the jump heard, both parts still there after the power goes off
// (the autosave) and after SAVE and MY SONGS. SHOTS_DIR: the screens as PPM.
import fs from "fs";
import { storeSectors, restoreSectors } from "./worklet.js";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), shots = process.argv[3];
const B = { EDIT: 4, HOME: 6, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13, GLO: 5, SEQ: 9, SAVE: 7 };
let fails = 0;
const check = (what, ok) => { console.log(`verse: ${what.padEnd(76)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };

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

let d = await device();
for (const k of [0, 7, 14, 21]) d.key(k, 60);                /* the drum grid it starts on: a kick on four steps */
d.tap(B.HOME); d.tap(B.GLO); d.shot("1_stop_and_go");
d.tap(B.GLO); d.shot("2_no_chorus");
d.key(26, 60); d.shot("3_chorus_made");
d.tap(B.HOME); d.tap(B.SEQ);
for (const k of [0, 7, 14, 21]) d.key(k, 60);                /* the chorus: the kicks away */
d.render(200);
d.tap(B.HOME); d.shot("4_band_chorus");
d.tap(B.GLO); d.tap(B.GLO);
d.tap(B.PLAY); d.render(300);
const quiet = peak(d.render(2500));
d.key(0, 60); d.shot("5_waiting"); d.render(2500);
const loud = peak(d.render(2500)); d.shot("6_verse_playing");
check(`the chorus has no drums, the verse has (${quiet.toFixed(3)}, ${loud.toFixed(3)})`, quiet < 0.01 && loud > 0.05);
d.tap(B.PLAY); d.tap(B.OCTUP); d.shot("7_copy_question"); d.tap(B.OCTDN);
d.render(75000);                                             /* the autosave: 10 s after the last change, a minute apart */
d = await device(d.keep());
d.shot("8_after_power_off");
const parts = () => {
  d.tap(B.HOME); d.tap(B.GLO); d.tap(B.GLO); d.shot("9_again");
  const r = [];
  for (const k of [26, 0]) { d.key(k, 60); d.tap(B.PLAY); d.render(300); r.push(peak(d.render(2200))); d.tap(B.PLAY); d.render(1500); }
  return r[0] < 0.01 && r[1] > 0.05;
};
check("power off and on: both parts are there", parts());
d.tap(B.SAVE); d.tap(B.OCTUP); d.render(300);
d.ex.web_buttons(1 << B.HOME | 1 << B.SAVE); d.render(1800); d.ex.web_buttons(0); d.render(60); d.tap(B.OCTUP); d.tap(B.OCTUP);
d.shot("10_started_over");
d = await device(d.keep());
d.ex.web_buttons(1 << B.HOME); d.render(1000); d.ex.web_buttons(0); d.render(60);
d.turn(0, 1); d.tap(B.OCTUP); d.shot("11_my_songs"); d.tap(B.OCTUP); d.render(300); d.tap(B.OCTUP); d.render(300); d.shot("12_opened");
check("SAVE, START OVER, MY SONGS: both parts are there", parts());
process.exit(fails ? 1 : 0);
