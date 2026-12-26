// SPDX-License-Identifier: GPL-3.0-only
// Canoe: SILLY VOICES in the browser build, a kids build (web/emu/build.sh), in Node, with the panel and what is heard:
//   node web/emu/silly_test.mjs [build/emu/felucca.wasm] [OUT_DIR]
// Checks, on each part: TINY sounds an octave higher and GIANT an octave lower, all are heard about as loud as the sound
// itself, NORMAL is the sound again; a loop takes the voice too; OCT- puts it back. OUT_DIR: the screens as PPM, WAVs.
import fs from "fs";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), out = process.argv[3];
const B = { FX: 0, LFO: 3, HOME: 6, PLAY: 10, OCTDN: 12, OCTUP: 13 };
const NAME = ["NORMAL", "TINY", "GIANT", "ROBOT", "UNDERWATER"];
let fails = 0;
const check = (what, ok) => { console.log(`silly: ${what.padEnd(80)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const { instance } = await WebAssembly.instantiate(bytes, {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_boot();
const render = (ms) => {
  const a = new Float32Array(Math.round(ms * 44.1 / 128) * 128);
  for (let k = 0; k < a.length; k += 128) {
    ex.web_render(128);
    a.set(new Float32Array(mem.buffer, ex.web_out_l(), 128), k);
  }
  return a;
};
const tap = (b) => { ex.web_buttons(1 << b); render(60); ex.web_buttons(0); render(60); };
const turn = (e, d) => { for (; d; d -= Math.sign(d)) { ex.web_enc(e, Math.sign(d)); render(40); } };
const rms = (a) => Math.sqrt(a.reduce((m, v) => m + v * v, 0) / a.length);
const peak = (a) => a.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
const shot = (name) => {
  if (!out) return;
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 57600), p = Buffer.alloc(57600 * 3);
  fb.forEach((v, i) => { const c = (v >> 8 | v << 8) & 0xFFFF; p[3 * i] = (c >> 11) * 255 / 31; p[3 * i + 1] = (c >> 5 & 63) * 255 / 63; p[3 * i + 2] = (c & 31) * 255 / 31; });
  fs.writeFileSync(`${out}/${name}.ppm`, Buffer.concat([Buffer.from("P6\n240 240\n255\n"), p]));
};
const has = (a, m) => {                                 // how much of MIDI note m is in it (Goertzel)
  const c = 2 * Math.cos(2 * Math.PI * 440 * 2 ** ((m - 69) / 12) / 44100); let p = 0, q = 0;
  for (const v of a) { const r = v + c * p - q; q = p; p = r; }
  return p * p + q * q - c * p * q;
};
const low = (a) => { let t = 0; const l = []; for (let m = 16; m < 120; m++) l.push(has(a, m)); const top = Math.max(...l); while (l[t] < top * 0.1) t++; return t + 16; };
const SHIFT = [0, 12, -12];
render(2600); tap(B.HOME); render(300);                 // the band screen, the drums on the keys
tap(B.FX); render(200); shot("screen");
for (let part = 0; part < 4; part++) {
  if (part) { turn(0, 1); render(100); }
  const base = [], line = [];
  let ok = true;
  for (let v = 0; v <= 5; v++) {
    render(1500);
    ex.web_keys(1 << 12); const a = render(part ? 700 : 300); shot(`p${part}_v${v}`); ex.web_keys(0);
    const s = a.subarray(a.length >> 2), r = rms(s) / (base[0] ?? rms(s)), n = low(s);
    if (!v) { base[0] = rms(s); base[1] = n; }
    line.push(`${NAME[v % 5]} ${n} x${r.toFixed(2)}`);
    ok &&= peak(a) > 0.01 && peak(a) <= 1 && r > 0.3 && r < 2.5;
    if (part && v < 3) ok &&= Math.abs(n - base[1] - SHIFT[v]) <= 1;
    if (v === 5) ok &&= Math.abs(r - 1) < 0.15 && Math.abs(n - base[1]) <= 1;
    tap(B.FX);
  }
  turn(3, -5);                                          // (KNOB 1: all the way back to NORMAL)
  check(`part ${part + 1}: ${line.join(", ")}`, ok);
}
// a loop takes the voice too, and OCT- puts back what was there
tap(B.OCTUP); render(2000); tap(B.LFO); render(300); tap(B.OCTUP); render(300); tap(B.PLAY); render(1500);
const play = () => { tap(B.PLAY); const a = render(4000); tap(B.PLAY); render(1500); return a; };
const env = (a) => { const r = []; for (let i = 0; i + 1102 < a.length; i += 1102) r.push(rms(a.subarray(i, i + 1102))); return r; };
const far = (a, b) => { const x = env(a), y = env(b); return Math.sqrt(x.reduce((m, v, i) => m + (v - y[i]) ** 2, 0) / x.reduce((m, v) => m + v * v, 0)); };
const song = play(), same = far(song, play()), all = (d) => { for (let i = 0; i < 4; i++) { turn(3, d); turn(0, i < 3 ? 1 : -3); } };
turn(0, -3); tap(B.FX); render(200); all(1); const tiny = play(); shot("tiny_song"); all(1); const giant = play(); tap(B.OCTDN); render(1000);
const back = far(song, play());
check(`a loop is TINY (${far(song, tiny).toFixed(2)}), GIANT (${far(song, giant).toFixed(2)}); OCT-: as it was (${back.toFixed(2)}, itself ${same.toFixed(2)})`,
      far(song, tiny) > 0.2 && far(song, giant) > 0.2 && peak(tiny) <= 1 && peak(giant) <= 1 && back < same + 0.1);
tap(B.FX); turn(3, 4); turn(0, 1); turn(3, 3); tap(B.OCTUP); render(1500); shot("band");
process.exit(fails ? 1 : 0);
