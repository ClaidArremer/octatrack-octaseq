# Changelog

OCTASEQ for the Elektron Octatrack MKII (OS 1.40C), built with octabam.

> Up to build 37 these entries cover the whole of Robbie's Octatrack build. From build 37, DIGISLICE, MOCKTRON,
> MASHUP and SHAMPLE have their own repos (linked in the README); JUMP, LOSTSPLASH, GESTALT and DECKS stay in
> Robbie's own build.

## 0.25, build 38 (9 Dec 2026)

- **DIGISLICE's SLCE dial uses its whole travel**: NOTE at the far left, the sample's last slice at the far right, whatever the slice count (before, the dial was drawn over 0–127, so a 32-slice chain's last slice sat at the top). The page hands the dial SLCE's step (0 to 2 × slices − 1); OCTASEQ's widget (`sl_slce_widget`) scales it over the active track's slices and hands stock's knob (0x400479b4) the result. Emulator, 16 slices: steps 4, 12 and 31 drew at an eighth, a third and the end.
- Images `OCTATRACK_OCTASEQ38` and `OCTASEQ 38.RMX`.

## 0.24, build 37 (9 Dec 2026)

- **P-locks work again.** Build 34's guard on the trig-held lock writer (so AMP's F, PROB, takes no lock) wrote every lock at the wrong place: 0x3b past the step instead of 0x59 (LOCK0), so a lock went into the previous step's locks, two settings along, or on a track's first step into its masks and settings (recorder, swing and slide trigs, length, scale). Builds 34, 35 and 36 have it; build 33 doesn't. Emulator: a trig-held AMP VOL turn now leaves T1's record byte for byte as build 30's (VOL lock 55); AMP F with a trig held still writes nothing.
- **DIGISLICE's MODE starts at FWD** (once), as asked; LOOP and PIPO follow. A DIGISLICE track from before (MODE's byte 0) now plays FWD.
- Images `OCTATRACK_OCTASEQ37` and `OCTASEQ 37.RMX`.

## 0.23, build 36 (9 Dec 2026)

- **TEMP SAVE**: FUNC + YES keeps a copy of the active pattern and its Part; FUNC + NO puts both back, playing or not (OCTASEQ's own version of modwerk's temp-save, whose source isn't public). Memory only; a project load forgets it. The restore writes the pattern as a paste does and the Part as stock's RELOAD PART does (both copies, re-applied to the engine), from the copy. OCTASEQ lets go of a track that no longer holds what it wrote. How: the FUNC layer's YES and NO handlers (ARM ALL, DISARM ALL: 0x4005e3d8, 0x4005e1fc). Emulator: save, change a trig and AMP VOL, FUNC + NO: both back (stopped and playing); NO TEMP SAVE with nothing kept.
- **DIGISLICE's MODE** on SRC knob F: LOOP (the default, as before), FWD (once), PIPO (ping-pong). In RTIM's byte, so it locks per step; the renderer sets the voice's LOOP from it each frame; SETUP's LOOP is hidden. Emulator (a 1 s tone): LOOP played on, FWD stopped, PIPO played on and differed from LOOP. REV and REV LOOP are not in yet: a backwards RATE at a trig plays nothing (the voice starts at the slice's beginning), so reverse needs the voice started at the slice's end.
- Images `OCTATRACK_OCTASEQ36` and `OCTASEQ 36.RMX`.

## 0.22, build 35 (9 Dec 2026)

- **CHANCE is PROB** on the AMP page (it read CHNC), as on the Digitakt.
- **CHANCE's dial** follows CHANCE (build 34's stayed at the left: it was drawn from XVOL's byte). Its widget is OCTASEQ's, handing stock's knob CHANCE as 0–127; with a scene key held it is XVOL's as before. Emulator: CHANCE 75% drew the dial at three quarters.
- **Knobs turn as stock's.** Pushed while turned, a knob moves 8 at a time on the wide ranges; FUNC + turn goes straight to the end of the range (TYPE excepted). Measured on stock first (AMP VOL: a push-turn of one detent moved it 7, FUNC + one detent took it to 0). Was: FUNC + turn moved in fours. CHANCE does the same (8 at a time; FUNC: 0% or 100%). Emulator: MARBLES' DEJAVU pushed and turned one detent down, 50% to 42%; FUNC + FILL one detent down, 0%.
- **Names:** TURING's velocity SPREAD is **V-SPAN**; MARBLES' BIAS and SPREAD are **N-BIAS** and **N-SPAN** (V- velocity, N- notes). Settings are unchanged.
- DIGISLICE's play modes wait for build 36: they need checking against real audio first.
- Images `OCTATRACK_OCTASEQ35` and `OCTASEQ 35.RMX`.

## 0.21, build 34 (9 Dec 2026)

- **MARBLES**, a new OCTASEQ type from LIVESEQ (after Mutable Instruments Marbles): random notes and rhythm with a memory. A loop of STEPS (1–16) steps, each keeping a note value and a rhythm value; each time round a step plays its memory again with **DEJAVU**'s chance, or draws something new (100% a locked loop, 0% new every time). **LOCK** (SETUP, C): what DEJAVU keeps, NOTES, RHYTHM or BOTH. **FILL**: how many steps play, one at a time. **RANGE**, **BIAS** and **SPREAD**: where the notes land above NOTE, in the track's KEY. **SLIDE** (SETUP, F): the chance of a slide into the next note. The memory comes from the track's seed (FUNC + YES for a new one), so it saves with the project. Audio and MIDI tracks. Emulator: the MARBLES and SETUP pages draw as in the README; FILL 75% played 5 of the first 8 steps, as the seed's values say; DEJAVU 60% saved, reloaded at power-up.
- **CHANCE** on AMP's F knob: a track's trig probability, as the Digitakt's. Every trig the track plays (its own and OCTASEQ's) is rolled each time round; a trig with its own condition keeps it; a skipped trig is skipped as a failed condition (no note, no locks). Saved in the Part; a Part from before reads 100%. With a scene key held F is XVOL, as stock (scene locks byte for byte as stock's). CHANCE takes no p-lock: the slot's locks are XVOL's, so a trig-held turn and a live recording write none. Emulator: 16 trigs on T1 over 8 bars: 128 played at 100%, 58 at 50%, none at 0%; the AMP page shows CHNC (75% after a turn of -25), XVOL with SCENE A held, CHNC again after; XVOL's own byte unchanged by every CHANCE turn; no lock with a trig held or while recording live (build 33 wrote none either: XVOL is hidden there).
- **OCTASEQ's combos are on [SRC]**, as DIGISEQ's on TRIG: hold **SRC + YES** to randomise the page, **SRC + NO** to undo, and hold **SRC, then FUNC + REC** to print. **YES** alone shows how to print, so nothing prints by accident; **FUNC + YES** is a new roll as before. A tap of SRC still closes OCTASEQ and opens the SRC page, when you let go. While SRC is held, stock's page copy (SRC + REC) and the FUNC menus are off. Emulator: SRC + YES randomised MARBLES and OCTASEQ stayed open; SRC + FUNC + REC printed; a tap opened the SRC page.
- **SLICER is DIGISLICE.** Only the name shown changes: tracks set to SLICER before are DIGISLICE tracks, settings and all. Emulator: DIGISLICE on the machine list's row 6, MACHINE:DIGISLICE and SRC>DIGISLICE in full.
- `octaseq.work` is version 2 (MARBLES' settings). Build 33's (version 1) is read and moved on: emulator, EUCLID with STEPS 12 saved by build 33 opened in build 34 as EUCLID, STEPS 12.
- The main outputs are sample for sample build 33's (the kick on T1, a bar).
- The repo rebuilds it: a fresh octabam checkout (ad1523f2) with `scripts/install-into-octabam.sh` gives build 34's images byte for byte; octabam's own checks pass (16 module gates).
- Images `OCTATRACK_OCTASEQ34` and `OCTASEQ 34.RMX`.

## 0.20, build 33 (8 Dec 2026)

- **OCTASEQ's settings save with the project.** Each track's TYPE and knobs, SNAKE's cells, 185's stages, SHADE's line, and the trigs each track had before its type took it (so TYPE OFF still puts them back after a power-off) go in `octaseq.work` beside the banks whenever the Octatrack writes them, `octaseq.strd` with a SAVE, and come back at power-up, LOAD and RELOAD. A new project, or one from before build 33, starts at TYPE OFF. How: a STORE client (`patches/store-octaseq.patch` adds OCTASEQ to octabam's STORE clients; the handlers are in `octaseq.s`), a 16-byte header ('OSEQ', version 1, length, CRC-32) and 41,920 bytes (the audio and the MIDI tracks). Emulator: EUCLID set on T1 with STEPS 12, SYNC TO CARD: `octaseq.work` written (CRC good); a fresh boot from that card opened T1 on EUCLID, STEPS 12; TYPE OFF there put T1's empty track back; a card without the file opened at TYPE OFF; SAVE wrote `octaseq.strd`; STEPS turned to 8 and then RELOAD brought back 12.
- **OCTASEQ on the MIDI tracks.** With MIDI lit, TRACK + SRC opens OCTASEQ on that MIDI track (it said COMING SOON): every type, page and key. It writes the MIDI track's record (pattern + 0x48d0 + 0x8b0 t: trigs at +0, trigless at +0x10, locks at +0x30): NOTE locks the note (the track's NOTE + the type's semitones, by octaves into 0-127), VEL the velocity (the track's VEL + VEL steps; the page says VEL and AVEL), LEN 185's HOLD (6 a step) and SHADE's slides (9, a step and a half: a legato synth glides). Notes follow the MIDI track's KEY (SCALES' `sc_track`), snapped as they sound. TYPE OFF puts the MIDI track's own record back. Emulator: EUCLID on M1 wrote its hits with VEL 84 (100 - 16) and none on the accents; 185 wrote NOTE 48, 55, 60, 60, 58, 51 (the default stages from C3) and LEN 24 on the 4-pulse HOLD stage; TURING with KEY C major kept to C D F A B, with KEY OFF it didn't; SHADE's slides got LEN 9; EUCLID then OFF left M1 as it was.
- **185's HOLD holds.** A HOLD stage's trig locks AMP HOLD to the stage's length (PULSES x CLOCK steps; AMP HOLD's own scale, `0x400d18d0`), so one note lasts the whole stage. Other steps keep the track's own AMP HOLD locks. Emulator: the default stages put AMP HOLD 4.0 (raw 46) on the 4-pulse HOLD stage's trig and nothing on the others.
- **SHAMPLE is exact to the sample.** The take runs three 16-sample blocks past its last bar, and STEM REC cuts the file to the bars' length, worked out from the tempo each bar started at (`stems_shp_len`, `patches/stems-shample.patch`). Emulator: 4 bars from PLAY at 120: 352,800 samples (build 32: 352,784); 3 bars from mid-song: 264,600; 4 bars at 123: 344,195 (4 x 86,048.78); the `.ot` files say 4.00 and 3.00 bars.
- The repo rebuilds it: a fresh octabam checkout (ad1523f2) with `scripts/install-into-octabam.sh` gives build 33's images byte for byte; octabam's own checks pass (21 module gates). An older tree is brought up to date by the same script (STEM REC's patch is redone on a stock `stems.s`).
- OCTA-303's try-out remix (`OCTASEQ303`) is gone, as Robbie asked: fun, but a distraction. `remixes/octaseq303` leaves the repo; OCTASEQ's 303 note handling stays, dormant without OCTA303.
- Images `OCTATRACK_OCTASEQ33` and `OCTASEQ 33.RMX`.

## 0.18, build 32 (8 Dec 2026)

A check of everything so far, on the new octabam base (build 31's), before it goes on the unit.

- **OCTASEQ, a safeguard:** TYPE OFF puts back the trigs a track had before its type took it, but OCTASEQ's settings outlast a project load. So after loading another project, TYPE OFF on a track still set to a type (same bank and pattern) could have written the first project's trigs over the new project's. It now puts its copy back only if the track still holds exactly what OCTASEQ last wrote; otherwise it lets go and leaves the track as it is. Emulator: EUCLID on, then OFF: the track back byte for byte; EUCLID on, the track changed from outside, then OFF: the track left as it was.
- **The effect lists, corrected in the README:** build 25's clear-out took PHASER, FLANGER, EQUALIZER, DJ EQUALIZER, SPATIALIZER, COMPRESSOR and the plate and spring reverbs off **FX2's** list only. FX1's list has been stock's since build 19, and those effects all work there (emulator: EQUALIZER, PHASER and SPATIALIZER on FX1 sound exactly as on stock 1.40C). Nothing changes in the build; FX1 can be trimmed when TRIFECTA needs the room.
- Checked against build 30 in the emulator: the same screens, pixel for pixel, for the home screen, OCTASEQ (SETUP, EUCLID, MIDI), MOCKTRON, the trig modes, SRC SETUP and the machine list (SLICER on row 6), FX1 SETUP, ARP, the KEY chooser, STEM REC's page and the main menu; the main outputs sample for sample over a bar of the kick; a SHAMPLE take from PLAY to bar 5: the same 4-bar file as build 30; MASHUP's 1/8 repeat. `OCTASEQ303`: OCTA-303 on row 6 with its SETUP knobs, dEVILish on FX1 and FX2.
- The repo rebuilds it: a fresh octabam checkout (ad1523f2) with `scripts/install-into-octabam.sh` gives build 32's three images byte for byte. octabam's own checks pass on both remixes.
- Docs: the README's OCTASEQ keys (knobs A–F set OCTASEQ's settings), a note on what OCTASEQ keeps over a power-off, DECKS and GESTALT marked parked / retired, MASHUP's module notes brought up to builds 29 and 30.
- Images `OCTATRACK_OCTASEQ32`, `OCTASEQ 32.RMX` and `OCTASEQ303 32.RMX`.

## 0.18, build 31 (8 Dec 2026)

- OCTASEQ moves onto the latest octabam (origin/main ad1523f2, 5 Dec 2026, 240 commits on from the base of builds 19 to 30). The machine-list patch (`patches/machines-chooser-pick.patch`) is redone against octabam's new MACHINES; the other patches apply as they were.
- **OCTA-303 to try: `OCTASEQ303 31.RMX`.** MaMarko's OCTA-303 (a circuit-modelled TB-303 voice, on the machine list as OCTA-303) with dEVILish (his Devil Fish mods, an effect for FX1 / FX2), in a second remix that is OCTASEQ with OCTA-303 in SLICER's place. The two can't share an image yet: in the new octabam SLICER is on the shared machine list (MACHINES) and OCTA-303 still adds its row its own way, at the same firmware sites. Boot it from BRAIN > REMIXES; boot `OCTASEQ 31.RMX` to go back.
- On an OCTA-303 track OCTASEQ plays notes in the 303's own units (TUNE is one a semitone, C1 to C5): the CHROMATIC keys (through the track's KEY), the arp and the sequencer types. OCTASEQ takes the CHROMATIC key site over from OCTA-303 when both are in (an Override).
- Emulator: a TB-303 track (signed T1) plays a 303 note where the kick sample played; the CHROMATIC keys give TUNE 64 (key 13), 71 (key 20) and 52 (key 1) on it and stock PTCH on a FLEX track; MASHUP's 1/8 repeat on build 31 as on build 30.
- Images `OCTATRACK_OCTASEQ31`, `OCTASEQ 31.RMX` and `OCTASEQ303 31.RMX`.

## 0.17, build 30 (6 Dec 2026)

- MASHUP on USB audio, again: build 29 wrote MAIN as it sounds back into the read-back, but on Robbie's unit USB (MAIN on, all else off) still carried the live mix. The likeliest cause: on the hardware the frame's eDMA ch6 lands in the read-back after STEM REC's hook (where MASHUP runs) and before USB reads it, which the emulator models the other way round. USB now reads MASHUP's own copy, `mu_out` (MAIN as the outputs have it, CUE as is), written each frame, whenever ch6 lands (`patches/usb-mashup-out.patch`). STEM REC / SHAMPLE read in the same hook after MASHUP, so they hear it either way; the track recorders (SRC3 MAIN) read the read-back itself, so on the unit they may still hear the live mix.
- Image `OCTATRACK_OCTASEQ30`.

## 0.17, build 29 (6 Dec 2026)

- MASHUP is heard on USB audio, in STEM REC / SHAMPLE takes and by the track recorders (SRC3 MAIN). The ColdFire keeps the last four blocks it sent and, each frame, writes MAIN back into its read-back as the outputs have it (live + g (in - live), the block of two frames before, g ramped as core 0 ramps it), after taking the live samples for its ring. MASHUP now runs from STEM REC's frame hook (after SHAMPLE's), before the recorders (frame_isr) and USB (audio_frame_shim) read MAIN; the frame transfer's state 7 only sends the block (`patches/stems-mashup.patch`, `patches/usb-mashup.patch`).
- Emulator: a test build wrote the rewritten MAIN to a side buffer; over a 1/8 repeat it matched the DSP's own output sample for sample (worst 1 LSB of 16 bits, no offset).
- Image `OCTATRACK_OCTASEQ29`.

## 0.17, build 28 (6 Dec 2026)

- MASHUP gets the Digitakt 0.8's modes, laid out as Robbie asked: key 4 **SCRAMBLE MIX** (random 16ths and 8ths, a third backwards), key 5 **ACCEL** (each pass 0.84 of the last, down to 5 ms; alone, from a 1/4), key 6 **DECEL** (each pass 1.19 of the last, up to 4x, ending where the slice ends), 5 + 6 **BOUNCE**. HALF-TIME moves to key 15 (where REV was) and is also the half-speed modifier; REV goes, and FLUX takes its combinations (a repeat backwards, TAPE START with BACKSPIN). PITCH UP / DOWN and WARBLE go, as on the Digitakt 0.8.
- The panel names what the held keys play, and when nothing plays (yet) the held keys' own names.
- The trig LEDs by family: scrambles green, ACCEL / DECEL / ROLL / BACKSPIN yellow, lengths red (brighter as they get shorter), HALF-TIME and FLUX yellow.
- Emulator (the kick at 120 BPM): 1/8 + ACCEL passes 11,024, 9,258, 7,775 samples (x 0.84); DECEL 13,134, 15,647, 18,641 (x 1.19); BOUNCE as ACCEL; 1/8 + FLUX the kick backwards every 11,024; SCRAMBLE MIX picked the slices with the kick; the panel read `1/4 BOUNCE REV` for ACCEL + DECEL + FLUX.
- Image `OCTATRACK_OCTASEQ28`.

## 0.16, build 27 (6 Dec 2026)

- MASHUP: no more ringing on the left. Build 26 blended MASHUP's sound into the main outputs after the recorders' pack (P:$2ee), too late in the frame for the first left sample of each 16, which went out live: a buzz at the frame rate (2,756 Hz and its harmonics) on the left only (Robbie's recording: those harmonics in L, not R, while MASHUP played). Now each sample is blended as MOCKTRON writes it (P:$2d5, inside its loop), and the live samples go back into the block's place; MOCKTRON's second hook packs them again over stock's MAIN pack (`jsr $55a`), so the ring, the recorders, SHAMPLE and USB still get the live mix.
- Emulator: the 1/8 repeat lands 11,024 samples after the kick on both outputs, identical L and R, and the ring holds only the live kicks. MOCKTRON's own test still matches with MASHUP idle (worst -74 dB).
- Image `OCTATRACK_OCTASEQ27`.

## 0.16, build 26 (6 Dec 2026)

- MASHUP, the Digitakt's performance repeats and effects, as a trig mode in DELAY CONTROL's place (FUNC + UP / DOWN). Top row: SCRAMBLE, SCRAMBLE 1/8, SCRAMBLE + REV, HALF-TIME, PITCH UP, PITCH DOWN, ROLL, BACKSPIN. Bottom row: 1/2, 1/4, 1/8, 1/16, 1/32 and 1/8T repeats, REV, FLUX. The Digitakt's combinations. Quantised to the 16ths as they sound (the master step leads its sound by 952 samples, measured); stopped, at once.
- How: the ColdFire keeps 11.9 s of the live main mix (MAIN's read-back, after MOCKTRON) in a 2 MiB ring and renders MASHUP's block every frame; the frame transfer's state 7 sends it to core 0 (`patches/usb-mashup.patch`, the USB module's IN-off path), and MOCKTRON's second DSP hook (P:$2ee, after the recorders' pack) blends it into the main outputs only. The CUE bus, the recorders, SHAMPLE and USB keep the live mix.
- The trig mode panel shows what the held keys play and the sixteen keys; the trig LEDs light the effects green, the lengths red, REV and FLUX both.
- Emulator: a 1/8 repeat landed exactly 11,024 samples after the original kick, the ring stayed live, and PITCH, HALF-TIME, SCRAMBLE, BACKSPIN, FLUX and REV behaved; the panel read `SCRAMBLE 1/8` with keys 1, 5 and 11 held.
- Image `OCTATRACK_OCTASEQ26`.

## 0.15, build 25 (5 Dec 2026)

- The clear-out: PHASER, FLANGER, EQUALIZER, DJ EQUALIZER, SPATIALIZER, COMPRESSOR and PLATE REVERB come off the effect choosers (SPRING REVERB went in build 20), making DSP code room for MASHUP and TRIFECTA. Left: FILTER, CHORUS, COMB FILTER, LO-FI, DELAY, DARK REVERB (CHORUS, DELAY and DARK REVERB until TRIFECTA replaces them). A Part that used a removed effect plays NONE there.
- SLICER: a track keeps slicing. The engine plays from the live copy of SETUP's SLIC, which could be left OFF while the Part said ON, so the track played from the sample's start until SLIC was turned off and on. SLICER now holds it ON (Part, its battery-backed copy and the live byte, `0x80000831 + 72t`; the parked attempt wrote `+0x24`, the wrong byte). Emulator: the live byte and the Part's SLIC poked OFF on a SLICER track came back ON; a FLEX track's were left alone.
- SLICER: a track made SLICER starts with AMP HOLD at its minimum (MACHINES calls the client's `mc_first_signed` on a first signing; `patches/machines-chooser-pick.patch`).
- Image `OCTATRACK_OCTASEQ25`.

## 0.14, build 24 (5 Dec 2026)

- MOCKTRON's page, layout "C" (Robbie's pick): MOCKTRON on the left and MASTER STAGE on the right, with even margins. Six small dials, each with a screen under it: its name (CUT, LOW, HIGH, DRIVE, GAIN, CEILING) and a bar of its value (LOW, HIGH and GAIN's from a centre mark). A knob turned shows its value in its screen for about 1.2 s (46HZ, +4.0, -1.0, OFF). CEILING's screen lights (inverted) while SAFETY catches peaks. On the right, an OUT VU meter (needle clipped to its window, pivot below it) over an EQ screen drawing LO CUT + LOW + HIGH from 20 Hz to 20 kHz (1.5 dB a pixel). The readout under the meter goes. SAFE is now called CEILING.
- How: the curve tables come back to `mk_tables.h` (`mk_lc_crv`, `mk_lo_crv`, `mk_hi_crv`, half-dB at 64 points); a 3x5 font with a 1-pixel I. No DSP change.
- Emulator: the page with values poked in (LOW +4.0 shown, CEILING lit, the EQ curve following LOW -4.8 and HIGH +7.2).
- Image `OCTATRACK_OCTASEQ24`.

## 0.14, build 23 (5 Dec 2026)

- SLICER: SLCE runs NOTE, then 1 to the sample's slice count (a 32-slice chain stops at 32), or to 64 when the sample has no slices. The count is the Flex slot's (its record at `0x100b14f0 + 1096 slot`, +1092, the .ot's own field; the track's slot at Part + `0x2cb + 5t`); SLICER's page sets SLCE's range on every resolve.
- SLICER: SRC SETUP keeps LOOP alone. RATE (timestretch's rate mode), TSTR and TSNS are hidden: slices play whole, and SLICER starts with timestretch OFF. The SRC page's RATE stays (tape speed; negative plays the slice backwards).
- MOCKTRON: the VU needle stays inside its window (drawn from 14 to 20 pixels out from the pivot, clipped to the window).
- Emulator: with 32 slices poked into the slot SLCE stopped at 32, with none at 64; SRC SETUP shows LOOP alone; MOCKTRON's needle inside its window, SAFE lit while SAFETY caught a +12 dB kick at -6 dB.
- Image `OCTATRACK_OCTASEQ23`.

## 0.14, build 22 (5 Dec 2026)

- MOCKTRON fix: LO CUT from 20 Hz to about 85 Hz silenced the unit (neither emulator did). Exactly there the filter's coefficient fell below 2^-7; it is now sent 32 times larger and the DSP divides the difference it scales by 32 first, so it never goes below 2^-7. Still checked against the float reference (-84 to -129 dB) and on the port with LO CUT switched in during a take.
- MOCKTRON's new look (Robbie's pick, "C"): a 1U unit with a double frame and screws, six small dials laid out as the knobs (a circle and a pointer each; the dB knobs point up at 0 dB), a VU meter on MAIN (-30 to +3 dBFS, quick up and slow down), and a readout of the last knob turned with its full name (CEILING to start). SAFE's label lights (inverted) while SAFETY is catching peaks. The EQ curve and its tables go.
- Fix: the page's line drawing could miss its end point and run on (it tested a changed error term); it now takes both steps from one error value, and is bounded.
- Image `OCTATRACK_OCTASEQ22`.

## 0.14, build 21 (5 Dec 2026)

- MOCKTRON fix: LO CUT sent the level out of control on the unit (not in either emulator). The filters are rebuilt from one-pole low-passes (s += k (x - s), k between 0 and 1, the state kept to 48 bits), which are stable whatever their settings: LO CUT is two one-pole high-passes (12 dB/oct, -3 dB at the shown frequency), LOW and HIGH are first-order shelves at 100 Hz and 8 kHz. Each message now carries a checksum and the DSP drops any that doesn't add up. 476 words (was 574).
- MOCKTRON fix: the EQ curve left lines at the screen's edges (the window's clear leaves its edge columns); the page now clears the whole plane.
- Checked on the dsp56300 emulator against the float reference (-74 to -129 dB across 16 settings, LO CUT 20 Hz with LOW -12 among them) and on the port with LO CUT switched in and moved during a take.
- Image `OCTATRACK_OCTASEQ21`.

## 0.14, build 20 (5 Dec 2026)

- MOCKTRON: a master stage on MAIN, after the DOCtron IMC without its compressor. [MIX] opens the stock MIXER, [MIX] again MOCKTRON, again closed. A LO CUT (12 dB/oct, OFF or 20-300 Hz), B LOW (shelf at 100 Hz, +-12 dB), C HIGH (shelf at 8 kHz, +-12 dB), D DRIVE (transformer-style, level-matched, OFF or 1-127), E GAIN (+-12 dB), F SAFETY (soft clipper, OFF or a -12.0..0.0 dB ceiling, -1.0 to start, with a light). An EQ curve along the bottom; detents at 0 dB on B, C and E; press + turn big steps, FUNC + turn snaps, FUNC + press resets. Settings in battery-backed RAM (GESTALT's 16 bytes).
- How: GESTALT's two hooks (payload A P:$2d5, P:$2ee) and two ColdFire detours (the frame builder `0x4000d2e6`, the MIXER toggle `0x4007d468`). 574 words of DSP code: three direct-form-I biquads with fraction saving, a cubic saturator with a DC blocker, the gain and a quadratic-knee clipper, at 12 dB of internal headroom; coefficients come from the ColdFire's tables, 24-bit, one filter a frame. Checked against a float reference on the dsp56300 emulator (-74 to -129 dB error) and on the port: GAIN -6 dB took a take's peak down exactly 6.00 dB; GAIN +12 into SAFETY -6 dB peaked at -6.11 dBFS.
- SPRING REV leaves the remix to make room (MOCKTRON takes its words).
- Image `OCTATRACK_OCTASEQ20`.

## 0.13, build 19 (5 Dec 2026)

- SHAMPLE: FUNC + REC3 records the main output to the card from the next bar's downbeat; FUNC + REC3 again stops it at the next bar's downbeat (pressed while armed, it cancels). Stopped, it arms and starts with PLAY. Files: `<set>/AUDIO/SHAMPLE/SHAMPLE YYMMDD-HHMM.wav` (24-bit stereo, -2, -3 ... for more takes in a minute) with an `.ot` carrying the tempo. Stock's FUNC + REC3 (the recordings quick menu) gives way.
- How: two detours on the panel's key dispatch (press `0x4003191c`, release `0x400317ec`) take REC3 (code `0x36`) while FUNC is held (stock routes FUNC + REC3 to `0x4003105c`, the recordings menu). The take is octabam's STEM REC, set to MAIN alone at 24 bits and held ARMED until the bar; `octabam/patches/stems-shample.patch` gives STEM REC a weak per-frame call (`shp_frame`), the hold, SHAMPLE's pool and file name. Bar edges are the master step `0x800065b4` reaching a multiple of 16, acted on 59 frames later (2 after PLAY's first step): the step leads the sound by 952 samples, measured with a kick on step 1 under the port. Takes measured exactly 3 and 4 bars at 120, the downbeat 24 samples (mid-song) and 32 samples (from PLAY) in.
- STEM REC and MEMORY join the remix (UP + REC: STEM REC's page). DECKS, GESTALT, LOAD METER and XF CURVE leave it; the stock effects are back as in build 17, with PLATE REV and SPRING REV.
- Image `OCTATRACK_OCTASEQ19`.

## 0.12, build 18 (30 Nov 2026)

- DECKS, stage 1 (the mixer): PROJECT > CONTROL > AUDIO > TRACK 8 gets a third row, DECKS. Deck A = T1 + T3 + T5, deck B = T2 + T4 + T6, each through a three-band isolator (Linkwitz-Riley at 250 Hz and 2.5 kHz; KILL, -36 to +6 dB) and a soft clipper; T7 and T8 are the decks' channels (level, mute, cue before the crossfader); the crossfader blends them on MAIN with a constant-power curve through XF CURVE. SRC on T7 or T8 opens the deck's HF MF LF page (a knob's push kills its band). Saved in the project as MASTER_TRACK=2.
- How: the frame builder sets the MASTER TRACK bit while DECKS is on (`0x40004d8c`), so core 0's mixdown reaches DECKS' hook at the master path's first instruction (P:$292), which mixes the frame itself; with DECKS off nothing changes. The ColdFire feeds the DSP through GESTALT's message words every fourth frame; GESTALT publishes the clip lights.
- SPATIALIZER, PHASER, FLANGER, EQUALIZER, DJ EQ and COMPRESSOR leave the remix (both FX1 and FX2) to make room; XF CURVE joins it.
- Image `OCTATRACK_OCTASEQ18`.

## 0.11, build 17 (30 Nov 2026)

- ARP: turning MODE from one mode to another keeps the notes held and the arp running; only MODE OFF lets them go.
- Image `OCTATRACK_OCTASEQ17`.

## 0.11, build 16 (30 Nov 2026)

- FUNC + AMP on an audio track opens its ARP page (FUNC + AMP again: stock's AMP SETUP). The arp moves here from OCTASEQ's types: MODE (OFF, then the 11), SPEED, RANGE, REPEAT, HOLD, and the track's KEY on knob F. WALK goes. Hook: the page keys' FUNC handler `0x400322f0`; the page has its own key layer, so the trig keys stay live underneath.
- KEY per track: turned OFF, C .. B; pushed, SCALES' chooser (52 scales). Kept in the Part (NEIGHBOR's unused PLAYBACK column, after SLICER's signature, both copies), so it saves and reloads with the Part. SCALES and STORE join the remix; MIDI tracks get SCALES' KEY on ARP SETUP's knob F.
- KEYBOARD plays the track's KEY; OCTASEQ's types snap to it (their SCALE knobs and the KEYS page go). KEY OFF: stock's keyboard, every semitone. The CHROMATIC LED pass is OCTASEQ's, handing MIDI tracks and KEY OFF to SCALES' `kl_chromatic` (`octabam/patches/scales-leds.patch`).
- SLICER: SLCE starts at NOTE (STRT 0), then the slices. NOTE: the notes pick slices; a slice: the notes play its pitch. A note's slice is written STRT 2n (slice 1 as 1).
- Fix: OCTASEQ read MIDI mode as the first byte of a long (always 0), so it never saw MIDI mode; on a MIDI track FUNC + AMP opened the audio ARP page instead of stock's MIDI ARP SETUP. Now a long, as stock tests it.
- SCALES' and STORE's gates pass on this image (SCALES' test now accepts OCTASEQ's LED hook, in `octabam/patches/scales-leds.patch`).
- Image `OCTATRACK_OCTASEQ16`.

## 0.10, build 15 (29 Nov 2026)

- KEYBOARD: CHROMATIC on audio tracks plays the project's key. A KEYS page at the end of every OCTASEQ type sets ROOT, SCALE (18 scales) and OCTAVE; each trig key plays the scale's next note (keyboard fold), ROOT's keys light yellow and the rest red, FUNC + LEFT / RIGHT steps OCTAVE (0-3). CHR, C, OCTAVE 0 is stock's keyboard. Hooks: the key handler's pitch `0x4004fc58`, its octave keys `0x40045918`, the octave number `0x400449b8`, the CHROMATIC LED pass `0x400442e2`.
- KEYBOARD on SLICER tracks: the keys play slices (key 1 the SLCE knob's slice), in the live lock as stock's SLICES keys put them, recorded as STRT locks.
- ARP: a new OCTASEQ type, DIGISEQ for Digitakt's arp played from held keys: MODE (11), SPEED, RANGE, REPEAT, WALK, HOLD. Its notes go in at the sequencer's step builder (`0x400a2d82`, DRUMMER's site) as trigs with PTCH (SLICER: STRT) locks; live recording writes them into the pattern, then TYPE goes OFF.
- TURING, SNAKE, 185 and SHADE: SCALE KEY follows the KEYS page.
- Fix: OCTASEQ's notes on a SLICER track were STRT = note, half a slice each (stock's STRT is 2 a slice); now 2 x note, so each note is a slice.
- Image `OCTATRACK_OCTASEQ15`.

## 0.9, build 14 (29 Nov 2026)

- SLICE is now **SLICER**.
- SLICER: one glide knob. GLID runs OFF, then 1-127 (5 ms to 2 s); PORT is gone. GLID is RTRG's byte, so it locks per step and saves with the Part.
- SLICER: double-tapping a SLICER track's key opens straight on its sample list (FLEX's slots, on the track's slot), with MACHINE:SLICER in the header. LEFT goes back to the machine list on SLICER's row, and a slot picked there keeps the track a SLICER. Done in octabam's MACHINES (`octabam/patches/machines-chooser-pick.patch`, applied by the install script), so any client that plays its base's slot gets it.
- Image `OCTATRACK_OCTASEQ14`.

## 0.8, build 13 (29 Nov 2026)

- SLICE (FLEX-SLICE): a new machine on the list. SLCE picks the slice of a chain (FLEX's slicing, always on), LEN hidden, GLID / PORT glide each note from the last (5 ms to 2 s); LOOP ON and TSTR OFF to start. Built as a client of octabam's MACHINES (MACHINES joins the remix).
- OCTASEQ: on a SLICE track with SLCE on the first slice, notes are written as slice (STRT) locks instead of pitch locks.
- OCTASEQ: the first page's title reads OCTASEQ SETUP.
- Image `OCTATRACK_OCTASEQ13`.

## 0.7, build 12 (29 Nov 2026)

- OCTASEQ: live takes. While the Octatrack records live (REC + PLAY), a type writes each step just before the playhead reaches it, with the knobs of that moment, instead of rewriting the whole pattern; when the recording stops, TYPE goes to OFF on the tracks the take wrote (DIGISEQ's live recording, the Octatrack way). Live recording: 0x460d172a set, grid recording 0x460d1736 clear, the sequencer running (0x800065b8 = 1); the playing step 0x800065b5.
- Image `OCTATRACK_OCTASEQ12`.

## 0.6, build 11 (29 Nov 2026)

- GESTALT PUMP: REL fixed: higher is slower again. The ColdFire flipped REL into tables that were already by REL, so builds 7-10 ran it backwards.
- GESTALT PUMP: the click on kicks. No hold before the attack (the DSP's 4-block hold let a hit through at full makeup, into the ceiling), and the gain falls over the whole 16-sample block instead of 4 samples. In a kick test at -12 dBFS the energy above 4 kHz at each hit fell from -14 to -31 dB (dry: -46).
- GESTALT PUMP: WARM drives twice as hard (D = 2/3 + 4k), still level-matched, so it's heard rather than just louder.
- GESTALT RADS: the bouncing dot is gone.
- Image `OCTATRACK_OCTASEQ11`.

## 0.6, build 10 (29 Nov 2026)

- OCTASEQ SHADE: click knob F on the STYLE page for a new line (PAGE + NO undoes it).
- OCTASEQ SHADE: a fourth page, SHIFTER (ACDGEN's Pattern Shifter): four transpose steps (−12..+12), STEPS 1–4, EVERY 1X/2X/4X passes of the line.
- USB: octabam's USB module: USB MIDI, and MAIN (stereo) to the computer by default; tracks and CUE selectable in BRAIN > USB. No USB input.
- Image `OCTATRACK_OCTASEQ10`.

## 0.5, build 9 (29 Nov 2026)

- OCTASEQ: fixed notes. PTCH locks are now 5 a semitone, as the Octatrack's own CHROMATIC keys and MIDI notes write them (builds 5-8 wrote 1, a fifth of a semitone). Notes past PTCH's reach come back by an octave.
- OCTASEQ: added SHADE (SHADE and STYLE pages), DIGISEQ for Digitakt's acid line; its slides are Octatrack slide trigs.
- JUMP: Tim Hastie's DIRECT JUMP (CHAIN AFTER: DIRECT, legato) plus relaunch (the playing pattern selected again starts from step 1 on the next beat, with DIRECT or a step count) and DIRECT in a pattern's own CHAIN BEHAVIOR.
- GESTALT: PUMP's screen is the gain reduction trace alone (the curve is gone).
- Image `OCTATRACK_OCTASEQ09`.

## 0.4, build 8 (28 Nov 2026)

- OCTASEQ: added SNAKE and 185 (audio tracks), DIGISEQ for Digitakt's engines, printed into the trigs as the others are.
  - SNAKE: PATH (SHAPE, DIR, STEPS, SCALE, RANGE, SHIFT) and CELLS (the picked cell's NOTE, VOL, GATE).
  - 185: ROUTE (DIR, STAGES, SHIFT, SCALE, RANGE) and STAGE (the picked stage's PITCH, PULSES, MODE, DIV, VOL). HOLD plays as ONE for now.
  - TRIG 1–8 pick the cell or stage; SNAKE's picked cell's key again toggles its GATE.
- OCTASEQ: SETUP is page 1 now, the type's pages after it, as on the Digitakt and Digitone.
- OCTASEQ: hold PAGE + YES randomises the page you're on (DIGISEQ's rules); PAGE + NO undoes it.
- GESTALT: the screens move. RADS shows a dot per channel bouncing along the curve; PUMP scrolls its gain reduction across the CRT. The DSP sends both in 5 spare bytes of the main outs' block, after LOAD METER's.
- GESTALT: MIX and OUT are back under knob C's column, and the CRT stretches right to meet them instead.
- Image `OCTATRACK_OCTASEQ08`.

## 0.3, build 7 (28 Nov 2026)

- OCTASEQ: added TURING and GRIDS (audio tracks), DIGISEQ for Digitakt's engines, printed into the trigs as EUCLID is.
  - TURING: STEPS, CHANGE, FILL, RANGE, SCALE, SPREAD (how far below VOL the quieter notes go).
  - GRIDS: PART (BD, SD, HH), X, Y, FILL, CHAOS, AVOL.
  - SETUP (every type): TYPE, NOTE, VOL, CLOCK (1X, 1/2, 1/4, 1/8); EUCLID keeps ANOT there.
  - FUNC + YES rolls a new TURING register or new GRIDS chaos; YES still prints.
- GESTALT: PUMP's auto level. PUMP follows the mix's level over about 6 seconds and works relative to it, so quiet and loud patterns pump alike and come out near their own level. MAIN no longer matters to it. COMP no longer adds loudness of its own, and WARM is level-matched, so OUT 0 dB sits near unity.
- GESTALT: press a knob and turn for big steps, as on the Digitakt (multiples of 8; TABLE a row of 16; OUT 3 dB steps). FUNC + turn still snaps.
- GESTALT: the CRT reaches to the right, the fourth control beside it at the same gap as the top row above it.
- Image `OCTATRACK_OCTASEQ07`.

## 0.2, build 6 (28 Nov 2026)

- GESTALT keeps its settings: they're saved in the Octatrack's battery-backed memory as you turn, so they outlast a power-off and a project load. They're the same for every project.
- PUMP hears the mix as if before the MIXER's MAIN volume, so turning MAIN down no longer makes PUMP lift harder; MAIN is a plain volume after it.
- PUMP's reference is 9 dB higher than the Digitakt's, to suit the Octatrack's hotter mix (measured on Robbie's unit: peaks about −3 dB before MAIN).
- RADS is unchanged: it still hears the mix after MAIN.
- Image `OCTATRACK_OCTASEQ06`. All of octabam's per-remix gates pass.

## 0.2, build 5 (28 Nov 2026)

A test build: OCTASEQ's first sequencer type, and GESTALT's new layout.

- OCTASEQ: added EUCLID on audio tracks (STEPS, HITS, ROT, ACC, AROT, AVOL; SETUP: TYPE, NOTE, ANOT, VOL). It writes the pattern into the track's trigs as you turn, so the Octatrack's own sequencer plays it. TYPE back to OFF puts the track's trigs back; [YES] prints. LEFT and RIGHT change page.
- GESTALT: the controls follow the knobs. A, B and C are the top three, F the fourth, and the screen matches (CRT bottom left). D and E do nothing.
- GESTALT: MAIN's peak level in the title bar, for setting PUMP's levels on the Octatrack.
- Built on octabam v0.6 (`4a10605`), which brings FRAME GUARD's timing as tested on units.
- Image `OCTATRACK_OCTASEQ05`.

## 0.1, build 4 (28 Nov 2026)

A test build for GESTALT.

- Added GESTALT: RADS into PUMP on MAIN, as GESTALT for Digitakt 1.0. [MIX] opens the MIXER as before; [MIX] again opens RADS, again PUMP, again closes. Same knobs, starting values and FUNC snaps as on the Digitakt.
- Not yet: GESTALT's settings aren't kept through power-off or project load, and its screens are still.
- SPRING REV is off the effect choosers too (PLATE REV already was): GESTALT uses both reverbs' DSP space. A Part that used either plays NONE there. DARK REV stays.
- GESTALT's DSP code uses only instruction forms that Elektron's own DSP code runs (octabam's gate for that passes). Its output was checked against a float model of the Digitakt version, and in octabam's Octatrack emulator.
- Image `OCTATRACK_OCTASEQ04`. All of octabam's per-remix gates pass. OCTASEQ, the splash and LOAD METER are unchanged.

## 0.1, build 3 (27 Nov 2026)

A measuring build, for pricing the parked features against the unit's spare power.

- Added LOAD METER: PROJ > BRAIN > PERFORMANCE shows how busy the ColdFire and both DSP cores are (LOAD tab), each task's share (CPU), each effect's cost (DSP) and the memory left (MEM).
- Added FRAME GUARD, octabam's fix for a late frame interrupt at START and program changes, measured on a MKII.
- PLATE REV is off the effect choosers in this build: LOAD METER's DSP half needs a stock effect's words. A Part that used PLATE REV plays NONE there.
- Image `OCTATRACK_OCTASEQ03`. OCTASEQ and the splash are unchanged.

## 0.1, build 2 (26 Nov 2026)

- Added LOSTSPLASH: the LØST LVLS logo draws itself during the boot animation, in place of the stock particle logo. The LED sweep and the 2.8 s boot timing are unchanged.
- OCTASEQ itself is unchanged from build 1.
- Image `OCTATRACK_OCTASEQ02`. All 70 of octabam's per-remix gates pass under the port. Confirmed working on an Octatrack MKII (27 Nov 2026): the splash, TRACK + SRC on audio and MIDI tracks, retargeting, closing, and stock SRC and SRC SETUP.

## 0.1 (25 Nov 2026)

The foundation.

- Hold a [TRACK] key and press [SRC] to open the OCTASEQ page for that track. It works for audio tracks, and for MIDI tracks when [MIDI] is lit.
- [NO], or [TRACK] + [SRC] again, closes it. A bare page key closes it and opens that page.
- Track keys move OCTASEQ to another track. Knobs A–F do nothing while it's open.
- Built against octabam `3fcf4fe`. All of octabam's per-remix gates pass, and the panel was checked in its MKII emulator. Not yet tested on a unit.
