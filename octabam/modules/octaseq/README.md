# `octaseq` — OCTASEQ

Author: [ClaidArremer](https://github.com/ClaidArremer). For the Octatrack MKII, OS 1.40C. Repository: OCTASEQ.

Hold a **[TRACK]** key and press **[SRC]** to open OCTASEQ for that track (MIDI track with **[MIDI]** lit). **[NO]** or **[TRACK]** + **[SRC]** again closes it. A bare page key closes it, then opens its page.

0.2 adds **EUCLID**, DIGISEQ for Digitakt's Euclidean type (its `euc_hit` and `euc_accent`, unchanged), on audio tracks. The Octatrack's own sequencer plays it: OCTASEQ writes the pattern into the track's trigs as the knobs turn, with AMP VOL and PLAYBACK PTCH locks on the hits for VOL, AVOL, NOTE and ANOT. Choosing EUCLID (SETUP, TYPE) keeps a copy of the track's record (`0x91a` bytes); TYPE back to OFF writes the copy back; **[YES]** prints (the trigs stay, TYPE goes to OFF, the copy is dropped). Every write updates the battery-backed copy of the bank (`0x1001614e`), the edited marks and the lock LEDs, as SEQ's writes do. If the pattern or bank changes under it, EUCLID lets go and leaves what it wrote. MIDI tracks: not yet.

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| SETUP (1/n) | TYPE | NOTE | ANOT (EUCLID) | VOL | CLOCK | |
| EUCLID | STEPS 1–16 | HITS | ROT | ACC | AROT | AVOL |
| TURING | STEPS | CHANGE | FILL | RANGE | SCALE | SPREAD |
| GRIDS | PART | X | Y | FILL | CHAOS | AVOL |
| SNAKE PATH / CELLS | SHAPE DIR STEPS | SCALE RANGE SHIFT | | CELL NOTE VOL GATE | | |
| 185 ROUTE / STAGE | DIR STAGES SHIFT | SCALE RANGE | | STAGE PITCH PULSES MODE DIV VOL | | |

0.4 (build 8): SNAKE and 185 (DIGISEQ's walk_on/walk_start and stage logic; HOLD as ONE), SETUP first, PAGE + YES randomise / PAGE + NO undo (PAGE held: byte 0x46100b1b bit 3; the layer swallows PAGE and the 16 trig keys while open), TRIG 1–8 pick the cell or stage.

LEFT and RIGHT change page; FUNC + a knob moves in fours. The pattern repeats over the track's length (up to 64 steps). VOL and AVOL are AMP VOL steps from the Part's VOL (0 = no lock, shown PART); NOTE and ANOT semitones from its PTCH (STATIC, FLEX and PICKUP only).

`Kind.CF_PATCH`: one DRAM unit (`octaseq_unit.s`, written by `generate.py` from `octaseq.c` and `octaseq.s`) and one detour on the page-key handler `0x4005578c` (stock `2f03 2f02 226f 000c`, padded to 8 bytes, replayed in `os_src`). Window, key layer and close logic follow [SEQ](../seq/README.md).

Measured under the port (`--mkii`, a fresh project made by `tools/hw/ot_fresh.py`):
- On stock, [TRACK] + [SRC] opens the SRC page and does not select the track.
- With OCTASEQ, these all behave as above:
  - open, in audio and in MIDI mode;
  - close by NO, by the combo again, and by a bare SRC or AMP;
  - retarget by a track key;
  - knobs swallowed;
  - QUICK ASSIGN over it, which closes OCTASEQ;
  - FUNC + SRC opens SRC SETUP (stock).

Build 34: **MARBLES** (LIVESEQ's; a loop of STEPS steps keeping a note and a rhythm value each, drawn from the track's seed, DEJAVU's chance to keep them each time round; LOCK, FILL, RANGE, BIAS, SPREAD, SLIDE). **SRC held is DIGISEQ's TRIG**: `os_src` hands SRC's edges to `os_src_c`, which on a press registers `os_src_layer` (YES randomise, NO undo, REC nothing, and FUNC with its own sub-map where REC prints) and on the release takes it away; a release with nothing pressed closes OCTASEQ and gives stock SRC's press and release (the SRC page). YES alone shows how to print. **CHANCE** on AMP's F: a clone of the AMP descriptor from the page resolver (0x40031e88) with p5 drawn on the page (nibble 9), its handler moving CHANCE and handing back XVOL's value; scene keys (0x19, 0x1a) give XVOL's name, widget and formatter; the step handler's condition test (0x4009d34e) rolls CHANCE for a trig with no condition; the trig-held lock editor (0x40050e60) and the live recorder (0x40042158) write no AMP p5 lock. octaseq.work is version 2 (MARBLES' settings in v[]); version 1 (build 33) is read at its own length and moved on (`os_pst_v1`).
