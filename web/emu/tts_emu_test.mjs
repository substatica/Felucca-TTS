// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Felucca-TTS contributors
// Felucca-TTS in the browser build (build/emu/felucca.wasm), in Node: what the device says as the panel is used, and
// that it is heard.
//   node web/emu/tts_emu_test.mjs [build/emu/felucca.wasm]
// Checks: the screen at power-on, with its cards; a page button; page numbers ("1 OF 2"); a knob turned (its name,
// then only its value while it stays the same knob); a fast turn spoken a few times, not on every detent; PRESETS
// (the track and its sound); the MENU's tab and row and a value; speech in the audio (and nothing when it is quiet or
// turned off).
import fs from "fs";
import { storeSectors, restoreSectors } from "./worklet.js";

const bytes = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm");
const B = { FX: 0, SCL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 };
const EN = { SELECT: 0, ALGO: 1, PRESETS: 2, K1: 3, K2: 4, K3: 5, K4: 6 };
let fails = 0;
const check = (what, ok, got) => {
  console.log(`tts: ${what.padEnd(70)} ${ok ? "ok" : "FAIL"}`);
  if (!ok) { fails++; if (got !== undefined) console.log(`     got ${JSON.stringify(got)}`); }
};

const { instance } = await WebAssembly.instantiate(bytes, {});
const ex = instance.exports, mem = ex.memory;
ex._initialize();
ex.web_nor_erase();
ex.web_boot();
let count = 0, peak = 0;
const said = [];
const text = () => { const b = new Uint8Array(mem.buffer, ex.web_tts_text(), 256); return new TextDecoder().decode(b.slice(0, b.indexOf(0))); };
const render = (ms) => {
  for (let k = 0; k < ms * 44.1; k += 128) {
    ex.web_render(128);
    for (const v of new Float32Array(mem.buffer, ex.web_out_l(), 128)) peak = Math.max(peak, Math.abs(v));
    if (ex.web_tts_count() !== count) { count = ex.web_tts_count(); said.push(text()); }
  }
};
const tap = (b) => { ex.web_buttons(1 << b); render(60); ex.web_buttons(0); render(500); };
const turn = (role, n, ms = 40) => { for (let i = 0; i < Math.abs(n); i++) { ex.web_enc(role, Math.sign(n)); render(ms); } render(600); };
const during = (f) => { const n = said.length; f(); return said.slice(n); };

let s = during(() => render(2500));
check("power-on: the firmware's name and version, first", s.length >= 1 && /^FELUCCA TTS, VERSION \d+ POINT \d+/.test(s[0]), s);
for (let i = 0; i < 40 && said.length < 2; i++) render(250);       // (the name said, then the first screen)
s = said.slice(0, 2);
check("  then, once said: HOME and its four cards", s.length === 2 && /^HOME, \w+ .+, \w+ .+, \w+ .+, \w+ .+$/.test(s[1]), s);
check("  heard: the speech is in the audio", peak > 0.1, peak);
for (let i = 0; i < 20 && ex.web_tts_busy(); i++) render(500);   // (four cards and their values: a few seconds)
peak = 0;
render(1000);
check("  then quiet", peak === 0, peak);

s = during(() => tap(B.ENV));
check("ENV: its page, numbered, with its cards", s.length === 1 && /^ENV 1 OF 2, ATK /.test(s[0]), s);
s = during(() => turn(EN.K1, 3));
check("KNOB 1 turned: its name and value", s.length >= 1 && /^ATK [0-9.]+ ms$/.test(s.at(-1)), s);
s = during(() => turn(EN.K1, 2));
check("  again: the value only", s.length >= 1 && /^[0-9.]+ ms$/.test(s.at(-1)), s);
s = during(() => turn(EN.K2, -2));
check("KNOB 2: its name again", s.length >= 1 && /^DEC /.test(s.at(-1)), s);
s = during(() => turn(EN.K1, 40, 20));
check(`a fast turn (40 detents in 0.8 s): spoken ${s.length} times, not 40`, s.length >= 1 && s.length <= 4, s);

s = during(() => turn(EN.PRESETS, 1));
check("PRESETS: the track, its engine and sound", s.length === 1 && /^T1, \w+/.test(s[0]), s);

s = during(() => { ex.web_buttons(1 << B.HOME); render(900); ex.web_buttons(0); render(600); });
check("MENU (HOME held): the menu, its tab and row", s.length >= 1 && /^MENU, DISPLAY, COLOR /.test(s.at(-1)), s);
s = during(() => turn(EN.PRESETS, 1));
check("  PRESETS: the next row, named", s.length === 1 && /^STYLE /.test(s[0]), s);
s = during(() => turn(EN.K1, 1));
check("  KNOB 1: its new value", s.length === 1 && /^(LINE|FLAT)$/.test(s[0]), s);
turn(EN.K1, -1);
s = during(() => tap(B.HOME));
check("HOME closes it: HOME again", s.length === 1 && /^HOME, /.test(s[0]), s);

render(3000);
s = during(() => { ex.web_master(300); render(800); });
check("MASTER turned: VOLUME and its percent (as it settles)", s.length >= 1 && s.length <= 2 && s.at(-1) === "VOLUME 29 %", s);
s = during(() => turn(EN.SELECT, 2));
check("SELECT turned: the tempo", s.length >= 1 && /^BPM \d+$/.test(s.at(-1)), s);
s = during(() => tap(B.OCTUP));
check("OCT+: the octave", s.length === 1 && s[0] === "OCTAVE +1", s);
s = during(() => tap(B.OCTDN));
check("OCT-: the octave", s.length === 1 && s[0] === "OCTAVE 0", s);
s = during(() => tap(B.PLAY));
check("PLAY: playing", s.length === 1 && s[0] === "PLAYING", s);
s = during(() => tap(B.PLAY));
check("  again: stopped", s.length === 1 && s[0] === "STOPPED", s);
for (let i = 0; i < 3; i++) tap(B.OCTUP);
s = during(() => { tap(B.OCTUP); render(600); });
check("a button that changes nothing (OCT+ at +3): its name", s.length === 1 && s[0] === "OCT+", s);
for (let i = 0; i < 3; i++) tap(B.OCTDN);

const both = (1 << B.HOME) | (1 << B.SAVE);
const gesture = (f) => { ex.web_buttons(1 << B.HOME); render(80); ex.web_buttons(both); render(200); if (f) f();
                         ex.web_buttons(1 << B.SAVE); render(40); ex.web_buttons(0); render(700); };
s = during(() => gesture());
check("HOME + SAVE, let go: speech off", s.length === 1 && s[0] === "SPEECH OFF", s);
s = during(() => { tap(B.LFO); turn(EN.K1, 2); tap(B.HOME); });
check("  off: nothing said", s.length === 0, s);
s = during(() => { gesture(); render(800); });
check("HOME + SAVE again: speech on, then where it is (not the SAVE page, not the MENU)",
      s[0] === "SPEECH ON" && s.length <= 2 && !s.some((t) => /^(SAVE|MENU)/.test(t)), s);
s = during(() => gesture(() => { for (let i = 0; i < 2; i++) { ex.web_enc(EN.SELECT, 1); render(60); } render(300); }));
check("HOME + SAVE held, SELECT +2: the speed, and no switch, no tempo", s.length >= 1 && s.at(-1) === "SPEED 145" &&
      !s.some((t) => /BPM|SPEECH/.test(t)), s);
check("  the speed is the device's (web_tts_state)", ex.web_tts_state() === (1 | 145 << 8 | 100 << 20), ex.web_tts_state());
s = during(() => gesture(() => { for (let i = 0; i < 3; i++) { ex.web_enc(EN.ALGO, -1); render(60); } render(300); }));
check("HOME + SAVE held, ALGORITHM -3: the speech's volume, and no switch, no algorithm", s.length >= 1 &&
      s.at(-1) === "SPEECH VOLUME 70" && !s.some((t) => /SPEECH (ON|OFF)|ALG/.test(t)) && (ex.web_tts_state() >>> 20) === 70, s);
{ // MASTER turns the speech: the same words at full and at 30 % of the pot (its law: about 9 % of the level)
  const loud = (m) => { ex.web_master(m); render(600); ex.web_tts_repeat(); peak = 0; render(1500); const p = peak; while (ex.web_tts_busy()) render(250); return p; };
  const hi = loud(1023), lo = loud(300);
  check(`MASTER turns the speech too: peak ${hi.toFixed(3)} at full, ${lo.toFixed(3)} at 30 %`, hi > 0.05 && lo < hi * 0.2 && lo > 0, { hi, lo });
}
gesture(() => { for (let i = 0; i < 2; i++) { ex.web_enc(EN.SELECT, -1); render(60); } render(300); });
s = during(() => { ex.web_buttons(both); render(200); ex.web_enc(EN.SELECT, 1); render(60); ex.web_buttons(0); render(20);
                   ex.web_enc(EN.SELECT, 1); render(100); ex.web_enc(EN.ALGO, 1); render(300); });
check("HOME + SAVE let go mid-turn: the last clicks are dropped, no tempo, no track", s.at(-1) === "SPEED 135" &&
      !s.some((t) => /BPM|TRACK|SPEECH/.test(t)) && (ex.web_tts_state() >> 8 & 0xff) === 135, s);
s = during(() => { render(600); ex.web_enc(EN.SELECT, 1); render(300); ex.web_enc(EN.SELECT, -1); render(300); });
check("  still a moment: SELECT is the tempo again", s.some((t) => /^BPM \d+$/.test(t)), s);
gesture(() => { ex.web_enc(EN.SELECT, -1); render(300); });

render(3000);
ex.web_tts_on(0);
render(50);                                                       // (what was sounding fades out in a few ms)
peak = 0;
s = during(() => { tap(B.LFO); turn(EN.K1, 3); });
check("speech off: nothing said, nothing heard", s.length === 0 && peak < 0.05, { s, peak });
ex.web_tts_on(1);
s = during(() => render(800));
check("  back on: the screen again", s.length === 1 && /^LFO 1 OF \d/.test(s[0]), s);

{   // the FX layer's live effects: FX held, a white key's effect named as it starts, the knob macros
  ex.web_buttons(1 << B.FX);
  s = during(() => render(600));
  check("FX held: its layer and its macros", s.length >= 1 && /^\[FX\] HOLD/.test(s.at(-1)) && /FILTER/.test(s.at(-1)), s);
  s = during(() => { ex.web_keys(1 << 0); render(300); });
  check("  F3 with FX: its effect, at once", s.length === 1 && s[0] === "REPEAT 1/8", s);
  s = during(() => { ex.web_keys(0); render(500); });
  check("  let go: nothing (held, not latched)", s.length === 0, s);
  s = during(() => turn(EN.K1, 3));
  check("  KNOB 1 with FX: the FILTER macro", s.length >= 1 && /^FILTER /.test(s.at(-1)), s);
  turn(EN.K1, -3);
  ex.web_buttons(0);
  render(1500);
}

{   // the GLO layer's live controls: T1..T4 LEVEL by name, mutes (black keys), all on (C4), solo, FILL (E4)
  const key = (k, f) => { ex.web_keys(1 << k); render(150); if (f) f(); ex.web_keys(0); render(400); };
  ex.web_buttons(1 << B.GLO);
  s = during(() => render(600));
  check("GLO held: its layer, the four levels by track", s.length >= 1 && /^\[GLO\] SET, T1 LEVEL .+, T2 LEVEL .+, T3 LEVEL .+, T4 LEVEL /.test(s.at(-1)), s);
  s = during(() => key(1));
  check("  F#3: T1 muted", s.length === 1 && s[0] === "T1 MUTED", s);
  s = during(() => key(3));
  check("  G#3: T2 muted", s.length === 1 && s[0] === "T2 MUTED", s);
  s = during(() => key(7));
  check("  C4: all on", s.length === 1 && s[0] === "ALL TRACKS UNMUTED", s);
  s = during(() => key(0));
  check("  F3 held: T1 solo", s.length === 1 && s[0] === "SOLO T1", s);
  s = during(() => key(11));
  check("  E4 held: FILL", s.length === 1 && s[0] === "FILL", s);
  s = during(() => turn(EN.K2, -2));
  check("  KNOB 2: T2's level, named", s.length >= 1 && /^T2 LEVEL -?[0-9.]+ dB$/.test(s.at(-1)), s);
  turn(EN.K2, 2);
  ex.web_buttons(0);
  render(1500);
}

{   // saved (A11Y_SAVE): speech off at 145 %, kept with the settings, a power-on with the saved flash starts so
  gesture(() => { for (let i = 0; i < 2; i++) { ex.web_enc(EN.SELECT, 1); render(60); } render(300); });   // 145 %
  gesture();                                                      // off
  tap(B.ENV);                                                     // (the view left: the settings are written)
  render(1500);
  const kept = storeSectors(new Uint8Array(mem.buffer, ex.web_nor(), ex.web_nor_size()));
  const { instance: i2 } = await WebAssembly.instantiate(bytes, {});
  const e2 = i2.exports;
  e2._initialize();
  e2.web_nor_erase();
  restoreSectors(new Uint8Array(e2.memory.buffer, e2.web_nor(), e2.web_nor_size()), kept);
  e2.web_boot();
  let c2 = 0;
  for (let k = 0; k < 3000 * 44.1; k += 128) { e2.web_render(128); c2 = e2.web_tts_count(); }
  check("saved: a power-on after speech off at 145 %, volume 70 %, is silent, at both", c2 === 0 && e2.web_tts_state() === (0 | 145 << 8 | 70 << 20),
        { said: c2, state: e2.web_tts_state() });
  gesture();                                                      // (this one: back on, for the checks after)
}

{ // DST: FX's distortion (the dictionary), the MOD page's destination (shown DST, said DEST)
  const quiet = () => { for (let i = 0; i < 30 && ex.web_tts_busy(); i++) render(300); };
  render(1500); quiet();
  s = during(() => { tap(B.FX); quiet(); });
  check("FX page 1: DST (distortion), as shown", s.length >= 1 && /^FX 1 OF \d+, DST /.test(s.at(-1)), s);
  s = during(() => { for (let i = 0; i < 4; i++) { tap(B.LFO); quiet(); } });
  check("MOD page: DST said as DEST (destination)", s.length >= 1 && /^MOD \d+ OF \d+, SLOT .*, DEST /.test(s.at(-1)), s);
}

{ // the FM-1 Screen Reader (fm1-reader PROTOCOL.md): SysEx F0 7D 53 52 cmd .. F7, the device silent until a HELLO
  const frames = () => {                                          // the device's frames since the last clear
    const b = new Uint8Array(mem.buffer, ex.web_sr_out(), ex.web_sr_len()).slice(), out = [];
    for (let i = 0; i < b.length;) { const e = b.indexOf(0xF7, i); out.push(b.slice(i, e + 1)); i = e + 1; }
    ex.web_sr_clear();
    return out;
  };
  const says = () => frames().filter((f) => f[4] === 16).map((f) => ({ flags: f[5], text: String.fromCharCode(...f.slice(6, -1)) }));
  const send = (...bytes) => { new Uint8Array(mem.buffer, ex.web_sr_inbuf(), bytes.length).set(bytes); return ex.web_sr_in(bytes.length); };
  const hello = () => send(0x7D, 0x53, 0x52, 1, 1);
  const quiet = () => { for (let i = 0; i < 30 && ex.web_tts_busy(); i++) render(300); };
  render(1500); quiet(); ex.web_sr_clear();
  turn(EN.K1, 2);
  check("reader: nothing sent before a HELLO", ex.web_sr_len() === 0, ex.web_sr_len());
  check("reader: an editor's or the update's frame is not taken", send(0x00, 0x22, 0x24, 1) === 0);
  hello();
  let f = frames();
  const h = f.find((x) => x[4] === 1), parts = h ? String.fromCharCode(...h.slice(6, -1)).split("\0") : [];
  check("reader: HELLO answered: its name and version, and its words file's link",
        h && h[5] === 1 && /^Felucca-TTS v?\d/.test(parts[0]) && /^https:\/\/substatica\.github\.io\/Felucca-TTS\/words\/[0-9a-f]{10}\.json$/.test(parts[1]), parts);
  const id = (parts[1] || "").split("/").pop();
  check("  the words file is in web/words (published with the site)", fs.existsSync(`web/words/${id}`), id);
  render(400); hello();
  let s2 = says();
  check("  a new reader gets the whole screen first, cutting off (NOW)", s2.length >= 1 && /^[A-Z].* OF \d+, /.test(s2.at(-1).text) && s2.at(-1).flags & 1, s2);
  turn(EN.K2, 2); hello();
  s2 = says();
  check("reader: a knob turned: its name and value, as said here", s2.length >= 1 && s2.at(-1).text === said.at(-1) && s2.at(-1).flags & 1, { s2, said: said.at(-1) });
  send(0x7D, 0x53, 0x52, 3); render(300); hello();
  s2 = says();
  check("reader: WHERE: the whole screen again", s2.length >= 1 && / OF \d+, /.test(s2.at(-1).text), s2);
  ex.web_tts_on(0); render(300); quiet(); ex.web_sr_clear(); peak = 0; hello();
  turn(EN.K1, -2); hello();
  s2 = says();
  check("reader: the FM-1's own voice off: the reader still told", s2.length >= 1 && /^\S+ /.test(s2.at(-1).text), s2);
  render(1500);
  check("  and the FM-1 itself silent", peak === 0, peak);
  for (let i = 0; i < 4; i++) { render(1500); hello(); }           // (kept listening: a HELLO every 1.5 s)
  ex.web_sr_clear();
  render(5500);                                                   // (no HELLO for 5 s: the reader is gone)
  turn(EN.K1, 2);
  check("reader: not heard from for 5 s: nothing more sent", says().length === 0);
  hello(); render(400); hello(); ex.web_sr_clear();
  send(0x7D, 0x53, 0x52, 2);                                      // BYE
  turn(EN.K1, -2);
  check("reader: BYE: nothing more sent", says().length === 0);
  ex.web_tts_on(1); render(300); quiet();
}

console.log(fails ? `tts: ${fails} FAILED` : "tts: all ok");
process.exit(fails ? 1 : 0);
