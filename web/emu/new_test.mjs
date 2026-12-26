// SPDX-License-Identifier: GPL-3.0-only
// Canoe: SURPRISE ME in the browser build, a kids build (web/emu/build.sh), in Node:
//   node web/emu/new_test.mjs [build/emu/felucca.wasm] [OUT_DIR]
// Checks: one press of LFO from power-on is heard, another sounds different, OCT- brings the first one back, and to the
// end the silence the song started with; ten surprises never clip or fall silent. OUT_DIR: the screens as PPM and the
// surprises as WAV.
import fs from "fs";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), out = process.argv[3];
const B = { LFO: 3, HOME: 6, SAVE: 7, PLAY: 10, OCTDN: 12, OCTUP: 13 };
let fails = 0;
const check = (what, ok) => { console.log(`surprise: ${what.padEnd(76)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const { instance } = await WebAssembly.instantiate(bytes, {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_boot();
const render = (ms) => {
  const a = new Float32Array(Math.round(ms * 44.1));
  for (let k = 0; k < a.length; k += 128) {
    const m = Math.min(128, a.length - k);
    ex.web_render(m);
    a.set(new Float32Array(mem.buffer, ex.web_out_l(), m), k);
  }
  return a;
};
const tap = (b) => { ex.web_buttons(1 << b); render(60); ex.web_buttons(0); render(60); };
const key = (k) => { ex.web_keys(1 << k); render(60); ex.web_keys(0); render(60); };
const peak = (a) => a.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
const rms = (a) => Math.sqrt(a.reduce((m, v) => m + v * v, 0) / a.length);
const shot = (name) => {
  render(60);
  if (!out) return;
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 57600), p = Buffer.alloc(57600 * 3);
  fb.forEach((v, i) => { const c = (v >> 8 | v << 8) & 0xFFFF; p[3 * i] = (c >> 11) * 255 / 31; p[3 * i + 1] = (c >> 5 & 63) * 255 / 63; p[3 * i + 2] = (c & 31) * 255 / 31; });
  fs.writeFileSync(`${out}/${name}.ppm`, Buffer.concat([Buffer.from("P6\n240 240\n255\n"), p]));
};
const wav = (name, a) => {
  if (!out) return;
  const b = Buffer.alloc(44 + a.length * 2);
  b.write("RIFF"); b.writeUInt32LE(36 + a.length * 2, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20);
  b.writeUInt16LE(1, 22); b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34);
  b.write("data", 36); b.writeUInt32LE(a.length * 2, 40);
  a.forEach((v, i) => b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(v * 32767))), 44 + i * 2));
  fs.writeFileSync(`${out}/${name}.wav`, b);
};
// two bars from PLAY, stopped first, so two takes of one song line up
const take = () => { tap(B.PLAY); render(1500); tap(B.PLAY); const a = render(4000); return a; };
const env = (a) => { const r = []; for (let i = 0; i + 1102 < a.length; i += 1102) r.push(rms(a.subarray(i, i + 1102))); return r; };
const far = (a, b) => { const x = env(a), y = env(b); return Math.sqrt(x.reduce((m, v, i) => m + (v - y[i]) ** 2, 0) / x.reduce((m, v) => m + v * v, 0)); };

render(2600); shot("0_power_on");
tap(B.LFO); shot("1_surprise");
check("one press of LFO from power-on is heard", peak(render(2000)) > 0.05);
const first = take();
tap(B.LFO); render(300); shot("2_another");
const second = take();
tap(B.OCTDN); shot("3_one_back");
const again = take();
check(`another one is different (${far(first, second).toFixed(2)}), OCT- is the first again (${far(first, again).toFixed(2)})`,
      far(first, second) > 0.2 && far(first, again) < 0.15);
key(25); render(300); shot("4_new_tune");
tap(B.OCTUP); render(1500); shot("5_band");
let ok = true;
for (let i = 0; i < 10; i++) {
  tap(B.LFO);
  if (!i) { ex.web_enc(0, 1); render(40); ex.web_enc(0, 1); render(40); ex.web_enc(0, 1); render(40); ex.web_enc(0, 1); render(40); }
  tap(B.LFO);
  const a = render(4300);
  wav(`song_${i}`, a);
  const p = peak(a), r = rms(a);
  ok &&= p > 0.05 && r > 0.005 && p <= 1;
  if (out) console.log(`  song ${i}: peak ${p.toFixed(3)} rms ${r.toFixed(3)}`);
}
shot("6_all");
check("ten more: each one is heard, none clips", ok);
for (let i = 0; i < 40; i++) tap(B.OCTDN);
shot("7_all_back");
check("OCT- to the end: silence, as it was", peak(render(3000).subarray(88200)) < 0.01);
process.exit(fails ? 1 : 0);
