| octaseq.s -- OCTASEQ: hold a [TRACK] key and press [SRC] to open the
| OCTASEQ page for that track. This file opens and closes the page and keeps
| the key layer; octaseq.c (compiled into the same unit by generate.py) draws
| it and runs the sequencer types (0.2: EUCLID).
|
| Keys
|   TRACK + SRC        open OCTASEQ on the held track (audio, or MIDI when
|                      the MIDI key is lit); again while open closes it
|   NO                 close (the type stays on the track)
|   YES                shows how to print (build 34)
|   FUNC + YES         a new roll
|   SRC + YES / NO     randomise the page / undo (build 34: SRC held is
|                      DIGISEQ's TRIG; octaseq.c os_src_c)
|   SRC + FUNC + REC   PRINT: keep the trigs, TYPE back to OFF
|   LEFT / RIGHT       the pages, SETUP first
|   TRIG 1..8          SNAKE's cell, 185's stage (all 16 are OCTASEQ's while
|                      open; PAGE too, so it holds without turning the page)
|   SRC (tapped)       close, then the stock SRC page opens, at the release
|   AMP/LFO/FX1/FX2    (no track held) close, then the stock page opens
|   T1..T8             stock (double-tap QUICK ASSIGN, FUNC mute ...), and
|                      a press retargets OCTASEQ to that track
|   A..F               the page's settings
|   LEVEL              stock (track level)
|
| Stock with a track held and SRC pressed: the SRC page opens and the track
| is NOT selected (measured under the port, OS 1.40C, audio and MIDI mode).
| The combo is otherwise undocumented (manual section 19), so taking it over
| loses nothing.
|
| Window geometry, layer handling and close/evict logic follow octabam's SEQ
| (ilia-murzinov), which is confirmed on MKII hardware.

        .set    HELD,      0x460fab40   | held track keys, bit t
        .set    MIDI_MODE, 0x80000012   | nonzero = MIDI sequencer mode
        .set    UI_TRACK,  0x100b14cc   | setup mirror of the UI track
        .set    SEL_TRACK, 0x40083bf8   | (track 0..7): select + sequencer view
        .set    TRK_STOCK, 0x40040250   | stock TRACK press/release
        .set    UI_WINDOW, 0x460d175c   | current top window handle
        .set    PAGE_GO,   0x40055794   | page-key handler after the displaced 8 bytes
        .set    WCREATE,   0x4005829c   | (w, h, x, y, class, close_cb) -> window
        .set    WDESTROY,  0x40055db4   | (&window)
        .set    CLEAR,     0x40035624   | (surface)
        .set    FONT,      0x400ba876   | small UI font
        .set    TEXT,      0x40012bd8   | (font, surf, x, y, limit, str)
        .set    TWIDTH,    0x40012f30   | (font, limit, str) -> pixels
        .set    RULE,      0x40011910   | (surf, x, y, w, h)
        .set    VLINE,     0x40011b94   | (surf, x, y0, y1, 1)
        .set    SPRINTF,   0x40013a08
        .set    LPUSH,     0x40031494
        .set    LPOP,      0x4003146c
        .set    SCRDIRTY,  0x46c7c72c

        .set    K_SRC,     0x22
        .set    K_FX2,     0x26
        .set    K_AMP,     0x23
        .set    WINW,      109          | SEQ's measured geometry: T5-8 column stays visible
        .set    WINH,      64
        .set    X_TITLE,   2
        .set    Y_TITLE,   WINH-8       | Y-up: text baseline row
        .set    X_RIGHT,   WINW-3

        .text
        .globl  os_src, os_close, os_win, os_track, os_open_arp

| ---- 0x4005578c: the page-key handler (SRC..FX2), code @4, edge @8 ------
| Displaced: move.l d3,-(sp) ; move.l d2,-(sp) ; movea.l 12(sp),a1
        .weak   dk_page
os_src:
        movel   #dk_page,%d0            | DECKS (when it is in the remix): SRC on T7/T8 opens a deck's page
        beq.s   1f
        moveal  %d0,%a0
        movel   8(%sp),-(%sp)
        movel   8(%sp),-(%sp)
        jsr     (%a0)
        addql   #8,%sp
        tstl    %d0
        bne.w   os_swallow
1:      movel   4(%sp),%d0
        moveq   #K_SRC,%d1
        cmpl    %d1,%d0
        bne.w   os_other_page
        tstl    HELD
        beq.s   os_bare_src
        moveq   #1,%d0                  | TRACK + SRC
        cmpl    8(%sp),%d0
        bne.w   os_swallow              | release / repeat: ours, drop
        tstl    os_win
        bne.w   os_close                | open: TRACK + SRC closes
        bra.w   os_open
os_bare_src:
        tstl    os_win
        beq.w   os_stock
        movel   8(%sp),-(%sp)           | SRC held is a modifier (build 34): octaseq.c
        jsr     os_src_c                | -> 0 ours, 1 a tap, 2 close + stock now
        addql   #4,%sp
        tstl    %d0
        beq.w   os_swallow
        movel   %d0,-(%sp)
        bsr.w   os_close
        movel   (%sp)+,%d0
        moveq   #2,%d1
        cmpl    %d1,%d0
        beq.w   os_stock                | FUNC + SRC, the ARP page: this edge to stock
        pea     1                       | a tap: stock's SRC press now ...
        pea     K_SRC
        bsr.w   os_stock
        addql   #8,%sp
        bra.w   os_stock                | ... then this release
os_other_page:
        moveq   #K_AMP,%d1                | FUNC + AMP: the track's ARP page (keys.c os_amp_c)
        cmpl    %d1,%d0
        bne.s   5f
        movel   8(%sp),-(%sp)
        jsr     os_amp_c
        addql   #4,%sp
        tstl    %d0
        bne.s   os_swallow
        movel   4(%sp),%d0
5:      tstl    os_win
        beq.s   os_stock
        moveq   #K_FX2,%d1
        cmpl    %d1,%d0
        bhi.s   os_stock
        moveq   #1,%d0
        cmpl    8(%sp),%d0
        bne.s   os_stock
        bsr.w   os_close                | AMP/LFO/FX1/FX2: close, then stock page
os_stock:
        movel   %d3,-(%sp)              | displaced prologue
        movel   %d2,-(%sp)
        moveal  12(%sp),%a1
        jmp     PAGE_GO
os_swallow:
        rts

| ---- open / close ---------------------------------------------------------
os_open:
        movel   HELD,%d1
        moveq   #0,%d0
1:      btst    %d0,%d1                 | lowest held track
        bne.s   2f
        addql   #1,%d0
        cmpil   #8,%d0                  | (d2 is the caller's: keep it)
        bcs.s   1b
        moveq   #0,%d0
2:      movel   %d0,os_track
        clrl    os_arpv
        lea     OS_LAYER,%a0
        movel   %a0,os_layer
        bsr.w   os_select
os_open_win:
        pea     os_close                | evicted by another class-5 window
        pea     5
        clrl    %sp@-                   | y
        clrl    %sp@-                   | x
        pea     WINH
        pea     WINW
        jsr     WCREATE
        lea     %sp@(24),%sp
        movel   %d0,os_win
        beq.s   9f
        tstl    os_layer_on
        bne.s   3f
        movel   os_layer,-(%sp)
        jsr     LPUSH
        addql   #4,%sp
3:      moveq   #1,%d0
        movel   %d0,os_layer_on
        bra.w   os_draw
9:      rts

| FUNC + AMP (keys.c os_amp_c): the UI track's ARP page, its own key layer
| (no trig keys: they stay stock's CHROMATIC, to hold the arp's notes).
os_open_arp:
        moveq   #0,%d0
        moveb   UI_TRACK,%d0
        andil   #7,%d0
        movel   %d0,os_track
        moveq   #1,%d0
        movel   %d0,os_arpv
        lea     ARP_LAYER,%a0
        movel   %a0,os_layer
        bra.w   os_open_win

| Select os_track the stock way, so the trig LEDs and pages follow it.
os_select:
        lea     -44(%sp),%sp
        movem.l %d2-%d7/%a2-%a6,(%sp)
        movel   os_track,-(%sp)
        jsr     SEL_TRACK
        addql   #4,%sp
        movem.l (%sp),%d2-%d7/%a2-%a6
        lea     44(%sp),%sp
        rts

os_close:
        jsr     os_src_drop             | SRC's layer first, if it is up
        tstl    os_win
        beq.s   1f                      | evict path may have zeroed it
        pea     os_win
        jsr     WDESTROY
        addql   #4,%sp
1:      tstl    os_layer_on             | WDESTROY can re-enter here: pop once
        beq.s   9f
        clrl    os_layer_on
        movel   os_layer,-(%sp)
        jsr     LPOP
        addql   #4,%sp
9:      rts

| ---- keys while open --------------------------------------------------------
os_nop:
        rts

| T1..T8: stock first (it needs both edges), then retarget on a press if
| our window is still the one on top (stock may have opened QUICK ASSIGN).
os_trkkey:
        lea     -44(%sp),%sp
        movem.l %d2-%d7/%a2-%a6,(%sp)
        movel   44+4(%sp),%d2           | keycode
        movel   44+8(%sp),%d3           | edge
        movel   %d3,-(%sp)
        movel   %d2,-(%sp)
        jsr     TRK_STOCK
        addql   #8,%sp
        moveq   #1,%d0
        cmpl    %d3,%d0
        bne.s   9f
        movel   UI_WINDOW,%d0
        cmpl    os_win,%d0
        bne.s   9f
        tstl    os_win
        beq.s   9f
        movel   %d2,%d0
        andil   #0xff,%d0
        subil   #0x10,%d0
        bmi.s   9f
        moveq   #7,%d1
        cmpl    %d1,%d0
        bhi.s   9f
        movel   %d0,os_track
        bsr.w   os_select
        movem.l (%sp),%d2-%d7/%a2-%a6
        lea     44(%sp),%sp
        bra.w   os_draw
9:      movem.l (%sp),%d2-%d7/%a2-%a6
        lea     44(%sp),%sp
        rts

| ---- key layer: {next, keys, encoders, 0, marker} ---------------------------
        .balign 4
OS_LAYER:
        .long   0, OS_KEYS, OS_ENCS, 0, 0, -1, -1
OS_KEYS:
        .byte   0x32, 0                 | NO: close
        .long   os_no_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x31, 0                 | YES: how to print; FUNC + YES: a new roll
        .long   os_yes_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x34, 0                 | LEFT
        .long   os_page_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x21, 0                 | RIGHT
        .long   os_page_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x3d, 0                 | knob F pushed: SHADE's new line
        .long   os_push_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x1b, 0                 | PAGE: swallowed, so it holds without turning the page
        .long   os_nop, 0, 0, 0, 0
        .word   0, 0
        .byte   0x00, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x01, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x02, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x03, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x04, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x05, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x06, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x07, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x08, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x09, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0a, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0b, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0c, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0d, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0e, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x0f, 0
        .long   os_trig_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x10, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x11, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x12, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x13, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x14, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x15, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x16, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x17, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0xff, 0
        .long   0, 0, 0, 0, 0
        .word   0, 0
OS_ENCS:
        .byte   0, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   1, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   2, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   3, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   4, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   5, 0
        .long   os_enc_c, 0, 0, 0, 0
        .byte   0xff, 0
        .long   0, 0, 0, 0, 0


| SRC held (os_src_c registers it, os_src_drop takes it away): DIGISEQ's TRIG.
| The keys it does not list fall through to OS_LAYER.
        .balign 4
        .globl  os_src_layer
os_src_layer:
        .long   0, SRC_KEYS, OS_ENCS, 0, 0, -1, -1
SRC_KEYS:
        .byte   0x31, 0                 | SRC + YES: randomise the page
        .long   os_syes_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x32, 0                 | SRC + NO: undo it
        .long   os_sno_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x29, 0                 | SRC + REC alone: nothing (stock's page copy is SRC's sub-map's)
        .long   os_srec_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x2d, 0                 | FUNC with SRC held: its own map (no FUNC menus), REC prints
        .long   os_nop, 0, 0, os_srcf_map, 0
        .word   0, 0
        .byte   0xff, 0
        .long   0, 0, 0, 0, 0
        .word   0, 0
os_srcf_map:                            | a sub-map as stock's (SRC's 0x400bab6e): {next, keys, 0, 0, 0}
        .long   0, SRCF_KEYS, 0, 0, 0
SRCF_KEYS:
        .byte   0x29, 0                 | SRC + FUNC + REC: PRINT
        .long   os_sfrec_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0xff, 0
        .long   0, 0, 0, 0, 0
        .word   0, 0

        .balign 4
ARP_LAYER:
        .long   0, ARP_KEYS, OS_ENCS, 0, 0, -1, -1
ARP_KEYS:
        .byte   0x32, 0                 | NO: close
        .long   os_no_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x3d, 0                 | knob F pushed: the KEY's scale (SCALES' chooser)
        .long   os_push_c, 0, 0, 0, 0
        .word   0, 0
        .byte   0x10, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x11, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x12, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x13, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x14, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x15, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x16, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0x17, 0
        .long   os_trkkey, os_trkkey, 0, 0, 0
        .word   0, 0
        .byte   0xff, 0
        .long   0, 0, 0, 0, 0
        .word   0, 0

        .data
        .balign 4
os_layer:    .long OS_LAYER
os_win:      .long 0
os_layer_on: .long 0
os_track:    .long 0


| ---- KEYBOARD and ARP (build 15): keys.c's hooks --------------------------
        .globl  kb_entry, kb_pitch, kb_octkey, kb_num, kb_leds, kb_step

| 0x4004fb94, the CHROMATIC key handler's entry (track, key, down). An ARP
| track's key while the sequencer runs is the arp's (kb_key_c -> 1): no stock
| note. Displaced: lea -16(sp),sp ; movem.l d2-d4/a2,(sp)
kb_entry:
        move.l  12(%sp),-(%sp)          | down
        move.l  12(%sp),-(%sp)          | key
        move.l  12(%sp),-(%sp)          | track
        jsr     kb_key_c
        lea     12(%sp),%sp
        tst.l   %d0
        beq.s   1f
        rts
1:      lea     -16(%sp),%sp
        movem.l %d2-%d4/%a2,(%sp)
        jmp     0x4004fb9c

| 0x4004fc58, the same handler: a2 = key (0..24), d2 = track; stock's pitch is
| 5 x key + 4. Displaced: lea 4(a2,a2.l*4),a2 ; mvz.b 0x100b14cf,d0
kb_pitch:
        lea     -12(%sp),%sp
        movem.l %d1/%a0-%a1,(%sp)
        move.l  %a2,-(%sp)
        move.l  %d2,-(%sp)
        jsr     kb_pitch_c
        addq.l  #8,%sp
        move.l  %d0,%a2
        movem.l (%sp),%d1/%a0-%a1
        lea     12(%sp),%sp
        mvz.b   0x100b14cf,%d0
        jmp     0x4004fc62

| 0x40045918, FUNC + LEFT / RIGHT in CHROMATIC on an audio track (the key code
| at 8(sp), d2 pushed): OCTAVE. Displaced: moveq #1,d2 ; eor.l d2,0x460d16fc
kb_octkey:
        move.l  8(%sp),-(%sp)
        jsr     kb_octkey_c
        addq.l  #4,%sp
        jmp     0x40045920

| 0x400449b8, the CHROMATIC screen's octave number (audio). Displaced:
| move.l 0x460d16fc,d0
kb_num:
        lea     -12(%sp),%sp
        movem.l %d1/%a0-%a1,(%sp)
        jsr     kb_num_c
        movem.l (%sp),%d1/%a0-%a1
        lea     12(%sp),%sp
        jmp     0x400449be

| 0x400442e2, the trig LEDs' CHROMATIC pass. kb_leds_c sets the 32 levels
| (-> 1): on to where stock goes after the 16th key, d3 = 0 (SCALES' way).
| Displaced: clr.l d5 ; clr.l d4 ; clr.l d6 ; lea 0x400135b0,a3
kb_leds:
        jsr     kb_leds_c
        tst.l   %d0
        beq.s   1f
        moveq   #0,%d3
        jmp     0x400444f4
1:      jmp     kl_chromatic            | MIDI, KEY OFF: SCALES' (its own detour here given up)

| 0x400a2d82, the sequencer tick right after `jsr 0x4009d1e8` (the step
| builder), d5 = the track: DRUMMER's site and its stub, verbatim.
| Displaced: mvz.b 0x8000668d,d0 (re-run last so d0 is what stock loaded).
kb_step:
        lea     -16(%sp),%sp
        movem.l %d0-%d1/%a0-%a1,(%sp)
        move.l  28(%sp),-(%sp)          | the builder's (track, bank, pattern, step, n): step
        move.l  28(%sp),-(%sp)          | pattern
        move.l  28(%sp),-(%sp)          | bank
        move.l  44(%sp),-(%sp)          | n
        move.l  %d5,-(%sp)
        jsr     kb_on_step              | (track, n, bank, pattern, step)
        lea     20(%sp),%sp
        movem.l (%sp),%d0-%d1/%a0-%a1
        lea     16(%sp),%sp
        mvz.b   0x8000668d,%d0
        jmp     0x400a2d88

| ---- SCALES' register calls, for keys.c (d0-d1 / a0-a1 scratch) ------------
        .globl  kb_sc_mask, kb_sc_short, kb_sc_pick
kb_sc_mask:                             | (id) -> its mask
        movel   4(%sp),%d0
        jsr     sc_mask
        rts
kb_sc_short:                            | (id) -> its 4-character name, 0 none
        movel   4(%sp),%d0
        jsr     sc_short
        tstl    %d0
        beq.s   1f
        movel   %a0,%d0
1:      rts
kb_sc_pick:                             | (first): the chooser; the ID chosen goes to kb_picked_c
        movel   4(%sp),%d0
        lea     kb_picked,%a0
        jsr     sc_pick
        rts
kb_picked:
        movel   %d0,-(%sp)
        jsr     kb_picked_c
        addql   #4,%sp
        rts

| ---- CHANCE (build 34; octaseq.c, CHANCE) -----------------------------------
| 0x40031e88, the page resolver's AMP case: `movel #0x400d3988,%d0; bras
| 0x40031ed6` (8 bytes), d3 = the track (the master track took the branch
| before). The descriptor with CHANCE on F; the epilogue restores d2-d5.
        .globl  os_ampres, os_cgate
os_ampres:
        move.l  %d3,-(%sp)
        jsr     os_amp_desc
        addq.l  #4,%sp
        jmp     0x40031ed6

| 0x40050e60, the trig-held lock editor's write of an audio trig's lock:
| `moveb %d4,%a1@(59,%a0:l); mvzb 0x100b14cc,%d1` (10 bytes), a1 = the flat
| (page x 6 + knob), then the battery copy's write. F on the AMP page is
| CHANCE, no lock: AMP p5's lock would be XVOL's, so neither copy is written.
        .globl  os_lockwr
os_lockwr:
        lea     -12(%sp),%sp
        movem.l %d0/%a0-%a1,(%sp)
        move.l  %a1,-(%sp)
        jsr     os_lock_ok              | (flat) -> 0: not this one
        addq.l  #4,%sp
        tst.l   %d0
        movem.l (%sp),%d0/%a0-%a1
        lea     12(%sp),%sp
        beq.s   1f
        move.b  %d4,0x59(%a1,%a0.l)     | displaced (0x59: the locks, LOCK0)
        mvz.b   0x100b14cc,%d1          | displaced
        jmp     0x40050e6a
1:      jmp     0x40050e8e              | past both writes: the bank still marked changed

| 0x40042158, the live recorder's lock writer (track, flat, value, step, ctx):
| `linkw %fp,#-84; moveml %d2-%d7/%a2-%a5,%sp@` (8 bytes). F turned on the
| AMP page while recording live is CHANCE: AMP p5 (XVOL's) records no lock.
        .globl  os_reclock
os_reclock:
        move.l  8(%sp),-(%sp)           | the flat
        move.l  8(%sp),-(%sp)           | the track
        jsr     os_reclock_ok           | -> 0: not this one
        addq.l  #8,%sp
        tst.l   %d0
        bne.s   1f
        rts
1:      link.w  %fp,#-84                | displaced
        movem.l %d2-%d7/%a2-%a5,(%sp)
        jmp     0x40042160

| 0x4009d34e, the step handler's condition test `jsr 0x400a5164` (jumped to:
| track, step, condition, first on the stack; a3 the bank, the pattern at
| 116 in the handler's frame, 132 here). The trig's own condition first; a
| pass (d0 = 0) rolls the track's CHANCE (os_chance_c -> 1 a skip).
os_cgate:
        jsr     0x400a5164              | displaced: the trig's own condition
        tst.l   %d0
        bne.s   9f                      | failed it: as stock
        move.l  132(%sp),-(%sp)         | the pattern
        move.l  %a3,-(%sp)              | the bank
        move.l  16(%sp),-(%sp)          | the condition
        move.l  16(%sp),-(%sp)          | the step
        move.l  16(%sp),-(%sp)          | the track
        jsr     os_chance_c
        lea     20(%sp),%sp
9:      jmp     0x4009d354

| ---- TEMP SAVE (build 36; octaseq.c os_ts_key) -------------------------------
| The FUNC layer's YES (0x4005e3d8) and NO (0x4005e1fc) handlers (code, edge):
| FUNC + YES saves, FUNC + NO restores. 8 bytes displaced each.
        .globl  os_fyes, os_fno
os_fyes:
        move.l  8(%sp),-(%sp)           | edge
        pea     1
        jsr     os_ts_key
        addq.l  #8,%sp
        tst.l   %d0
        beq.s   1f
        rts
1:      lea     -12(%sp),%sp            | displaced
        movem.l %d2-%d4,(%sp)
        jmp     0x4005e3e0
os_fno:
        move.l  8(%sp),-(%sp)
        clr.l   -(%sp)
        jsr     os_ts_key
        addq.l  #8,%sp
        tst.l   %d0
        beq.s   1f
        rts
1:      move.l  4(%sp),%d1              | displaced
        move.l  8(%sp),%d0
        jmp     0x4005e204

| ---- 0x400322f0: the page keys' FUNC handler (code, edge), which opens the
| key's SETUP page (FUNC held, or edge 3). FUNC + AMP on an audio track opens
| the track's ARP page instead (keys.c os_amp_c -> 1); FUNC + AMP while it
| shows (-> 0) goes on to stock's AMP SETUP. Displaced: move.l 4(sp),d0 ;
| moveq #3,d1
        .globl  os_funcpage
os_funcpage:
        moveq   #K_AMP,%d0
        cmpl    4(%sp),%d0
        bne.s   1f
        moveq   #1,%d0
        movel   %d0,-(%sp)
        jsr     os_amp_c
        addql   #4,%sp
        tstl    %d0
        beq.s   1f
        rts
1:      movel   4(%sp),%d0
        moveq   #3,%d1
        jmp     0x400322f6

| ==== OCTASEQ.WORK: STORE's handlers (modules/store, patches/store-octaseq.patch) ====
| The project keeps OCTASEQ's settings (octaseq.c os_p: each track's TYPE and knobs, its record from
| before the type took it, the fingerprint of what OCTASEQ last wrote): OCTASEQ.WORK beside the banks
| (a 16-byte header, 'OSEQ', version, length, CRC-32, then os_p), written with the banks and before the
| project store; OCTASEQ.STRD its copy at the store, copied back at a reload. Read at every project load;
| no file, another version, a wrong length or CRC: every track afresh (octaseq.c os_pst_loaded); build 33's
| (version 1) is read at its own length and moved on to this layout (os_pst_v1). Handlers
| run in the engine task and may clobber every register.
        .text
        .equ    OS_FCOPY,  0x40016388           | (dst path, src path, 0) -> < 0 error
        .equ    OS_MAGIC,  0x4f534551           | 'OSEQ'
        .equ    OS_VER,    2                    | 2: build 34 (MARBLES); 1, build 33's, is read and moved on
        .globl  os_st_loadall_post, os_st_loadmask_post, os_st_newproj, os_st_bankw_post
        .globl  os_st_pstore_pre, os_st_pstore_post, os_st_preload_post

os_st_loadall_post:
os_st_loadmask_post:
        bra.w   os_pst_read

os_st_newproj:
        clr.l   -(%sp)
        jsr     os_pst_loaded
        addq.l  #4,%sp
        rts

os_st_bankw_post:
os_st_pstore_pre:
        bra.w   os_pst_write

os_st_pstore_post:
        lea     OS_WORK,%a0
        lea     OS_STRD,%a1
        bra.w   os_pst_copy

os_st_preload_post:
        lea     OS_STRD,%a0
        lea     OS_WORK,%a1
        bsr.w   os_pst_copy
        bra.w   os_pst_read

| os_pst_copy: a0 = the source's format, a1 = the destination's -> d0 < 0 when the copy failed.
os_pst_copy:
        move.l  %a1,-(%sp)
        lea     os_psrc,%a1
        moveq   #0,%d0
        jsr     store_path
        move.l  (%sp)+,%a0
        lea     os_path,%a1
        moveq   #0,%d0
        jsr     store_path
        clr.l   -(%sp)
        pea     os_psrc
        pea     os_path
        jsr     OS_FCOPY
        lea     12(%sp),%sp
        rts

| os_pst_write -> d0 = 0 when OCTASEQ.WORK holds os_p.
os_pst_write:
        move.l  %d2,-(%sp)
        lea     os_p,%a0
        move.l  os_p_len,%d0
        moveq   #0,%d1
        jsr     store_crc32
        lea     os_hdr,%a0
        move.l  %d0,12(%a0)
        move.l  #OS_MAGIC,(%a0)
        moveq   #OS_VER,%d0
        move.l  %d0,4(%a0)
        move.l  os_p_len,%d0
        move.l  %d0,8(%a0)
        lea     OS_WORK,%a0
        lea     os_path,%a1
        moveq   #0,%d0
        jsr     store_path
        lea     os_path,%a0
        lea     OS_MODE_W,%a1
        lea     os_ctx,%a2
        jsr     store_fopen
        tst.l   %d0
        bmi.w   8f
        lea     os_hdr,%a0
        moveq   #16,%d0
        jsr     store_fwrite
        move.l  %d0,%d2
        lea     os_p,%a0
        move.l  os_p_len,%d0
        jsr     store_fwrite
        subq.l  #1,%d0
        bne.w   7f
        subq.l  #1,%d2
        bne.w   7f
        jsr     store_fclose
        moveq   #0,%d0
        bra.w   9f
7:      jsr     store_fclose
8:      moveq   #-1,%d0
9:      move.l  (%sp)+,%d2
        rts

| os_pst_read: OCTASEQ.WORK into os_p, then os_pst_loaded(1 read whole, 0 not).
os_pst_read:
        lea     OS_WORK,%a0
        lea     os_path,%a1
        moveq   #0,%d0
        jsr     store_path
        lea     os_path,%a0
        lea     OS_MODE_R,%a1
        lea     os_ctx,%a2
        jsr     store_fopen
        tst.l   %d0
        bmi.w   6f                      | no file
        lea     os_hdr,%a0
        moveq   #16,%d0
        jsr     store_fread
        subq.l  #1,%d0
        bne.w   7f
        lea     os_hdr,%a0
        move.l  (%a0),%d0
        cmpi.l  #OS_MAGIC,%d0
        bne.w   7f
        move.l  os_p_len,%d0
        moveq   #OS_VER,%d1
        cmp.l   4(%a0),%d1
        beq.s   1f
        move.l  os_p1_len,%d0           | build 33's version 1: its own length
        moveq   #1,%d1
        cmp.l   4(%a0),%d1
        bne.w   7f
1:      cmp.l   8(%a0),%d0
        bne.w   7f
        move.l  %d0,os_rlen
        lea     os_p,%a0
        jsr     store_fread
        subq.l  #1,%d0
        bne.w   7f
        jsr     store_fclose
        lea     os_p,%a0
        move.l  os_rlen,%d0
        moveq   #0,%d1
        jsr     store_crc32
        cmp.l   os_hdr+12,%d0
        bne.w   6f
        moveq   #1,%d0
        cmp.l   os_hdr+4,%d0
        bne.s   2f
        jsr     os_pst_v1               | moved on to this layout
2:      pea     1
        bra.w   5f
7:      jsr     store_fclose
6:      clr.l   -(%sp)
5:      jsr     os_pst_loaded
        addq.l  #4,%sp
        rts

OS_WORK:    .asciz "%s/octaseq.work"
OS_STRD:    .asciz "%s/octaseq.strd"
OS_MODE_R:  .asciz "r"
OS_MODE_W:  .asciz "w"
        .balign 4
        .data
os_hdr:     .space 16
os_rlen:    .long 0
os_ctx:     .space 4120                 | STORE_CTX
os_path:    .space 260
os_psrc:    .space 260
        .text

| os_sc_track(MIDI track 0..7) -> SCALES' sc_track: ID << 4 | tonic, -1 for KEY OFF (C call; sc_track keeps
| d2-d7/a2-a6).
        .globl  os_sc_track
os_sc_track:
        move.l  4(%sp),%d0
        jmp     sc_track
