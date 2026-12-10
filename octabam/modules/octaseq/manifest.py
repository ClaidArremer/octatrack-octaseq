"""OCTASEQ -- DIGISEQ's sequencer types for the Octatrack MKII (Robbie / ClaidArremer).

0.1 is the foundation: hold a [TRACK] key and press [SRC] to open the
OCTASEQ page for that track (audio tracks, or MIDI tracks with [MIDI] lit).
[NO] or [TRACK] + [SRC] again closes it; a bare page key closes it and opens
that page. No sequencer types yet.

Stock reaches every page key (SRC..FX2) through one handler, 0x4005578c
(code, edge); the [TRACK]-held key layer (0x400d1594) has no SRC row, so a
held track's SRC press lands there too. Measured under the port on stock
1.40C: [TRACK] + [SRC] opens the SRC page and does not select the track.
"""

from remix.schema import Category, Detour, Evidence, Kind, Level, Linked, Module, Override

H = bytes.fromhex

PAGE_KEYS = 0x4005578c
PAGE_KEYS_STOCK = H("2f032f02226f000c")   # move.l d3,-(sp); move.l d2,-(sp); movea.l 12(sp),a1

def _select(modules):
    """Beside OCTA303, the CHROMATIC key -> pitch site is OCTASEQ's alone: kb_pitch_c plays an OCTA-303
    track's keys in semitones itself (OCTA303's o3_chrom: raw = 64 + semitones), through KEY's scale."""
    if "OCTA303" in modules:
        return {"overrides": (Override(0x4004FC58, "OCTA303"),)}
    return {}


MODULE = Module(
    name="octaseq",
    key="OCTASEQ",
    requires=("SCALES", "STORE"),
    kind=Kind.CF_PATCH,
    category=Category.MACHINES,
    author="ClaidArremer",
    author_url="https://github.com/ClaidArremer",
    evidence=(Evidence(Level.EMULATOR),),
    doc="TRACK + SRC opens OCTASEQ, the Octatrack home of DIGISEQ's sequencer types (EUCLID, TURING, GRIDS, SNAKE, 185, SHADE, MARBLES written into the track's trigs as you turn; ARP from held keys), CHANCE on AMP's F and KEYBOARD (CHROMATIC on a root and scale, SLICER keys play slices).",
    linked=(Linked("os", "modules/octaseq/octaseq_unit.s", cpu="5475", dram=True),),
    detours=(
        Detour(PAGE_KEYS, PAGE_KEYS_STOCK, "os", "os_src",
               "page keys: TRACK + SRC toggles OCTASEQ; a bare page key closes it first",
               pad_to=8),
        Detour(0x400322F0, H("202f00047203"), "os", "os_funcpage",
               "page keys' FUNC handler (opens the key's SETUP page): FUNC + AMP on an audio track opens its ARP page"),
        # KEYBOARD and ARP (build 15, keys.c)
        Detour(0x4004FB94, H("4feffff048d7041c"), "os", "kb_entry",
               "CHROMATIC key handler entry: an ARP track's keys are held for the arp while it runs", pad_to=8),
        Detour(0x4004FC58, H("45f2ac0471b9100b14cf"), "os", "kb_pitch",
               "CHROMATIC key -> pitch: the KEYS page's scale note (SLICER: the slice)", pad_to=10),
        Detour(0x40045918, H("7401b5b9460d16fc"), "os", "kb_octkey",
               "FUNC + LEFT / RIGHT in CHROMATIC: KEYS' OCTAVE, stock's octave word kept 0", pad_to=8),
        Detour(0x400449B8, H("2039460d16fc"), "os", "kb_num",
               "CHROMATIC screen's octave number: KEYS' OCTAVE"),
        Detour(0x400442E2, H("42854284428647f9400135b0"), "os", "kb_leds",
               "trig LEDs, CHROMATIC pass: ROOT yellow, the scale red, an arp's keys green", pad_to=12),
        Detour(0x400A2D82, H("71b98000668d"), "os", "kb_step",
               "sequencer tick after the step builder: ARP's note on its step (DRUMMER's site)"),
        # CHANCE (build 34): the track's trig probability on AMP's F knob
        Detour(0x40031E88, H("203c400d39886046"), "os", "os_ampres",
               "page resolver, AMP: stock's descriptor with CHANCE on F (XVOL with a scene key held)", pad_to=8),
        Detour(0x40050E60, H("1384885973b9100b14cc"), "os", "os_lockwr",
               "trig-held lock editor, an audio lock's write: AMP's F (CHANCE) takes no lock", pad_to=10),
        Detour(0x40042158, H("4e56ffac48d73cfc"), "os", "os_reclock",
               "live recorder's lock writer: AMP's F (CHANCE) records no lock", pad_to=8),
        # TEMP SAVE (build 36): FUNC + YES / FUNC + NO
        Detour(0x4005E3D8, H("4feffff448d7001c"), "os", "os_fyes",
               "FUNC layer's YES (ARM ALL): TEMP SAVE keeps the pattern and its Part", pad_to=8),
        Detour(0x4005E1FC, H("222f0004202f0008"), "os", "os_fno",
               "FUNC layer's NO (DISARM ALL): TEMP SAVE puts them back", pad_to=8),
        Detour(0x4009D34E, H("4eb9400a5164"), "os", "os_cgate",
               "step handler, the condition test: CHANCE rolls for a trig with no condition of its own"),
    ),
    select=_select,
)
