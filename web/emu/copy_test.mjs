// SPDX-License-Identifier: GPL-3.0-only
// Canoe: COPY ME in the browser build, a kids build (web/emu/build.sh), in Node, played only by what it lights and sounds:
//   node web/emu/copy_test.mjs [build/emu/felucca.wasm] [OUT_DIR]
// Checks: the FM-1's notes are heard, every pad sounds different, a player who presses the lit pads gets a longer tune each
// time, three wrong ones end it, and so on EASY, on HARD and with the drums. OUT_DIR: the screens as PPM.
import fs from "fs";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), out = process.argv[3];
const B = { ENV: 2, LFO: 3, HOME: 6, ARP: 8, PLAY: 10, OCTDN: 12, OCTUP: 13 };
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];   // F3 .. G5
let fails = 0;
const check = (what, ok) => { console.log(`copy: ${what.padEnd(80)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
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
const shot = (name) => {
  if (!out) return;
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 57600), p = Buffer.alloc(57600 * 3);
  fb.forEach((v, i) => { const c = (v >> 8 | v << 8) & 0xFFFF; p[3 * i] = (c >> 11) * 255 / 31; p[3 * i + 1] = (c >> 5 & 63) * 255 / 63; p[3 * i + 2] = (c & 31) * 255 / 31; });
  fs.writeFileSync(`${out}/${name}.ppm`, Buffer.concat([Buffer.from("P6\n240 240\n255\n"), p]));
};
// the pad that is white on the screen (95 .. 154 high), n pads, -1 none; the colour of the card's frame says whose turn
const px = (x, y) => { const v = new Uint16Array(mem.buffer, ex.web_screen(), 57600)[y * 240 + x]; return (v >> 8 | v << 8) & 0xFFFF; };
const lum = (v) => (v >> 11) * 255 / 31 + (v >> 5 & 63) * 255 / 63 + (v & 31) * 255 / 31;
const padx = (i, n) => n === 4 ? 31 + 59 * i : 3 + 59 * (i >> 1) + (i & 1) * 29 + 14;
const lit = (n) => { const l = []; for (let i = 0; i < n; i++) if (lum(px(padx(i, n), 125)) > 700) l.push(i); return l.length === 1 ? l[0] : -1; };
const green = () => { const v = px(5, 60); return (v >> 5 & 63) > 45 && (v >> 11) < 15 && (v & 31) < 20; };   // YOUR TURN
const listen = (n) => {                                // what it plays, until it is the kid's turn
  const tune = []; let last = -1, loud = 0;
  for (let t = 0; t < 40000 && !green(); t += 20) {
    loud = Math.max(loud, peak(render(20)));
    const p = lit(n);
    if (p !== last && p >= 0) { if (tune.length) heard.push(loud); loud = 0; tune.push(p); if (tune.length === 3) shot(`listen${n}`); }
    last = p;
  }
  heard.push(loud);
  return tune;
};
let heard = [];
const press = (i, n) => { ex.web_keys(1 << WHITE[i * 16 / n]); const a = render(180); ex.web_keys(0); render(90); return a; };
const turnTo = (d) => { for (; d; d -= Math.sign(d)) { ex.web_enc(0, Math.sign(d)); render(40); } };
const has = (a, m) => {                                 // how much of MIDI note m is in it (Goertzel)
  const c = 2 * Math.cos(2 * Math.PI * 440 * 2 ** ((m - 69) / 12) / 44100); let p = 0, q = 0;
  for (const v of a) { const r = v + c * p - q; q = p; p = r; }
  return p * p + q * q - c * p * q;
};
const note = (a) => { let best = 0, at = 0; for (let m = 36; m < 97; m++) { const v = has(a, m); if (v > best) { best = v; at = m; } } return at; };
const game = (name, n, rounds) => {
  let ok = true, before = [];
  heard = [];
  for (let r = 1; r <= rounds; r++) {
    const t = listen(n);
    ok &&= t.length === r && before.every((v, i) => v === t[i]);
    before = t;
    if (r === 3) shot(`turn_${name}`);
    for (const p of t) ok &&= peak(press(p, n)) > 0.01;
    if (r === 3) { render(200); shot(`yes_${name}`); }
    render(100);
  }
  check(`${name}: ${rounds} tunes copied, each a note longer: ${before.join(" ")}`, ok);
  check(`${name}: each note of the FM-1's is heard (the quietest ${Math.min(...heard).toFixed(3)})`, Math.min(...heard) > 0.01);
  const t = listen(n);
  for (let h = 0; h < 3; h++) { press((t[0] + 1) % n, n); if (!h) shot(`oops_${name}`); if (h < 2) { render(1500); listen(n); } }
  render(2500); shot(`over_${name}`);
  check(`${name}: three wrong ones: over, no turn comes`, !green());
};
render(2600);
tap(B.HOME); render(300); turnTo(3); render(300);      // the band screen, the TUNE on the keys
tap(B.ENV);
game("EASY", 4, 6);
const ring = (i, n) => { render(1500); return note(press(i, n)); };
const four = [0, 1, 2, 3].map((i) => ring(i, 4));
turnTo(1);
game("HARD", 8, 8);
const eight = [...Array(8).keys()].map((i) => ring(i, 8));
check(`the pads go up the scale: HARD ${eight.join(" ")}, EASY ${four.join(" ")}`,
      [four, eight].every((l) => l.every((v, i) => !i || v > l[i - 1])));
turnTo(1); listen(4); shot("player1"); press(0, 4);
tap(B.OCTDN); render(300); turnTo(-3); render(200);    // the drums
tap(B.ENV); turnTo(-2);
game("DRUMS", 4, 3);
process.exit(fails ? 1 : 0);
