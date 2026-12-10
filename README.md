# OCTASEQ

**For the Elektron Octatrack MKII, OS 1.40C only.** Not for the Digitakt or Digitone: those have DIGISEQ ([digitakt-digiseq](https://github.com/ClaidArremer/digitakt-digiseq), [digitone-digiseq](https://github.com/ClaidArremer/digitone-digiseq)).

OCTASEQ brings DIGISEQ's sequencer types (SNAKE, 185, EUCLID, TURING, GRIDS, SHADE) to the Octatrack, with MARBLES
from LIVESEQ, plus an arp and a scale keyboard for the audio tracks (FUNC + AMP), a trig probability on the AMP page
(PROB) and TEMP SAVE. It is a module for [octabam](https://github.com/sambanks/octabam), the community remixer for the Octatrack's OS. You build it
into an image from your own copy of OS 1.40C.

By Robbie (designed and tested on an Octatrack MKII). GPL-3.0.

> **Status: build 37** (10 Dec 2026), the build running on Robbie's Octatrack.

> **Also for the Octatrack, each in its own repo:** [DIGISLICE](https://github.com/ClaidArremer/octatrack-digislice) (a slice machine for sample chains), [MOCKTRON](https://github.com/ClaidArremer/octatrack-mocktron) (a master stage on the main outs), [MASHUP](https://github.com/ClaidArremer/octatrack-mashup) (beat-repeat and stutter on the main outs) and [SHAMPLE](https://github.com/ClaidArremer/octatrack-shample) (record the main outs to the card). Each builds on its own, or together in one image.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## Keys

| Keys | What happens |
|---|---|
| hold a **[TRACK]** key + **[SRC]** | opens OCTASEQ for that track. T6 + SRC opens track 6. With **[MIDI]** lit, it opens MIDI track 6 |
| **[NO]**, or **[TRACK]** + **[SRC]** again | closes OCTASEQ |
| **[SRC] [AMP] [LFO] [FX1] [FX2]** on their own | closes OCTASEQ and opens that page |
| a **[TRACK]** key | moves OCTASEQ to that track. Double-tap QUICK ASSIGN, FUNC + TRACK mute and the other track shortcuts stay stock |
| knobs A–F | OCTASEQ's settings on the page you're on. The track's own SRC knobs don't change while OCTASEQ is open, so nothing hidden moves |
| LEVEL | stock (track level) |
| **[LEFT]** / **[RIGHT]** | the pages. SETUP is always page 1; the type's pages follow it |
| hold **[SRC]**, then **[FUNC]** + **[REC]** | PRINT: keep the trigs, TYPE back to OFF (build 34; DIGISEQ's TRIG + FUNC + REC) |
| hold **[SRC]** + **[YES]** | randomise the page you're on, as DIGISEQ's randomise (TRIG + YES) |
| hold **[SRC]** + **[NO]** | undo the randomise (again: redo) |
| **[SRC]** tapped | closes OCTASEQ and opens the SRC page, when you let go (a combo while it's held keeps OCTASEQ open) |
| **[YES]** | shows how to print (PRINT: SRC+FUNC+REC) |
| **[FUNC]** + **[YES]** | a new roll: TURING's register, GRIDS' chaos, MARBLES' memory |
| **[TRIG 1–8]** | SNAKE: pick a cell; 185: pick a stage (and go to its page). SNAKE: the picked cell's key again turns its GATE on or off |

### MIDI tracks (build 33)

With **[MIDI]** lit, TRACK + SRC opens OCTASEQ on that MIDI track, with every type, and the same pages and keys. What it writes is the MIDI track's own trigs and locks:

- **Notes** are NOTE locks: the track's NOTE plus the type's semitones (NOTE, the cells, the stages, the line), back by octaves into 0-127. They follow the track's **KEY** (ARP SETUP, knob F: SCALES' 52 scales), counted from the notes as they sound.
- **VEL** (shown in place of VOL) and **AVEL** are velocity steps from the track's VEL: VEL -16 on a track at 100 plays 84; accents at AVEL (PART: the track's own).
- **185's HOLD** is a LEN lock the length of the stage (6 a step: a 4-pulse stage is 1/4); ONE and ALL keep the track's own LEN.
- **SHADE's slides** are a LEN of a step and a half, so the note runs into the next one: on a synth set to legato or portamento it glides.
- NOT2-NOT4 (chords), the CC pages and the arp are the track's own, untouched.

### What OCTASEQ keeps

The trigs and locks a type writes are the pattern's own: they save with the project like any others. **OCTASEQ's own settings save with the project too** (build 33; build 34 reads build 33's and adds MARBLES' settings at their defaults): each track's TYPE and knobs, SNAKE's cells, 185's stages, SHADE's line, and the trigs each track had before its type took it. They go in `octaseq.work` beside the project's banks whenever the Octatrack writes them (SYNC TO CARD, SAVE, changing project), `octaseq.strd` with a SAVE, and come back with the project: at power-up, LOAD, and RELOAD (from the last SAVE). A new project, or one saved before build 33, starts with every track at TYPE OFF. The ARP page's settings (FUNC + AMP) are still kept only while the Octatrack is on. TYPE OFF puts back the trigs the track had before the type took it, but only if the track still holds what OCTASEQ last wrote (build 32): after a project load, or your own edits to the track, it leaves the track as it is instead of putting back an older copy over it.

### EUCLID

Choose it on SETUP (knob A, TYPE). OCTASEQ then writes the Euclidean pattern straight into the track's trigs, so the Octatrack plays it and you hear every turn of a knob. TYPE back to OFF puts the track's own trigs and locks back. SRC + FUNC + REC prints: the trigs stay as they are and OCTASEQ lets go of the track.

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| EUCLID | STEPS (1–16) | HITS | ROT (rotate) | ACC (accented hits) | AROT (which hits are accented) | AVOL (accent volume) |
| SETUP | TYPE | NOTE (pitch of every hit) | ANOT (extra pitch on accents) | VOL (volume of unaccented hits) | CLOCK | |

### Live takes

While the Octatrack records live (hold **REC**, press **PLAY**), a type stops rewriting the whole pattern when you turn a knob. Instead it writes each step just before the playhead reaches it, with the knobs as they are at that moment. What has already played stays, so knob moves are recorded in time: turn FILL up over a 64-step pattern and the line builds across it. Steps the playhead hasn't reached yet keep what they had. When the recording stops (STOP, or REC off), **TYPE goes to OFF** on each track the take wrote, and the take stays in the trigs (toast: TAKE RECORDED). Changing TYPE during a take works too: the new type starts writing from the next step.

### SNAKE and 185

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| SNAKE: PATH | SHAPE | DIR | STEPS (1–8) | | RANGE | SHIFT |
| SNAKE: CELLS | CELL | NOTE | VOL | GATE | | |
| 185: ROUTE | DIR | STAGES (1–8) | SHIFT | | RANGE | |
| 185: STAGE | STAGE | PITCH | PULSES | MODE | DIV | VOL |

SNAKE walks eight cells along SHAPE's path (ROWS, SNAKE, COLS, ZIGZAG, DIAG, CORNER, HOP), one a clock step; a cell with its GATE off is a rest. 185 plays eight stages, each lasting PULSES clock steps: MODE ONE plays its first pulse, ALL every DIV-th pulse, OFF none. HOLD plays one note for the whole stage: its trig locks AMP HOLD to the stage's length in steps (PULSES x CLOCK), so the sound holds that long and releases as the stage ends (build 33; HOLD can't outlast the sample itself, so it suits sounds that loop or sustain). ONE and ALL play with the track's own AMP HOLD. RANGE sets how far a randomise spreads the notes. The trig keys pick the cell or stage while OCTASEQ is open (all 16 are OCTASEQ's then; [PAGE] too, so holding it doesn't turn the pattern page).

### SHADE

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| SHADE | STEPS (1–32) | FILL | SLIDE | ACCENT | OCTAVE | AVOL |
| STYLE | STYLE | VARY | | RANGE | SHIFT | NEW LINE (click F) |
| SHIFTER | 1ST | 2ND | 3RD | 4TH | STEPS (1–4) | EVERY (1X, 2X, 4X) |

An acid line, as SHADE on the Digitakt (inspired by Spektro Audio's ACDGEN). Every step keeps its own random values, and FILL, SLIDE, ACCENT and OCTAVE are thresholds on them, so turning one adds or takes away notes, slides, accents and octave jumps one at a time. STYLE shapes the motif (FLOOR, FIFTH, UP, DOWN, ARP, LEAD); VARY changes a few notes each time round; RANGE is in scale steps. A slide is the Octatrack's own slide trig, so the pitch glides into the next note. Accents play at AVOL. Click knob F on the STYLE page for a new line (SRC + NO undoes it; SRC + YES there gives a new style).

SHIFTER is ACDGEN's Pattern Shifter: a four-step sequence that transposes the whole line, −12 to +12 semitones a step, moving on each time the line comes round (EVERY: every time, every 2nd or every 4th time) over STEPS steps. OCTASEQ writes the line into the pattern's trigs, so the shifter only has room to move inside the pattern: a 16-step line in a 16-step pattern never comes round. Give it a longer pattern (32 or 64 steps) or a shorter line (SHADE's STEPS 4 or 8).

### KEY, KEYBOARD and ARP (FUNC + AMP)

**FUNC + AMP** on an audio track opens its **ARP** page (FUNC + AMP again: stock's AMP SETUP). NO closes it. The trig keys stay live underneath, so you can hold notes with the page open.

| Knob | Setting | What it does |
|---|---|---|
| A | MODE | (change it while the arp plays: it carries on; OFF lets go) OFF, UP, DOWN, UP-DN (ends not repeated), UP+DN (ends repeated), CONV, DIV, PINKY, THUMB, ORDER (as played), RAND, SHUF |
| B | SPEED | 1/16, 1/8, 3/16, 1/4, 1/2, 1/1 (in the track's steps) |
| C | RANGE | 1–4 octaves of the KEY (DIGISLICE on NOTE: banks of 16 slices) |
| D | REPEAT | each note 1–4 times |
| E | HOLD | ON: a latch. The notes keep playing after you let go; a key pressed with none held starts a new set |
| F | KEY | turn: OFF, C … B (the tonic). Push: SCALES' chooser, 52 scales in 9 families (UP / DOWN, RIGHT into a family, YES picks, NO closes) |

**KEY** is the track's own, kept in the Part (it saves and reloads with it, like stock's settings). MIDI tracks have the same KEY on ARP SETUP's knob F (SCALES).

**KEYBOARD.** In CHROMATIC on an audio track with a KEY, each trig key plays the next note of the scale, so no key is out of key (Elektron's keyboard fold). At OCTAVE 0, key 1 is the tonic an octave down; FUNC + LEFT / RIGHT steps OCTAVE (0–3). A note past PTCH's reach (±12 semitones) comes back by an octave. The tonic's keys light yellow, the other keys red, an arp's held keys green. KEY OFF plays as stock's CHROMATIC. Live recording (REC + PLAY) records the notes as stock does.

**OCTASEQ follows the KEY.** TURING, SNAKE, 185 and SHADE snap their notes to the track's KEY (no SCALE knobs of their own any more); turning the KEY rewrites them. KEY OFF: every semitone.

**ARP.** With MODE on, the keys you hold in CHROMATIC are arpeggiated while the sequencer runs, in place of the track's own trigs; let go and the track's trigs play again. Each arp note goes in at the sequencer's step builder as a trig with its PTCH lock (DIGISLICE on NOTE: STRT), so it lands exactly on the grid. Stopped, the keys play as ever (a HOLD set waits for PLAY). An arp note can't come faster than a step: for faster arps, set the pattern's scale per track (FUNC + PAGE) and give the track 2X or more. While the Octatrack records live (REC + PLAY), each arp note is written on its step; when the recording stops, MODE goes to OFF so the take plays. The arp's settings are kept while the Octatrack is on (not saved), as on the Digitakt.

### Notes and PTCH

OCTASEQ plays notes as PTCH locks, the same way the Octatrack's CHROMATIC keys and MIDI notes do: 5 PTCH steps a semitone, so about an octave either side of the track's own PTCH. A note further out comes back by an octave, so it stays in the scale. (Builds 5 to 8 wrote 1 PTCH step a semitone, a fifth of a semitone each: that's why melodies sounded narrow and out of tune.)

### TURING and GRIDS

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| TURING | STEPS (2–16) | CHANGE | FILL | RANGE | | V-SPAN |
| GRIDS | PART (BD SD HH) | X | Y | FILL | CHAOS | AVOL |
| SETUP (every type) | TYPE | NOTE | | VOL | CLOCK (1X–1/8) | |

VOL and AVOL are AMP VOL steps from the Part's VOL (0 = no lock, shown PART). NOTE and ANOT are semitones from PTCH, on STATIC, FLEX and PICKUP machines. The pattern repeats over the whole track length. V-SPAN (TURING; SPREAD until build 34) is how far velocities drop below VOL. Knobs turn as stock's (build 35): pushed while turned, big steps (8 at a time) on the wide ranges; FUNC + turn, straight to the end of the range (not TYPE).

### MARBLES (build 34)

Random notes and rhythm with a memory, as LIVESEQ's MARBLES (after Mutable Instruments Marbles). A loop of STEPS steps, each remembering the note and the rhythm it last played. Each time the loop comes round, every step plays its memory again with DEJAVU's chance, or draws something new into it.

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| MARBLES | STEPS (1–16) | DEJAVU | FILL | RANGE | N-BIAS | N-SPAN |
| SETUP | TYPE | NOTE | LOCK | VOL | CLOCK | SLIDE |

- **DEJAVU**: 100% a locked loop; 0% new every time round; in between, a loop that slowly changes. Turn it up when you hear one you like.
- **LOCK**: what DEJAVU keeps: NOTES, RHYTHM or BOTH. The other is new every time round.
- **FILL**: how many steps play. Each step keeps its own rhythm value, so turning FILL adds or takes away steps one at a time.
- **RANGE** (semitones above NOTE), **N-BIAS** (where the notes lean, low to high) and **N-SPAN** (how wide around N-BIAS they land: 0% always N-BIAS's note, 100% anywhere in RANGE); called BIAS and SPREAD in build 34. N- is for notes (V- for velocity, as TURING's V-SPAN). Notes follow the track's KEY. Turning them reshapes the same remembered melody. MARBLES leaves velocity alone: every note plays at SETUP's VOL.
- **SLIDE**: the chance a note glides on into the next (an Octatrack slide trig; a MIDI track's LEN of a step and a half).
- The memory comes from the track's own random seed, so it saves with the project. **[FUNC] + [YES]** rolls a new one; **SRC + YES** on the MARBLES page gives a new memory with a new N-BIAS and N-SPAN. As with TURING, the changes happen within the pattern: a 16-step pattern with STEPS 8 plays the loop twice (once as remembered, once DEJAVU'd), then the pattern repeats. A 64-step pattern gives DEJAVU room to wander.
- The bars under the knobs are the notes (a taller bar a higher note).

### CHANCE (AMP's F knob, build 34)

A track's trig probability, as the Digitakt's: **AMP page, knob F**, shown as **PROB** (CHNC in build 34) on any audio track, 0% to 100% (push + turn: 8 at a time; FUNC + turn: 0% or 100%; the dial shows CHANCE from build 35). It applies to every trig the track plays (its own trigs and OCTASEQ's alike), rolled again each time round. A trig with its own condition (1:4, FILL, a %, PRE ...) keeps that condition and isn't rolled. A skipped trig is skipped as a failed condition is: no note, no locks. Trigless locks are left alone.

- It saves and reloads with the Part (both copies, like the Part's other settings). A Part from before build 34 reads 100%.
- **While you hold a scene key (scene edit), F is XVOL** as on stock, so crossfader scenes work exactly as before. CHANCE itself isn't a scene or p-lock parameter: AMP's F slot is XVOL's, so a lock there would be a volume lock. Turning F with a trig held, or while recording live, does nothing. For one trig's own chance, use the Octatrack's % trig conditions.
- Audio tracks only (MIDI tracks have no AMP page).
- How: the page resolver's AMP descriptor (0x40031e88) is a clone of stock's with F drawn on the page; its handler moves CHANCE and leaves XVOL's byte as it was. The roll is at the step handler's condition test (0x4009d34e). The trig-held lock editor and the live recorder write no AMP F lock (0x40050e60, 0x40042158). CHANCE lives in NEIGHBOR's unused PLAYBACK column of the Part (the byte after KEY's).

On stock 1.40C, holding a track key and pressing SRC opens the SRC page and doesn't select the track. It isn't listed in the manual's key combinations, so OCTASEQ takes nothing away. FUNC + SRC and double-tap SRC (SRC SETUP) are untouched.

## TEMP SAVE (build 36)

A quick snapshot for performing, after modwerk's temp-save (OCTASEQ's own version; its source isn't public):

- **FUNC + YES**: keeps a copy of the active pattern and its whole Part (machines, pages, effects, scenes). TEMP SAVED.
- **FUNC + NO**: puts both back as they were at the last FUNC + YES, playing or not. RELOADED. On another pattern, bank or Part (or after a project load) it says NO TEMP SAVE and changes nothing.
- The copy is in memory only: gone at power-off, never written to the card, separate from the saved Part and the copy/paste clipboard (RELOAD PART and paste work as before).
- A restore marks the Part edited (it differs from its saved copy) and re-applies it to the sound at once, as RELOAD PART does.
- While OCTASEQ is open, FUNC + YES is still its new roll. FUNC + YES / NO no longer arm or disarm all the recorders (stock's ARM ALL / DISARM ALL); YES and NO alone still do. Sample lists, SRC SETUP, AED and dialogs keep their own FUNC + YES / NO.
- Emulator: a trig and AMP VOL 64 saved; a second trig and VOL 54 added; FUNC + NO: one trig and VOL 64 back, the same while playing; with nothing saved, NO TEMP SAVE.

## Build and install

You need an [octabam](https://github.com/sambanks/octabam) checkout set up as in its [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md),
with your own copy of OS 1.40C (made and tested with octabam at `ad1523f2`, 5 Dec 2026). It uses octabam's own SCALES and STORE modules.

```bash
scripts/install-into-octabam.sh /path/to/octabam     # copies the module, its patches and the remix in
cd /path/to/octabam
make image REMIX=octaseq-alone BUILD=1 VERSION=OCTASEQ1
```

This writes:
- `out/OCTATRACK_OCTASEQ1.bin`: copy it to the CF card root, then PROJECT > SYSTEM > OS UPGRADE.
- `out/OCTATRACK_OS1.40C_OCTASEQ1.syx`: the same image, for flashing over MIDI.

Raise BUILD each time you flash. `remixes/octaseq-alone` is the stock Octatrack with OCTASEQ added. To put it in a
remix of your own (with the others above, say), add `"OCTASEQ"` and what it needs to the remix's `modules`
(see octabam's [COMPOSING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/COMPOSING.md) and `remixes/octaseq-alone/remix.py`).

To go back to stock, flash Elektron's OS 1.40C.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## Credits

- The sequencer types are DIGISEQ's, with the inspirations credited there: MDD Snake, Make Noise René, ML-185 / RYK M-185, Music Thing Modular Turing Machine, Mutable Instruments Grids (Emilie Gillet), Spektro Audio ACDGEN; MARBLES is after Mutable Instruments Marbles, by way of LIVESEQ.
- Window, key-layer and close/evict handling follow [SEQ](https://github.com/sambanks/octabam/tree/main/modules/seq) by [ilia-murzinov](https://github.com/ilia-murzinov) (MIT), confirmed on MKII units.
- TEMP SAVE is OCTASEQ's own version of the idea in modwerk's temp-save (whose source isn't public).
- Scales from octabam's SCALES; settings saved through its STORE. Firmware addresses are from octabam's reverse-engineering notes (`docs/firmware/`).

## Licence

GPL-3.0, as DIGISEQ (its GRIDS type uses Mutable Instruments Grids' GPL-3 pattern data). See [LICENSE](LICENSE).
