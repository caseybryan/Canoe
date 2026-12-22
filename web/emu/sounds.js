// SPDX-License-Identifier: GPL-3.0-only
// Canoe: your own sounds in the emulator. Turns a recording or a sound file into a Felucca user sample slot (the
// 480 B header, IMA ADPCM at 22050 Hz: web/EDITOR_PROTOCOL.md "User sample slot"), which the page hands to the
// simulated FM-1 (felucca_web.c web_smp_put). The encoder is web/editor.html's (hugelton/Felucca, GPL-3.0), itself a
// port of tools/sampleio.py: web/emu/sounds_test.mjs checks that it still gives sampleio's bytes.
export const RATE = 22050, SLOT = 0x14000, DATA = 512, HDR = 480;
// what a sound may be at most: up to 77,312 B the slot's last sector stays free for slices set by hand (slice_store.c)
export const MAX_SAMPLES = 77312 * 2, MAX_SECONDS = MAX_SAMPLES / RATE;

const CRC = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c; });
export function crc32(b) { let c = 0xFFFFFFFF; for (const x of b) c = CRC[(c ^ x) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; }

const IMA_STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88,
  97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
  724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660,
  4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818,
  18500, 20350, 22385, 24623, 27086, 29794, 32767];
const IMA_IDX = [-1, -1, -1, -1, 2, 4, 6, 8];
export function imaEncode(s) {                        // 4 bit, low nibble first, from predictor 0 / index 0
  let pred = 0, idx = 0;
  const out = new Uint8Array((s.length + 1) >> 1);
  for (let n = 0; n < s.length; n++) {
    const step = IMA_STEP[idx];
    let diff = s[n] - pred, code = 0, vd = step >> 3;
    if (diff < 0) { code = 8; diff = -diff; }
    if (diff >= step) { code |= 4; diff -= step; vd += step; }
    if (diff >= step >> 1) { code |= 2; diff -= step >> 1; vd += step >> 1; }
    if (diff >= step >> 2) { code |= 1; vd += step >> 2; }
    pred = Math.max(-32768, Math.min(32767, code & 8 ? pred - vd : pred + vd));
    idx = Math.max(0, Math.min(88, idx + IMA_IDX[code & 7]));
    out[n >> 1] |= n & 1 ? code << 4 : code;
  }
  return out;
}

// mono samples (floats at RATE) -> the part with sound in it, at most MAX_SAMPLES, as loud as it goes; null: silence
export function tidy(x) {
  let pk = 0;
  for (const v of x) pk = Math.max(pk, Math.abs(v));
  if (pk < 0.001) return null;
  let a = 0, b = x.length;
  while (Math.abs(x[a]) < pk * 0.02) a++;
  while (Math.abs(x[b - 1]) < pk * 0.02) b--;
  a = Math.max(0, a - 110);                           // 5 ms before, 20 ms after
  b = Math.min(x.length, b + 441);
  const cut = b - a > MAX_SAMPLES;
  if (cut) b = a + MAX_SAMPLES;
  const s = new Int16Array(b - a), fade = Math.min(44, s.length >> 1);
  pk = 0;
  for (let i = a; i < b; i++) pk = Math.max(pk, Math.abs(x[i]));
  for (let i = 0; i < s.length; i++) {
    const g = Math.min(1, a > 0 ? i / fade : 1, b < x.length ? (s.length - 1 - i) / fade : 1);
    s[i] = Math.trunc(x[a + i] / pk * 30000 * g);
  }
  return { s, cut };
}

// one sound over all the keys, at its own pitch on C4 -> the slot's bytes (header, then the data from 512 on)
export function slotImage(name, s) {
  const data = imaEncode(s), out = new Uint8Array(DATA + data.length), v = new DataView(out.buffer);
  if (out.length > SLOT) throw new Error("too long");
  v.setUint32(0, 0x504D5346, true);
  v.setUint16(4, 1, true);
  out[6] = 1;
  const nm = String(name).toUpperCase().replace(/[^\x20-\x7E]/g, "").trim().slice(0, 8);
  for (let i = 0; i < nm.length; i++) out[8 + i] = nm.charCodeAt(i);
  v.setUint32(16, data.length, true);
  v.setUint32(20, crc32(data), true);
  v.setUint32(36, s.length, true);                    // the zone: off 0, n, loop start 0, loop end, rate, root, ..
  v.setUint32(44, s.length - 1, true);
  v.setUint32(48, Math.round(RATE / 44100 * 65536), true);
  v.setInt16(52, 60 * 16, true);
  out[58] = 127;                                      // keys 0..127
  out.set(data, DATA);
  return out;
}

// a sound to try without a file or a microphone: a robot singing eight different sounds
export function robot() {
  const n = Math.round(RATE * 0.3), x = new Float64Array(n * 8);
  const F = [[730, 1090], [270, 2290], [300, 870], [530, 1840], [570, 840], [660, 1720], [270, 2290], [730, 1090]];
  const P = [131, 165, 196, 262, 196, 330, 392, 523];
  for (let j = 0; j < 8; j++)
    for (let h = 1; h * P[j] < 5000; h++) {
      const f = h * P[j], g = (Math.exp(-(((f - F[j][0]) / 160) ** 2)) + 0.6 * Math.exp(-(((f - F[j][1]) / 220) ** 2)) + 0.04) / Math.sqrt(h);
      for (let i = 0; i < n; i++) {
        const t = i / RATE, env = Math.min(1, i / 80) * Math.min(1, (n - i) / 1500) * Math.exp(-t * 4);
        x[j * n + i] += g * env * Math.sin(2 * Math.PI * f * t + h * h);
      }
    }
  return x;
}

// a sound file's or a recording's bytes -> mono floats at RATE (whatever the browser can play)
export async function decode(buf) {
  const Ctx = window.OfflineAudioContext || window.webkitOfflineAudioContext;
  const ab = await new Ctx(1, 1, RATE).decodeAudioData(buf);
  const x = new Float64Array(ab.length);
  for (let c = 0; c < ab.numberOfChannels; c++) ab.getChannelData(c).forEach((v, i) => { x[i] += v / ab.numberOfChannels; });
  return x;
}
