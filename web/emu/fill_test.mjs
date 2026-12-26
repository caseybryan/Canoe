// SPDX-License-Identifier: GPL-3.0-only
// Canoe: BEAT FILL in the browser build, a kids build (web/emu/build.sh), in Node:
//   node web/emu/fill_test.mjs [build/emu/felucca.wasm] [OUT_DIR]
// Checks: ARP held rolls and, let go, the song goes on exactly in its place; each of the screen's fills is heard and
// differs from the song; a roll over an empty song stops by itself. OUT_DIR: the screens as PPM, the fills as WAV.
import fs from "fs";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), out = process.argv[3];
const B = { LFO: 3, HOME: 6, ARP: 8, PLAY: 10, OCTDN: 12, OCTUP: 13 };
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];   // F3 .. G5
let fails = 0;
const check = (what, ok) => { console.log(`fill: ${what.padEnd(80)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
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
const peak = (a) => a.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
const rms = (a) => Math.sqrt(a.reduce((m, v) => m + v * v, 0) / a.length);
const shot = (name) => {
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
const env = (a) => { const r = []; for (let i = 0; i + 1102 < a.length; i += 1102) r.push(rms(a.subarray(i, i + 1102))); return r; };
const far = (a, b) => { const x = env(a), y = env(b); return Math.sqrt(x.reduce((m, v, i) => m + (v - y[i]) ** 2, 0) / x.reduce((m, v) => m + v * v, 0)); };
// from PLAY: a second and a half, `press` held for one second, let go, two seconds more
const take = (press) => {
  tap(B.PLAY); render(1500);
  tap(B.PLAY);
  const a = render(1500);
  if (press) press(1);
  const h = render(1000);
  if (press) { shot(`held_${press.label}`); press(0); }
  render(1000);                                        // (what still rings)
  const z = render(2000);
  if (press) { const w = new Float32Array(a.length + h.length + z.length); w.set(a); w.set(h, a.length); w.set(z, a.length + h.length); wav(press.label, w); }
  return { h, z };
};
const keys = (n, label) => Object.assign((d) => ex.web_keys(d ? 1 << WHITE[n] : 0), { label });

render(2600);
ex.web_buttons(1 << B.ARP); const r = render(2000); shot("empty_roll"); ex.web_buttons(0);
check("ARP held from power-on: a roll", peak(r.subarray(44100)) > 0.05);
render(3000);
check(".. let go: silence again", peak(render(1000)) < 0.01);
tap(B.LFO); render(300); tap(B.OCTUP); shot("hint");
const song = take(null), roll = take(Object.assign((d) => ex.web_buttons(d ? 1 << B.ARP : 0), { label: "arp" }));
const same = far(take(null).z, song.z);
check(`ARP held on the band: a roll (${far(song.h, roll.h).toFixed(2)}), then the song in its place (${far(song.z, roll.z).toFixed(2)}, the song itself ${same.toFixed(2)})`,
      far(song.h, roll.h) > 0.2 && far(song.z, roll.z) < same + 0.15);
tap(B.ARP); render(1500); shot("screen");
const NAME = ["roll", "smash", "stutter", "alone"];
let ok = true;
for (let n = 0; n < 16; n++) {
  const t = take(keys(n, `${NAME[n >> 2]}_${(n & 3) + 1}`)), d = far(song.h, t.h), b = far(song.z, t.z), p = peak(t.h);
  const good = p > 0.02 && p <= 1 && d > 0.08 && b < same + 0.2;
  if (out || !good) console.log(`  ${NAME[n >> 2]} ${(n & 3) + 1}: peak ${p.toFixed(2)}, off the song ${d.toFixed(2)}, after it ${b.toFixed(2)}`);
  ok &&= good;
}
check("the sixteen fills: heard, not the song, and the song is back in its place after", ok);
process.exit(fails ? 1 : 0);
