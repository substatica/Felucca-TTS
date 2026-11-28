# Felucca-TTS manual

Felucca-TTS is an **unofficial fork** of [Felucca](https://github.com/hugelton/Felucca) for the M-VAVE FM-1. It
works exactly like Felucca, but the FM-1 also **speaks what is on its screen**. This manual covers only the speech
features. For everything else, see the
[Felucca manual](https://github.com/hugelton/Felucca/wiki/Home).

The voice is a small synthesiser built into the firmware. It sounds robotic, in the style of 1980s speech chips, and
speaks English. It plays through the FM-1's speaker and headphone output, and is not included in USB audio
recordings.

## Contents

- [Power-on](#power-on)
- [How speech behaves](#how-speech-behaves)
- [What is spoken](#what-is-spoken)
- [Live effects: the FX layer](#live-effects-the-fx-layer)
- [Mixing and performance: the GLO layer](#mixing-and-performance-the-glo-layer)
- [The speech gesture: on/off, speed, volume](#the-speech-gesture-onoff-speed-volume)
- [Settings that are remembered](#settings-that-are-remembered)
- [With a computer: the FM-1 Screen Reader](#with-a-computer-the-fm-1-screen-reader)
- [How words are pronounced](#how-words-are-pronounced)
- [Limitations](#limitations)
- [Trying it in the browser](#trying-it-in-the-browser)
- [For developers](#for-developers)

## Power-on

After the splash screen the FM-1 says its name and version, for example "Felucca TTS, version 1 point 8 point 3
TTS". Then it reads the first screen.

- Press any button to skip the announcement.
- If you switched speech off before powering down, the FM-1 starts silently.

## How speech behaves

- **Newer speech interrupts older speech.** If something changes while the FM-1 is talking, it stops and says the
  new thing. You never have to wait for a long announcement to finish.
- **Speech follows MASTER.** The MASTER knob turns the speech up and down along with the music. With MASTER all
  the way down, speech is silent too.
- **Speech has its own volume and speed** on top of that. See
  [The speech gesture](#the-speech-gesture-onoff-speed-volume).

## What is spoken

### Screens

When a screen has been showing for a moment, its name is spoken, followed by each of its four knob cards (the
control's name and value):

> "Envelope 1 of 2, attack 1.0 milliseconds, decay 54 milliseconds, sustain 16 percent, release 8.8 milliseconds"

- Screens with more than one page give the page number: "1 of 2".
- Paging quickly through several screens only speaks the one you stop on.
- Holding a layer button (FX, GLO, SCL, EDIT, REC, SEQ) speaks the layer: "FX hold", "GLO set" and so on, then its
  controls.

### Knobs

- **Turning KNOB 1 to 4** speaks the control's name and new value: "Attack 12 milliseconds".
- **While you keep turning the same knob**, only the value is spoken, at most about twice a second, and once more
  when you stop.
- **Turning a different knob** speaks its name again.

### Sounds and tracks

When the selected track or its sound changes, for example with PRESETS, the FM-1 says the track, the engine and the
sound: "Track 1, Analog, Sine Key".

### Other controls

| Control | Spoken |
| --- | --- |
| MASTER | "Volume 29 percent" |
| SELECT (tempo), GLO + SELECT, tap tempo | "BPM 121". A tempo set by external MIDI clock is not spoken. |
| OCT- / OCT+ | "Octave +1", "Octave 0" |
| PLAY | "Playing" / "Stopped" |
| REC | "Playing, record" / "Stopped, step record" |
| Any other button | If a button changes nothing else that is spoken, its own name is said just after you let go, so you know the press was received. For example: OCT+ at the highest octave says "Octave up". |

### The menu

- **Opening the menu** (hold HOME) speaks the tab and the selected row: "Menu, display, color grey".
- **PRESETS** moves between rows and speaks each row's name and value: "Style flat".
- **Changing a value** speaks the new value: "Line".
- **ALGORITHM** changes tab and speaks it.
- **About and Info** are announced when opened.

### Dialogs

Confirmation dialogs speak their question and detail, for example "Clear T1 sequence? Steps and automation".
**OCT+** answers yes, **OCT-** answers no.

### Naming a preset or project

The name screen says "Name", then the current name. As you move the cursor or change a character, the character at
the cursor is spoken: a letter or digit, or "space", "dash", "dot", "underscore", "slash", "hash", "plus". At the
end of the name it says "end".

### Messages

Short messages that appear in the screen's top bar are spoken, for example "Pattern cleared" or "MIDI learn on".

### Mutes

When a track is muted or unmuted, the FM-1 says so: "T2 muted", "T2 unmuted". This includes mutes changed by MIDI
or by loading a project. On the MIXER page the MUTE knob speaks its own value instead.

## Live effects: the FX layer

Hold **FX**. The FM-1 says "FX hold" and the four macro knobs.

- **White keys** start the live effects. Each effect's name is spoken the moment it starts: "Repeat eighth",
  "Reverse", "Tape stop", "Freeze", "Octave up", "Flanger", "Reverb throw" and so on.
- **The first four black keys** mute tracks 1 to 4 while held: "Mute T1".
- **Letting go of a key** is not spoken, so speech stays out of your way while you perform.
- **With MENU > FX LATCH ON**, effects stay on after you let go. Switching one off is spoken ("Tape stop off"),
  and FX + OCT- turning everything off lists what stopped.
- **KNOB 1 to 4** are the macros FILTER, CRUSH, THROW and DEPTH, spoken as you turn them.

## Mixing and performance: the GLO layer

Hold **GLO**. The FM-1 says "GLO set" and the four track levels: "T1 level -4.0 decibels, T2 level …". A muted
track says "muted" after its level.

| Control (with GLO held) | Does | Spoken |
| --- | --- | --- |
| KNOB 1 to 4 | Level of track 1 to 4 | "T2 level -6.0 decibels" |
| Black keys F#3, G#3, A#3, C#4 | Mute or unmute track 1 to 4 | "T1 muted" / "T1 unmuted" |
| White keys F3, G3, A3, B3 | Solo track 1 to 4 while held | "Solo T1" |
| C4 | Unmute all tracks | "All tracks unmuted" |
| D4 | MIDI LEARN on or off | "MIDI learn on" / "Learn done" |
| E4 | FILL while held | "Fill" |
| F4 | Tap tempo | The new BPM from the third tap on. The first two taps are silent so speech doesn't disturb your timing. |
| SELECT | Tempo | "BPM 121" |

The same track names are used for the level cards on the HOME page's LEVELS view (MENU > DISPLAY > HOME).

## The speech gesture: on/off, speed, volume

Hold **HOME and SAVE together**. While they are held, the FM-1 ignores them and the two knobs below, so this gesture
never opens the SAVE page or the menu, undoes anything, or changes the tempo or algorithm.

| While holding HOME + SAVE | Does | Spoken |
| --- | --- | --- |
| Let go without turning a knob | Speech off or on | "Speech off". Or "Speech on", then the current screen. |
| Turn **SELECT** | Speech speed, 50 to 300 percent in steps of 10. Default 125. | "Speed 135", at the new speed |
| Turn **ALGORITHM** | Speech volume, 10 to 150 percent of the MASTER level in steps of 10. Default 100. | "Speech volume 80", at the new volume |

- You can change speed and volume in the same hold.
- Letting go after turning a knob does not switch speech off.
- When speech is off, nothing is spoken except the gesture's own confirmations.
- Above 100 percent volume the speech gets louder than its normal peak level, so very loud settings may distort
  slightly.

## Settings that are remembered

Speech on/off, speed and volume are saved with the FM-1's other settings and stay the same after you power off and
on.

Like Felucca's menu settings, they are written to memory a little later: when you leave the current screen, or
after about 10 seconds. They are never written while the sequencer is playing, because writing briefly interrupts
the audio. If you power off within a few seconds of a change, the change may be lost.

## With a computer: the FM-1 Screen Reader

Felucca-TTS also works with the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/), a web page by
Charles Vestal that many FM-1 firmwares support. It speaks the same things with a clearer voice, or hands them to
your own screen reader (VoiceOver, NVDA, JAWS, TalkBack).

1. Connect the FM-1 to the computer by USB.
2. Open <https://charlesvestal.github.io/fm1-reader/> in Chrome or Edge and click **Connect**.

The page says the current screen, then everything the FM-1 says from then on.

- It works whether the FM-1's own speech is on or off. To hear only the computer, switch the FM-1's speech off
  (hold HOME + SAVE and let go).
- The page can ask for the whole screen again at any time.
- The FM-1 sends nothing over USB until the page connects, and stops a few seconds after the page closes.
- The FM-1's voice and the page use the same list of words, so they say the same things.

## How words are pronounced

The FM-1's screen uses short abbreviations. The voice says them as words:

- "ATK" is "attack", "DEC" is "decay", "REL" is "release", "RES" is "resonance", "DLY" is "delay", "REV" is
  "reverb", "ENV" is "envelope", "GLO" is "global", "SCL" is "scale", "FX" is "effects".
- Note values: "1/16" is "sixteenth", "1/8T" is "eighth triplet", "1/4D" is "dotted quarter".
- Units: "ms" is "milliseconds", "Hz" is "hertz", "dB" is "decibels", "ct" is "cents", "st" is "semitones".
- Signs: "+12" is "plus 12", "-3" is "minus 3", "0.4" is "zero point four".
- "T1" to "T4" are "track 1" to "track 4". "C#" is "C sharp". "--" is "none".
- Words with no vowels are spelled out: "LFO" is "L F O", "BPM" is "B P M".
- Your own preset and project names are read using English pronunciation rules. Unusual names may sound odd.
- The list of words is [firmware/words.tsv](firmware/words.tsv). The FM-1 Screen Reader page uses the same list.

## Limitations

- English only. The voice is intelligible but robotic.
- Words the dictionary doesn't know are read by pronunciation rules and may be mispronounced.
- Notes you play on the keys are not spoken.
- A few details only shown graphically (such as step patterns and the oscilloscope) are not described.

## Trying it in the browser

The [browser emulator](https://substatica.github.io/Felucca-TTS/webapp/try/) runs the same firmware, voice included. Under
the panel, the **Speech** section has:

- **Speak the screen:** speech on or off.
- **Say the screen again**.
- **Speed and volume:** the current values.
- **A transcript** of everything spoken. A checkbox also sends it to your own screen reader; it is off by default
  so you don't hear everything twice.

Shift-click a button on the drawn panel to keep it held, for example to try the HOME + SAVE gesture.

## For developers

The gesture buttons, knobs, ranges, boot announcement, saving and the FM-1 Screen Reader (`A11Y_READER`) are all
`#define` settings at the top of [firmware/src/a11y.c](firmware/src/a11y.c). The words both voices use are in
[firmware/words.tsv](firmware/words.tsv), in the FM-1 Screen Reader's format. That file also lists other button gestures that don't interfere with
the firmware. The speech engine itself, [firmware/tts/](firmware/tts/), is MIT-licensed and portable; see its
[README](firmware/tts/README.md).
