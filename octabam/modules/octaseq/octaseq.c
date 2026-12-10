/* SPDX-License-Identifier: GPL-3.0-or-later
 * OCTASEQ for the Octatrack MKII (OS 1.40C): the sequencer types' half. By Robbie.
 *
 * octaseq.s opens and closes the page (TRACK + SRC), keeps the key layer and calls in here to draw,
 * for the knobs and for LEFT, RIGHT, YES, NO and the trig keys.
 *
 * The types are DIGISEQ for Digitakt's (their engines unchanged: euc_hit, euc_accent, tur_shift,
 * tur_fires, grd_level, grd_hit, quantise, xorshift). The Octatrack's own sequencer plays them:
 * OCTASEQ runs the type over the track's length and writes the result into the track's trigs as you
 * turn, so you hear each change at once. Choosing a type keeps a copy of the track's trigs and locks;
 * TYPE back to OFF puts them back; YES (PRINT) keeps the trigs and lets go of the track; FUNC + YES
 * rolls a new one (TURING's register, GRIDS' CHAOS). Notes are PLAYBACK PTCH locks, levels AMP VOL
 * locks, both from the Part's values.
 *
 *   EUCLID  (0.2) hits spread over STEPS, ROT, ACC accents (AROT), AVOL, ANOT
 *   TURING  (0.3) a 16-bit register looping over STEPS, flipping by CHANGE; FILL, RANGE, SCALE, SPREAD
 *   GRIDS   (0.3) Mutable Instruments Grids' drum map: PART at X, Y, FILL, CHAOS, AVOL
 *   SNAKE   (0.4) eight cells walked along SHAPE's path; each cell's NOTE, VOL, GATE
 *   185     (0.4) eight stages of PULSES; MODE OFF, ONE, ALL (every DIV-th pulse), HOLD (as ONE)
 *   SHADE   (build 9) an acid line, inspired by ACDGEN; its SHIFTER (build 13)
 *   MARBLES (build 34) random notes and rhythm with a memory (DEJAVU), after Mutable Instruments Marbles
 *           and LIVESEQ's: a loop of STEPS whose steps each keep what they last played
 *
 * SETUP is page 1, the type's pages follow. SRC held is DIGISEQ's TRIG (build 34): SRC + YES randomises
 * the page (DIGISEQ's rules), SRC + NO undoes it, SRC + FUNC + REC prints; TRIG 1-8 pick SNAKE's cell or
 * 185's stage.
 *
 * No library calls, no .bss: every static is initialised.
 */
#include <stdint.h>
#include "grids_map.h"

#define CLEAR     ((void (*)(void *))0x40035624)
#define TEXT      ((void (*)(const void *, void *, int, int, int, const char *))0x40012bd8)
#define TWIDTH    ((int (*)(const void *, int, const char *))0x40012f30)
#define TOAST     ((void (*)(const char *, int))0x4005a2b8)
#define TIMER     ((int (*)(uint32_t, void (*)(void)))0x40031a0c)  /* soft timer, ~8.3 ms ticks */
#define NOTIFY    ((void (*)(void))0x40027e00)
#define LOCK_COLL ((void (*)(void))0x400339d8)
#define FONT      ((const void *)0x400ba876)
#define SCRDIRTY  (*(volatile int32_t *)0x46c7c72c)
#define FUNC_HELD (*(volatile int32_t *)0x46c7dd26)
#define MIDI_MODE (*(volatile int32_t *)0x80000012)   /* a long: 1 in MIDI mode (stock tests it with tst.l) */
#define DBPTR     (*(uint8_t *volatile *)0x46c82456)  /* the current bank in RAM */
#define UI_PTN    (*(volatile uint8_t *)0x100b14d0)
#define UI_PART   (*(volatile uint8_t *)0x100b14cf)
#define CUR_BANK  (*(volatile uint8_t *)0x80000002)
#define ENTROPY   (*(volatile uint32_t *)0x80001814)  /* tempo counter: a random seed (SEQ's, RND NAME's) */
#define MIRROR    ((uint8_t *)0x1001614e)             /* the current bank's patterns, battery-backed */
#define DIRTY_G   (*(volatile int32_t *)0x100f8598)

#define PTN_STR   0x8ed8
#define TRK_STR   0x91a
#define PAT_LEN   0x8e53
#define PAT_PER   0x8e55
#define TRK_LEN   0x50
#define MASK_TL   0x10
#define MASK_SL   0x48                             /* the slide trigs (trig, trigless, lock, one-shot, recorder x4, swing, slide) */
#define LOCK0     0x59
#define DIRTY_OFF 0x9b332
#define PART_STR  6322
#define MACH_OFF  0x8eda2
#define PLAY_OFF  0x8edaa                            /* + t*30 + machine*6: PLAYBACK page 1 */
#define AMP_OFF   0x8eea0                            /* + t*24: AMP page 1 (ATK HOLD REL VOL ...) */
#define FLAT_PTCH 0
#define FLAT_VOL  15
#define FLAT_STRT 1
#define FLAT_HOLD 13                                  /* AMP HOLD, in sequencer steps (0x400d18d0's names) */

#define WINW 109
#define WINH 64

extern void *os_win;                    /* octaseq.s */
extern int32_t os_track;
extern void os_close(void);

/* ---- the settings ------------------------------------------------------------------------------- */
enum { T_OFF, T_EUCLID, T_TURING, T_GRIDS, T_SNAKE, T_185, T_SHADE, T_MARBLES, NTYPES };
static const char *const type_names[NTYPES] = { "OFF", "EUCLID", "TURING", "GRIDS", "SNAKE", "185", "SHADE",
                                                "MARBLES" };

/* every setting a track has; the C_ and Q_ ones are the selected cell's or stage's */
enum {
    S_TYPE, S_CLOCK, S_NOTE, S_VOL,                                     /* shared (SETUP) */
    U_STEPS, U_HITS, U_ROT, U_ACC, U_AROT, U_AVOL, U_ANOT,              /* EUCLID */
    R_STEPS, R_CHG, R_FILL, R_RANGE, R_SCALE, R_SPREAD,                 /* TURING */
    G_PART, G_X, G_Y, G_FILL, G_CHAOS, G_AVOL,                          /* GRIDS */
    N_SHAPE, N_DIR, N_STEPS, N_SCALE, N_RANGE, N_SHIFT,                 /* SNAKE: PATH */
    P_DIR, P_STAGES, P_SHIFT, P_SCALE, P_RANGE,                         /* 185: ROUTE */
    H_STEPS, H_FILL, H_SLIDE, H_ACC, H_OCT, H_AVOL,                     /* SHADE: SHADE */
    W_STYLE, W_VARY, W_SCALE, W_RANGE, W_SHIFT,                         /* SHADE: STYLE */
    J_P1, J_P2, J_P3, J_P4, J_LEN, J_EVERY,                             /* SHADE: SHIFTER (ACDGEN's) */
    A_MODE, A_SPD, A_RNG, A_RPT, A_WALK, A_HOLD,                        /* ARP (FUNC + AMP; WALK kept 0) */
    M_STEPS, M_DEJA, M_FILL, M_RANGE, M_BIAS, M_SPREAD, M_LOCK, M_SLIDE, /* MARBLES (build 34) */
    NSETS,
    C_CELL = NSETS, C_NOTE, C_VOL, C_GATE,                              /* SNAKE: the cell */
    Q_SEL, Q_PITCH, Q_PULSES, Q_MODE, Q_DIV, Q_VOL,                     /* 185: the stage */
    X_NEW,                                                              /* SHADE: click F for a new line */
    G_KEY,                                                              /* ARP page F: the track's KEY (in the Part) */
    NALL
};
enum { K_NUM, K_SIGNED, K_LEVEL, K_TYPE, K_CLOCK, K_SCALE, K_PART, K_PCT, K_SHAPE, K_DIR, K_ONOFF,
       K_MODE, K_ONE, K_STYLE, K_EVERY, K_CLICK, K_AMODE, K_SPD, K_KEY, K_LOCK };
struct setdef { const char *lab; int8_t min, max, def; uint8_t kind; };
static const struct setdef sd[NALL] = {
    {"TYPE", 0, NTYPES - 1, T_OFF, K_TYPE}, {"CLOCK", 0, 3, 0, K_CLOCK},
    {"NOTE", -24, 24, 0, K_SIGNED}, {"VOL", -64, 63, -16, K_LEVEL},
    {"STEPS", 1, 16, 16, K_NUM}, {"HITS", 0, 16, 5, K_NUM}, {"ROT", 0, 15, 0, K_NUM},
    {"ACC", 0, 16, 2, K_NUM}, {"AROT", 0, 15, 0, K_NUM}, {"AVOL", -64, 63, 0, K_LEVEL},
    {"ANOT", -24, 24, 0, K_SIGNED},
    {"STEPS", 2, 16, 8, K_NUM}, {"CHANGE", 0, 100, 10, K_PCT}, {"FILL", 0, 100, 75, K_PCT},
    {"RANGE", 1, 48, 12, K_NUM}, {"SCALE", 0, 0, 0, K_NUM}, {"V-SPAN", 0, 63, 16, K_NUM},
    {"PART", 0, 2, 0, K_PART}, {"X", 0, 127, 64, K_NUM}, {"Y", 0, 127, 64, K_NUM},
    {"FILL", 0, 127, 64, K_NUM}, {"CHAOS", 0, 127, 0, K_NUM}, {"AVOL", -64, 63, 0, K_LEVEL},
    {"SHAPE", 0, 6, 1, K_SHAPE}, {"DIR", 0, 4, 0, K_DIR}, {"STEPS", 1, 8, 8, K_NUM},
    {"SCALE", 0, 0, 0, K_NUM}, {"RANGE", 1, 24, 12, K_NUM}, {"SHIFT", 0, 7, 0, K_NUM},
    {"DIR", 0, 4, 0, K_DIR}, {"STAGES", 1, 8, 8, K_NUM}, {"SHIFT", 0, 7, 0, K_NUM},
    {"SCALE", 0, 0, 0, K_NUM}, {"RANGE", 1, 24, 12, K_NUM},
    {"STEPS", 1, 32, 16, K_NUM}, {"FILL", 0, 100, 70, K_PCT}, {"SLIDE", 0, 100, 25, K_PCT},
    {"ACCENT", 0, 100, 30, K_PCT}, {"OCTAVE", 0, 100, 20, K_PCT}, {"AVOL", -64, 63, 0, K_LEVEL},
    {"STYLE", 0, 5, 5, K_STYLE}, {"VARY", 0, 100, 25, K_PCT}, {"SCALE", 0, 0, 0, K_NUM},
    {"RANGE", 2, 15, 7, K_NUM}, {"SHIFT", 0, 31, 0, K_NUM},
    {"1ST", -12, 12, 0, K_SIGNED}, {"2ND", -12, 12, 0, K_SIGNED}, {"3RD", -12, 12, 0, K_SIGNED},
    {"4TH", -12, 12, 0, K_SIGNED}, {"STEPS", 1, 4, 4, K_NUM}, {"EVERY", 0, 2, 0, K_EVERY},
    {"MODE", 0, 11, 0, K_AMODE}, {"SPEED", 0, 5, 0, K_SPD}, {"RANGE", 1, 4, 1, K_NUM},
    {"REPEAT", 1, 4, 1, K_NUM}, {"WALK", -12, 12, 0, K_SIGNED}, {"HOLD", 0, 1, 0, K_ONOFF},
    {"STEPS", 1, 16, 8, K_NUM}, {"DEJAVU", 0, 100, 50, K_PCT}, {"FILL", 0, 100, 75, K_PCT},
    {"RANGE", 1, 36, 12, K_NUM}, {"N-BIAS", 0, 100, 50, K_PCT}, {"N-SPAN", 0, 100, 50, K_PCT},
    {"LOCK", 0, 2, 2, K_LOCK}, {"SLIDE", 0, 100, 0, K_PCT},
    {"CELL", 0, 7, 0, K_ONE}, {"NOTE", -24, 24, 0, K_SIGNED}, {"VOL", -64, 63, 0, K_SIGNED},
    {"GATE", 0, 1, 1, K_ONOFF},
    {"STAGE", 0, 7, 0, K_ONE}, {"PITCH", -24, 24, 0, K_SIGNED}, {"PULSES", 1, 8, 1, K_NUM},
    {"MODE", 0, 3, 1, K_MODE}, {"DIV", 1, 4, 1, K_NUM}, {"VOL", -64, 63, 0, K_SIGNED},
    {"NEW", 0, 0, 0, K_CLICK},
    {"KEY", 0, 12, 0, K_KEY},
};

/* the pages: SETUP first (as on the Digitakt), then the type's */
struct page { const char *name; int8_t id[6]; };
#define SETUP_PG(x) { "SETUP", { S_TYPE, S_NOTE, x, S_VOL, S_CLOCK, -1 } }
#define SETUP_PG2(x, y) { "SETUP", { S_TYPE, S_NOTE, x, S_VOL, S_CLOCK, y } }
static const struct page pg_off[1] = { SETUP_PG(-1) };
static const struct page pg_euc[2] = { SETUP_PG(U_ANOT), { "EUCLID", { U_STEPS, U_HITS, U_ROT, U_ACC, U_AROT, U_AVOL } } };
static const struct page pg_tur[2] = { SETUP_PG(-1), { "TURING", { R_STEPS, R_CHG, R_FILL, R_RANGE, -1, R_SPREAD } } };
static const struct page pg_grd[2] = { SETUP_PG(-1), { "GRIDS", { G_PART, G_X, G_Y, G_FILL, G_CHAOS, G_AVOL } } };
static const struct page pg_snk[3] = { SETUP_PG(-1), { "PATH", { N_SHAPE, N_DIR, N_STEPS, -1, N_RANGE, N_SHIFT } },
                                       { "CELLS", { C_CELL, C_NOTE, C_VOL, C_GATE, -1, -1 } } };
static const struct page pg_185[3] = { SETUP_PG(-1), { "ROUTE", { P_DIR, P_STAGES, P_SHIFT, -1, P_RANGE, -1 } },
                                       { "STAGE", { Q_SEL, Q_PITCH, Q_PULSES, Q_MODE, Q_DIV, Q_VOL } } };
static const struct page pg_shd[4] = { SETUP_PG(-1), { "SHADE", { H_STEPS, H_FILL, H_SLIDE, H_ACC, H_OCT, H_AVOL } },
                                       { "STYLE", { W_STYLE, W_VARY, -1, W_RANGE, W_SHIFT, X_NEW } },
                                       { "SHIFTER", { J_P1, J_P2, J_P3, J_P4, J_LEN, J_EVERY } } };
/* MARBLES: the page as TURING's (STEPS, how much it changes, FILL, RANGE, then where the notes lean and how
 * widely they spread); what DEJAVU keeps (LOCK) and the slides on SETUP's free C and F */
static const struct page pg_mrb[2] = { SETUP_PG2(M_LOCK, M_SLIDE),
                                       { "MARBLES", { M_STEPS, M_DEJA, M_FILL, M_RANGE, M_BIAS, M_SPREAD } } };
static const struct page *const pages[NTYPES] = { pg_off, pg_euc, pg_tur, pg_grd, pg_snk, pg_185, pg_shd, pg_mrb };
static const int8_t npages[NTYPES] = { 1, 2, 2, 2, 3, 3, 4, 2 };
static const char *const lock_names[3] = { "NOTES", "RHYTHM", "BOTH" };
/* FUNC + AMP on an audio track: the track's arp and KEY (os_arpv while it is shown) */
static const struct page pg_arpv = { "ARP", { A_MODE, A_SPD, A_RNG, A_RPT, A_HOLD, G_KEY } };
int32_t os_arpv = 0;

static const uint8_t clock_steps[4] = { 1, 2, 4, 8 };
static const char *const clock_names[4] = { "1X", "1/2", "1/4", "1/8" };
static const char *const root_names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char *const amode_names[12] = {
    "OFF", "UP", "DOWN", "UP-DN", "UP+DN", "CONV", "DIV", "PINKY", "THUMB", "ORDER", "RAND", "SHUF"
};
static const char *const spd_names[6] = { "1/16", "1/8", "3/16", "1/4", "1/2", "1/1" };
static const uint8_t spd_steps[6] = { 1, 2, 3, 4, 8, 16 };

/* the CHROMATIC keys' octave (FUNC + LEFT / RIGHT), 0-3, every track */
static int8_t kb_oct = 0;

/* A track's KEY (FUNC + AMP's ARP page, knob F; turned: OFF, C .. B; pushed: SCALES' chooser): in the Part,
 * NEIGHBOR's unused PLAYBACK column after SLICER's signature (Part + 0x3c + 30t: +3 the tonic + 1, 0 OFF;
 * +4 the scale's ID in SCALES' catalogue, 0 = 1 IONIAN), both copies (MACHINES' sign_one), so it saves and
 * reloads with the Part as stock's settings do. */
#define KEY_AT      (0x8ed80 + 0x3c)
#define SRAM_PART   0x100a4eceu
extern uint32_t kb_sc_mask(uint32_t id);
static int key_tonic1(int t) { return t < 0 || t > 7 ? 0 : (DBPTR + UI_PART * PART_STR + KEY_AT + 30 * t)[3]; }
static int key_id(int t) { int i = (DBPTR + UI_PART * PART_STR + KEY_AT + 30 * t)[4]; return i ? i : 1; }
static void key_put(int t, int tonic1, int id)
{
    uint8_t *w = DBPTR + UI_PART * PART_STR + KEY_AT + 30 * t;
    volatile uint8_t *b = (volatile uint8_t *)(uintptr_t)(SRAM_PART + UI_PART * PART_STR + 0x3c + 30 * t);
    w[3] = b[3] = (uint8_t)tonic1;
    w[4] = b[4] = (uint8_t)id;
}
#define M_REC0  0x48d0
#define M_STR   0x8b0
#define M_TLEN  0x28
#define M_LOCK0 0x30
#define M_P1    0x8f162                                /* Part + this + 0x20 t: a MIDI track's page 1 */
#define MF_NOTE 0
#define MF_VEL  1
#define MF_LEN  2
extern int32_t os_sc_track(int32_t t);          /* octaseq.s: SCALES' sc_track, ID << 4 | tonic, -1 KEY OFF */
static int midi_base(int t)                     /* a MIDI track's own NOTE (its PTCH, as it were); 0 audio */
{
    return t >= 8 && t < 16 ? (DBPTR + UI_PART * PART_STR + M_P1 + 0x20 * (t - 8))[MF_NOTE] : 0;
}
/* the track's scale: its pitch classes above the tonic (bit d = d semitones up), 0 for KEY OFF. A MIDI track's
 * KEY is ARP SETUP's (SCALES) */
static unsigned track_key(int t, int *tonic)
{
    int k1 = key_tonic1(t);
    unsigned m;
    if (t >= 8) {
        int32_t r = os_sc_track(t - 8);
        if (r < 0)
            return 0;
        m = kb_sc_mask((uint32_t)r >> 4) & 0xfff;
        if (!(m & 1))
            m = kb_sc_mask(1) & 0xfff;
        *tonic = (int)(r & 15);
        return m;
    }
    if (k1 < 1 || k1 > 12)
        return 0;
    m = kb_sc_mask((uint32_t)key_id(t)) & 0xfff;
    if (!(m & 1))
        m = kb_sc_mask(1) & 0xfff;
    *tonic = k1 - 1;
    return m;
}
static int slice_notes(int t);
static void kb_key_text(char *b, int t);
static const char *const part_names[3] = { "BD", "SD", "HH" };
#define SHAPES 7
static const uint8_t shapes[SHAPES][8] = {
    {0, 1, 2, 3, 4, 5, 6, 7}, {0, 1, 2, 3, 7, 6, 5, 4}, {0, 4, 1, 5, 2, 6, 3, 7}, {0, 4, 5, 1, 2, 6, 7, 3},
    {0, 5, 2, 7, 4, 1, 6, 3}, {0, 3, 7, 4, 1, 2, 6, 5}, {0, 6, 1, 7, 2, 4, 3, 5},
};
static const char *const shape_names[SHAPES] = { "ROWS", "SNAKE", "COLS", "ZIGZAG", "DIAG", "CORNER", "HOP" };
enum { D_FWD, D_BWD, D_FB, D_BF, D_RND };
static const char *const dir_names[5] = { "FWD", "BWD", "F/B", "B/F", "RND" };
enum { M_OFF, M_ONE, M_ALL, M_HOLD };
#define GSTYLES 6
enum { GS_FLOOR, GS_FIFTH, GS_UP, GS_DOWN, GS_ARP, GS_LEAD };
static const char *const style_names[GSTYLES] = { "FLOOR", "FIFTH", "UP", "DOWN", "ARP", "LEAD" };
#define GHO_STEPS 32
enum { HS_NOTE, HS_FILL, HS_SLIDE, HS_ACC, HS_OCT, NHSEEDS };
static const char *const mode_names[4] = { "OFF", "ONE", "ALL", "HOLD" };

struct trk {
    int8_t v[NSETS];
    int8_t page;                        /* 0 SETUP, then the type's */
    int8_t held;                        /* a copy of the track's record is kept */
    uint8_t bank, ptn;                  /* where it came from */
    uint16_t reg;                       /* TURING's register */
    uint32_t seed;                      /* the types' random numbers */
    int8_t sel;                         /* SNAKE's cell, 185's stage */
    uint8_t gate;                       /* SNAKE: bit c, cell c plays */
    int8_t cnote[8], cvol[8];           /* SNAKE's cells */
    int8_t spitch[8], svol[8];          /* 185's stages */
    uint8_t spulses[8], smode[8], sdiv[8];
    uint8_t hseed[GHO_STEPS][NHSEEDS];  /* SHADE: each step's own random values (a new SHADE draws new ones) */
};
/* What the project keeps (build 33): every track's settings, its record from before its type took it, and a
 * fingerprint of what OCTASEQ last wrote there -- one block, OCTASEQ.WORK beside the banks (octaseq.s, STORE's
 * handlers). */
struct os_pst {
    struct trk t[16];                   /* 0-7 the audio tracks T1-T8, 8-15 the MIDI tracks M1-M8 */
    uint32_t hash[16];                  /* what OCTASEQ last wrote to each track (trac_hash) */
    uint8_t keep[16][TRK_STR];          /* each track's record before a type took it (a MIDI one is shorter) */
};
struct os_pst os_p = {{{{0}, 0, 0, 0, 0, 0, 0, 0, 0, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {{0}}}}, {0}, {{0}}};
const uint32_t os_p_len = sizeof(struct os_pst);
/* build 33's block (version 1): the same, before MARBLES' eight settings joined v[] */
#define NSETS_V1 M_STEPS
struct trk1 {
    int8_t v[NSETS_V1];
    int8_t page, held;
    uint8_t bank, ptn;
    uint16_t reg;
    uint32_t seed;
    int8_t sel;
    uint8_t gate;
    int8_t cnote[8], cvol[8];
    int8_t spitch[8], svol[8];
    uint8_t spulses[8], smode[8], sdiv[8];
    uint8_t hseed[GHO_STEPS][NHSEEDS];
};
struct os_pst1 { struct trk1 t[16]; uint32_t hash[16]; uint8_t keep[16][TRK_STR]; };
const uint32_t os_p1_len = sizeof(struct os_pst1);
#define os_t    (os_p.t)
#define os_keep (os_p.keep)
#define os_hash (os_p.hash)
static struct trk os_undo = {{0}, 0, 0, 0, 0, 0, 0, 0, 0, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {{0}}};
static int32_t os_undo_t = -1;
static int32_t os_ready = 0;
static uint32_t ui_rnd = 0x1234567UL;

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void gho_seed(struct trk *k, uint32_t seed)      /* new random values for every SHADE step */
{
    int i, j;
    for (i = 0; i < GHO_STEPS; i++)
        for (j = 0; j < NHSEEDS; j++) {
            seed = seed * 1103515245UL + 12345UL;
            k->hseed[i][j] = (uint8_t)(seed >> 16);
        }
}

static void defaults(void)
{
    static const int8_t snk_notes[8] = { 0, 3, 7, 10, 12, 10, 7, 3 };
    static const int8_t st_p[8] = { 0, 7, 12, 10, 3, 5, 7, 0 };
    static const uint8_t st_l[8] = { 1, 1, 2, 1, 4, 1, 2, 1 };
    static const uint8_t st_m[8] = { M_ONE, M_ONE, M_ALL, M_ONE, M_HOLD, M_OFF, M_ONE, M_ONE };
    int t, c;
    if (os_ready)
        return;
    for (t = 0; t < 16; t++) {
        struct trk *k = &os_t[t];
        for (c = 0; c < NSETS; c++)
            k->v[c] = sd[c].def;
        k->page = 0;
        k->reg = 0x9a35;
        k->seed = 0x2545f491UL + (uint32_t)t * 0x9e3779b9UL;
        k->gate = 0xff;
        for (c = 0; c < 8; c++) {
            k->cnote[c] = snk_notes[c];
            k->cvol[c] = 0;
            k->spitch[c] = st_p[c];
            k->svol[c] = 0;
            k->spulses[c] = st_l[c];
            k->smode[c] = st_m[c];
            k->sdiv[c] = 1;
        }
        gho_seed(k, 0x5eed0000UL + 7919UL * (uint32_t)t);
    }
    os_ready = 1;
}

static int getv(const struct trk *k, int c)
{
    int s = k->sel & 7;
    switch (c) {
    case C_CELL: case Q_SEL: return s;
    case C_NOTE:   return k->cnote[s];
    case C_VOL:    return k->cvol[s];
    case C_GATE:   return (k->gate >> s) & 1;
    case Q_PITCH:  return k->spitch[s];
    case Q_PULSES: return k->spulses[s];
    case Q_MODE:   return k->smode[s];
    case Q_DIV:    return k->sdiv[s];
    case Q_VOL:    return k->svol[s];
    case G_KEY:    return key_tonic1((int)(k - os_t));
    default:       return (unsigned)c < NSETS ? k->v[c] : 0;
    }
}
static void putv(struct trk *k, int c, int v)
{
    int s = k->sel & 7;
    switch (c) {
    case C_CELL: case Q_SEL: k->sel = (int8_t)v; break;
    case C_NOTE:   k->cnote[s] = (int8_t)v; break;
    case C_VOL:    k->cvol[s] = (int8_t)v; break;
    case C_GATE:   k->gate = (uint8_t)(v ? k->gate | (1u << s) : k->gate & ~(1u << s)); break;
    case Q_PITCH:  k->spitch[s] = (int8_t)v; break;
    case Q_PULSES: k->spulses[s] = (uint8_t)v; break;
    case Q_MODE:   k->smode[s] = (uint8_t)v; break;
    case Q_DIV:    k->sdiv[s] = (uint8_t)v; break;
    case Q_VOL:    k->svol[s] = (int8_t)v; break;
    case G_KEY:    key_put((int)(k - os_t), v, key_id((int)(k - os_t))); break;
    default:       if ((unsigned)c < NSETS) k->v[c] = (int8_t)v; break;
    }
}

static int set_hi(const int8_t *u, int c)      /* ranges that hang on others */
{
    switch (c) {
    case U_HITS: return u[U_STEPS];
    case U_ROT:  return u[U_STEPS] - 1;
    case U_ACC:  return u[U_HITS];
    case U_AROT: return u[U_HITS] > 0 ? u[U_HITS] - 1 : 0;
    default:     return sd[c].max;
    }
}
static void sets_check(int8_t *u)
{
    int c;
    for (c = 0; c < NSETS; c++)
        u[c] = (int8_t)clampi(u[c], sd[c].min, set_hi(u, c));
}

/* ---- the engines: DIGISEQ for Digitakt's, unchanged ------------------------------------------- */
static uint32_t xorshift(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x ? x : 0x2545f491UL;
    return *s;
}

static int quantise(int t, int note)      /* down to the nearest note of the track's KEY (OFF: as it is) */
{
    int i, deg, root = 0, b = midi_base(t);  /* a MIDI track's notes are its NOTE + these: snapped as sounding */
    unsigned m = track_key(t, &root);
    if (!m || slice_notes(t))
        return note;
    for (i = 0; i < 12; i++) {
        deg = (note + b - root - i) % 12;
        if (deg < 0)
            deg += 12;
        if ((m >> deg) & 1)
            return note - i;
    }
    return note;
}

static int euc_hit(const int8_t *u, int i)      /* -1 a rest, else the hit's number */
{
    int n = u[U_STEPS], k = u[U_HITS], j;
    if (n < 1 || n > 16) n = 16;
    if (k < 1)
        return -1;
    if (k > n)
        k = n;
    j = (i - u[U_ROT]) % n;
    if (j < 0)
        j += n;
    return (j * k) % n < k ? (j * k) / n : -1;
}
static int euc_accent(const int8_t *u, int hit)
{
    int k = u[U_HITS], a = u[U_ACC], r;
    if (hit < 0 || a < 1 || k < 1)
        return 0;
    if (a > k)
        a = k;
    r = (hit - u[U_AROT]) % k;
    if (r < 0)
        r += k;
    return (r * a) % k < a;
}

static uint16_t tur_shift(const int8_t *u, uint16_t reg, uint32_t *rnd)
{
    int n = u[R_STEPS] < 2 || u[R_STEPS] > 16 ? 16 : u[R_STEPS];
    int out = (reg >> (n - 1)) & 1;
    if (u[R_CHG] && (int)(xorshift(rnd) % 100UL) < u[R_CHG])
        out ^= 1;
    return (uint16_t)((reg << 1) | out);
}
static int tur_fires(const int8_t *u, uint16_t reg) { return ((((reg >> 4) & 0xff) * 100) >> 8) < u[R_FILL]; }

static int grd_level(const int8_t *u, int step)
{
    int x = u[G_X] << 1, y = u[G_Y] << 1;     /* 0-254 */
    int i = x >> 6, j = y >> 6, xx = (x << 2) & 0xff, yy = (y << 2) & 0xff;
    int off = (u[G_PART] % 3) * 32 + (step & 31);
    int a = grids_map[5 * i + j][off], b = grids_map[5 * (i + 1) + j][off];
    int c = grids_map[5 * i + j + 1][off], d = grids_map[5 * (i + 1) + j + 1][off];
    int ab = a + (((b - a) * xx) >> 8), cd = c + (((d - c) * xx) >> 8);
    return ab + (((cd - ab) * yy) >> 8);
}
static int grd_hit(const int8_t *u, int step, int pert)  /* 0 a rest, 1 a hit, 2 accented */
{
    int level = grd_level(u, step);
    level = level < 255 - pert ? level + pert : 255;
    if (level <= 255 - (u[G_FILL] << 1))
        return 0;
    return level > 192 ? 2 : 1;
}

/* SHADE (DIGISEQ 0.13's, for the Digitakt): an acid line, inspired by Spektro Audio's ACDGEN. Each of its 32
 * steps keeps its own random values (seeds): the note's, FILL's, SLIDE's, ACCENT's and OCTAVE's; those knobs
 * are thresholds on them, so turning one adds or takes away notes, slides, accents and octaves one by one. A
 * new SHADE (PAGE + YES on its page) draws new seeds. The melody: a short motif (4 or 8 steps) in STYLE's shape,
 * in SCALE from NOTE over RANGE scale steps, repeated to STEPS with VARY changing a few notes each time round;
 * downbeats are likelier to play. A slide is an Octatrack slide trig: the pitch glides to the next note. */
struct gline { int8_t semi[GHO_STEPS]; uint8_t flag[GHO_STEPS]; };   /* flag: 1 plays, 2 slides on, 4 accent */
static struct gline gl_line = { {0}, {0} };

static int gho_steps(const int8_t *u) { return u[H_STEPS] < 1 || u[H_STEPS] > GHO_STEPS ? 16 : u[H_STEPS]; }
static int pct(int r) { return (r * 100) >> 8; }

static void gho_line(const struct trk *k, struct gline *L)
{
    const int8_t *u = k->v;
    int n = gho_steps(u), rng = u[W_RANGE], tones[12], nt = 0, i, j, m;
    int fifth = 0, third = 0, sev = 0, bf = 99, bt = 99, bs = 99, motif, q, d;
    unsigned mask;
    int8_t deg[GHO_STEPS];
    int rt = 0;
    mask = track_key((int)(k - os_t), &rt);    /* the track's KEY, on its tonic; OFF: every semitone */
    if (!mask || slice_notes((int)(k - os_t))) {
        mask = 0xfff;
        rt = 0;
    } else {
        rt = ((rt - midi_base((int)(k - os_t))) % 12 + 12) % 12;   /* a MIDI track: the tonic from its own NOTE */
    }
    if (rng < 2 || rng > 15)
        rng = 7;
    for (i = 0; i < 12; i++)
        if ((mask >> i) & 1)
            tones[nt++] = i;
    for (i = 0; i < nt; i++) {              /* the scale's nearest to a fifth, a third and a seventh */
        int df = tones[i] > 7 ? tones[i] - 7 : 7 - tones[i];
        int dt = tones[i] == 3 || tones[i] == 4 ? 0 : tones[i] > 3 ? tones[i] - 3 : 3 - tones[i];
        int ds = tones[i] == 10 || tones[i] == 11 ? 0 : tones[i] > 10 ? 1 : 10 - tones[i];
        if (df < bf) { bf = df; fifth = i; }
        if (dt < bt && i > 0) { bt = dt; third = i; }
        if (ds < bs && i > 0) { bs = ds; sev = i; }
    }
    motif = n <= 6 ? n : n <= 12 ? 4 : 8;
    q = k->hseed[0][HS_SLIDE] ^ k->hseed[1][HS_ACC];
    d = 0;
    for (j = 0; j < motif; j++) {           /* the motif, in STYLE's shape */
        int r = k->hseed[j][HS_NOTE];
        switch (u[W_STYLE]) {
        case GS_FLOOR: {                    /* mostly the root, now and then its neighbours */
            static const int8_t pick[8] = { 0, 0, 0, 0, 1, 2, 3, 4 };
            int c = pick[r >> 5];
            d = j == 0 ? 0 : c == 1 ? fifth : c == 2 ? third : c == 3 ? 1 : c == 4 ? nt : 0;
            break;
        }
        case GS_FIFTH:                      /* root and fifth, an octave now and then */
            d = (j & 1) == 0 ? (r > 210 ? nt : 0) : (r < 170 ? fifth : r < 220 ? nt : third);
            break;
        case GS_UP:                         /* climbing runs */
            d = (j * (1 + (q & 1))) % rng;
            break;
        case GS_DOWN:                       /* falling runs */
            d = rng - 1 - (j * (1 + (q & 1))) % rng;
            break;
        case GS_ARP: {                      /* the chord: root, third, fifth, seventh */
            static const uint8_t updn[6] = { 0, 1, 2, 3, 2, 1 };
            int ct[4], kk = q % 3;
            ct[0] = 0; ct[1] = third; ct[2] = fifth; ct[3] = sev;
            d = ct[kk == 0 ? j & 3 : kk == 1 ? 3 - (j & 3) : updn[j % 6]];
            if (r > 225)
                d += nt;
            break;
        }
        default:                            /* LEAD: a walk, mostly in steps, home at the end */
            if (j == 0)
                d = 0;
            else if (j == motif - 1 && r < 128)
                d = r < 80 ? 0 : fifth;
            else if (r < 64)
                ;
            else if (r < 128)
                d += 1;
            else if (r < 176)
                d -= 1;
            else if (r < 204)
                d += 2;
            else if (r < 228)
                d -= 2;
            else
                d = r & 1 ? fifth : 0;
            break;
        }
        if (d < 0)
            d = -d;
        if (d > rng - 1)
            d = rng - 1;
        deg[j] = (int8_t)d;
    }
    for (i = motif; i < n; i++) {           /* the motif again, VARY changing a few notes */
        int r = k->hseed[i][HS_NOTE];
        d = deg[i % motif];
        if (pct(r) < u[W_VARY])
            d += r & 1 ? 1 : -1;
        if (d < 0)
            d = 1;
        if (d > rng - 1)
            d = rng - 2 < 0 ? 0 : rng - 2;
        deg[i] = (int8_t)d;
    }
    for (i = 0; i < n; i++) {               /* notes, and which play, accented, an octave up */
        int f = k->hseed[i][HS_FILL], o = pct(k->hseed[i][HS_OCT]);
        if (i == 0)
            f = 0;
        else if ((i & 3) == 0)
            f = f > 96 ? f - 96 : 0;
        else if ((i & 1) == 0)
            f = f > 32 ? f - 32 : 0;
        m = tones[deg[i] % nt] + 12 * (deg[i] / nt);
        if (o < u[H_OCT])
            m += o * 5 < u[H_OCT] ? 24 : 12;
        L->semi[i] = (int8_t)(m + rt);
        L->flag[i] = (uint8_t)((pct(f) < u[H_FILL] ? 1 : 0) | (pct(k->hseed[i][HS_ACC]) < u[H_ACC] ? 4 : 0));
    }
    for (i = 0; i < n; i++)                 /* a slide: into a next step that plays */
        if (n > 1 && (L->flag[i] & 1) && (L->flag[(i + 1) % n] & 1) &&
            pct(k->hseed[i][HS_SLIDE]) < u[H_SLIDE])
            L->flag[i] |= 2;
}

/* a walk over len places, by a direction: SNAKE's path, 185's stages (DIGISEQ's walk_on, walk_start) */
struct walk { int k, pp; };
static void walk_on(struct walk *w, int dir, int len, uint32_t *rnd)
{
    int k = w->k;
    switch (dir) {
    case D_BWD:
        k = k > 0 ? k - 1 : len - 1;
        break;
    case D_FB:
    case D_BF:
        if (len < 2) {
            k = 0;
            break;
        }
        if (w->pp >= 0) {
            if (k + 1 >= len) { w->pp = -1; k = len - 2; } else k++;
        } else {
            if (k <= 0) { w->pp = 1; k = 1; } else k--;
        }
        break;
    case D_RND:
        k = (int)(xorshift(rnd) % (uint32_t)len);
        break;
    default:
        k = k + 1 < len ? k + 1 : 0;
        break;
    }
    w->k = k >= len ? 0 : k;
}
static void walk_start(struct walk *w, int dir, int len)
{
    if (dir == D_BWD || dir == D_BF) {
        w->k = len - 1;
        w->pp = -1;
    } else {
        w->k = 0;
        w->pp = 1;
    }
}

/* ---- the type, run over the track: what each step does ---------------------------------------- */
#define F_TRIG 1
#define F_ACC  2
#define F_SLIDE 4                               /* an Octatrack slide trig: the pitch glides on */
static uint8_t st_f[64] = {0};          /* F_ bits */
static int8_t st_note[64] = {0};        /* semitones from the Part's PTCH */
static int8_t st_vol[64] = {0};         /* AMP VOL steps from the Part's VOL (0: no lock) */
static uint8_t st_hold[64] = {0};       /* 185's HOLD: the stage's length in steps, 0 none */

/* n sequencer steps -> the AMP HOLD value lasting at most that long (its names: 1.0 at 14, then 16, 8, 4, 2, 1,
 * 1/2 and 1/4 values a step over each octave, 2.0 at 30, 4.0 at 46, 8.0 at 62, 16.0 at 78, 32.0 at 94, 64.0 at 110,
 * 128.0 at 126; 127 is INF) */
static int hold_raw(int n)
{
    if (n <= 1) return 14;
    if (n <= 2) return 30;
    if (n <= 4) return 30 + (n - 2) * 8;
    if (n <= 8) return 46 + (n - 4) * 4;
    if (n <= 16) return 62 + (n - 8) * 2;
    if (n <= 32) return 78 + (n - 16);
    if (n <= 64) return 94 + (n - 32) / 2;
    if (n <= 128) return 110 + (n - 64) / 4;
    return 126;
}

/* MARBLES (build 34; LIVESEQ's, after Mutable Instruments Marbles): a loop of STEPS steps, each keeping a note
 * value and a rhythm value (0-255) -- its memory, drawn from the track's seed, so it saves with the project and
 * FUNC + YES rolls a new one. Each time the loop comes round, each step plays its memory again with DEJAVU's
 * chance, or draws something new into it: 100 a locked loop, 0 new every time, between them a loop that slowly
 * changes. LOCK says what DEJAVU keeps (NOTES, RHYTHM or BOTH); the other is new every time round. A step plays
 * when its rhythm value is under FILL; its note lies in a window SPREAD wide around BIAS (low to high) of RANGE
 * semitones above NOTE, held to the track's KEY. SLIDE: the chance a step glides on into the next (slide trig). */
struct mrb { uint8_t x[16], r[16], sl[16]; };
static void mrb_draw(struct mrb *m, int i, int what, uint32_t *rnd)    /* what: 1 the note, 2 the rhythm */
{
    uint32_t v = xorshift(rnd);
    if (what & 1) {
        m->x[i] = (uint8_t)(v >> 8);
        m->sl[i] = (uint8_t)(v >> 24);
    }
    if (what & 2)
        m->r[i] = (uint8_t)(v >> 16);
}
static void mrb_start(const struct trk *k, struct mrb *m, uint32_t *rnd)
{
    int i;
    *rnd = k->seed ^ 0x6d617262UL;              /* 'marb': its own stream from the track's seed */
    if (!*rnd)
        *rnd = 0x2545f491UL;
    for (i = 0; i < 16; i++)
        mrb_draw(m, i, 3, rnd);
}
static void mrb_round(const int8_t *u, struct mrb *m, uint32_t *rnd)   /* the loop comes round: DEJAVU */
{
    int i, n = clampi(u[M_STEPS], 1, 16), lk = clampi(u[M_LOCK], 0, 2);
    int kept = lk == 0 ? 1 : lk == 1 ? 2 : 3;   /* what DEJAVU keeps: NOTES, RHYTHM, BOTH */
    for (i = 0; i < n; i++) {
        int what = 3 & ~kept;                   /* the other: new every time */
        if ((int)(xorshift(rnd) % 100UL) >= u[M_DEJA])
            what = 3;                           /* not this time: something new */
        if (what)
            mrb_draw(m, i, what, rnd);
    }
}
static int mrb_semis(const int8_t *u, int x)    /* the step's note value -> semitones above NOTE */
{
    int c = (u[M_BIAS] * 255) / 100;
    int w = c + (u[M_SPREAD] * (x - c)) / 100;  /* SPREAD 0: BIAS's note; 100: anywhere in RANGE */
    return (clampi(w, 0, 255) * u[M_RANGE] + 127) / 255;
}

static void run_type(int t, int len)
{
    struct trk *k = &os_t[t];
    const int8_t *u = k->v;
    int div = clock_steps[u[S_CLOCK] & 3], s, pos = 0, pert = 0, pulses = 0, mlast = -1, mwish = 0;
    struct walk w = { 0, 1 };
    struct mrb mm;
    uint16_t reg = k->reg;
    uint32_t rnd = k->seed, mr = 0;
    for (s = 0; s < 64; s++) {
        int pulse = s % div == 0, f = 0, note = u[S_NOTE], vol = u[S_VOL];
        st_hold[s] = 0;
        if (s >= len || u[S_TYPE] == T_OFF) {
            st_f[s] = 0;
            continue;
        }
        if (pulse && s)
            pos++;
        switch (u[S_TYPE]) {
        case T_EUCLID:
            if (pulse) {
                int h = euc_hit(u, pos % u[U_STEPS]);
                if (h >= 0) {
                    f = F_TRIG;
                    if (euc_accent(u, h)) {
                        f |= F_ACC;
                        vol = u[U_AVOL];
                        note += u[U_ANOT];
                    }
                }
            }
            break;
        case T_TURING:
            if (pulse) {
                if (s)
                    reg = tur_shift(u, reg, &rnd);
                if (tur_fires(u, reg)) {
                    f = F_TRIG;
                    note = quantise(t, note + ((reg & 0xff) * u[R_RANGE]) / 255);
                    vol -= (u[R_SPREAD] * ((reg >> 8) & 0xff)) / 255;
                }
            }
            break;
        case T_GRIDS:
            if (pulse) {
                int h;
                if ((pos & 31) == 0)    /* a new time round: CHAOS */
                    pert = (int)((((xorshift(&rnd) >> 8) & 0xff) * (uint32_t)(u[G_CHAOS] >> 1)) >> 8);
                h = grd_hit(u, pos & 31, pert);
                if (h) {
                    f = F_TRIG;
                    if (h > 1) {
                        f |= F_ACC;
                        vol = u[G_AVOL];
                    }
                }
            }
            break;
        case T_SNAKE:                   /* a cell a pulse, along SHAPE's path; GATE off: a rest */
            if (pulse) {
                int n = u[N_STEPS], cell;
                if (!s)
                    walk_start(&w, u[N_DIR], n);
                else
                    walk_on(&w, u[N_DIR], n, &rnd);
                cell = shapes[u[N_SHAPE] % SHAPES][(w.k + u[N_SHIFT]) % n];
                if ((k->gate >> cell) & 1) {
                    f = F_TRIG;
                    note = quantise(t, note + k->cnote[cell]);
                    vol += k->cvol[cell];
                }
            }
            break;
        case T_185:                     /* stages of PULSES pulses; MODE: OFF, ONE, ALL (by DIV), HOLD */
            if (pulse) {
                int n = u[P_STAGES], g, m, d;
                if (!s) {
                    walk_start(&w, u[P_DIR], n);
                    pulses = 0;
                } else if (++pulses >= k->spulses[(w.k + u[P_SHIFT]) & 7]) {
                    pulses = 0;
                    walk_on(&w, u[P_DIR], n, &rnd);
                }
                g = (w.k + u[P_SHIFT]) & 7;
                m = k->smode[g];
                d = k->sdiv[g] < 1 ? 1 : k->sdiv[g];
                if (m == M_ALL ? pulses % d == 0 : m != M_OFF && pulses == 0) {
                    f = F_TRIG;
                    note = quantise(t, note + k->spitch[g]);
                    vol += k->svol[g];
                    if (m == M_HOLD)    /* one note for the whole stage: AMP HOLD locked to its length */
                        st_hold[s] = (uint8_t)clampi(k->spulses[g] * div, 1, 255);
                }
            }
            break;
        case T_SHADE:                   /* the line, a step a pulse, from SHIFT */
            if (pulse) {
                int n = gho_steps(u), i = (pos % n + u[W_SHIFT]) % n, fl;
                int j = ((pos / n) >> clampi(u[J_EVERY], 0, 2)) % clampi(u[J_LEN], 1, 4);   /* the SHIFTER's step */
                if (!s)
                    gho_line(k, &gl_line);
                fl = gl_line.flag[i];
                if (fl & 1) {
                    f = F_TRIG | (fl & 2 ? F_SLIDE : 0);
                    note += gl_line.semi[i] + u[J_P1 + j];
                    if (fl & 4) {
                        f |= F_ACC;
                        vol = u[H_AVOL];
                    }
                }
            }
            break;
        case T_MARBLES:                 /* the memory, a step a pulse; DEJAVU each time round */
            if (pulse) {
                int n = clampi(u[M_STEPS], 1, 16), i = pos % n;
                if (!s)
                    mrb_start(k, &mm, &mr);
                else if (!i)
                    mrb_round(u, &mm, &mr);
                if (pct(mm.r[i]) < u[M_FILL]) {
                    f = F_TRIG;
                    note = quantise(t, note + mrb_semis(u, mm.x[i]));
                    if (mwish && s - mlast == div)
                        st_f[mlast] |= F_SLIDE;  /* the step before glides on into this one */
                    mlast = s;
                    mwish = pct(mm.sl[i]) < u[M_SLIDE];
                } else
                    mwish = 0;
            }
            break;
        default:
            break;
        }
        st_f[s] = (uint8_t)f;
        st_note[s] = (int8_t)clampi(note, -64, 63);
        st_vol[s] = (int8_t)clampi(vol, -128, 127);
    }
}

/* ---- the track's record in the current bank --------------------------------------------------- */
/* A track here is 0-7 for T1-T8 and 8-15 for the MIDI tracks M1-M8 (build 34). A MIDI track's record is
 * pattern + 0x48d0 + 0x8b0 t: the same masks as an audio track's (trig +0, trigless +0x10), its length at
 * +0x28, its step locks at +0x30 + 32 step + flat (NOTE 0, VEL 1, LEN 2, NOT2-4 3-5: the NOTE page). */
static uint32_t rec_off(int t) { return t < 8 ? (uint32_t)t * TRK_STR : M_REC0 + (uint32_t)(t - 8) * M_STR; }
static int rec_len(int t) { return t < 8 ? TRK_STR : M_STR; }
static uint8_t *trac_of(int t, int ptn) { return DBPTR + ptn * PTN_STR + rec_off(t); }

static int track_len(int t)
{
    const uint8_t *p = DBPTR + UI_PTN * PTN_STR;
    int n = p[PAT_PER] ? p[rec_off(t) + (t < 8 ? TRK_LEN : M_TLEN)] : p[PAT_LEN];
    return clampi(n, 1, 64);
}

static void copy(uint8_t *d, const uint8_t *s, int n) { while (n--) *d++ = *s++; }

/* a fingerprint of a track's record (FNV-1a): what OCTASEQ last wrote there, so TYPE OFF only puts its copy
 * back over its own writing, never over a record something else has changed since (a project load, your edits) */
static uint32_t trac_hash(int t, int ptn)
{
    const uint8_t *r = trac_of(t, ptn);
    uint32_t h = 2166136261UL;
    int n = rec_len(t);
    while (n--)
        h = (h ^ *r++) * 16777619UL;
    return h;
}

/* after a write: the battery-backed copy, the edited marks, the LEDs */
static void trac_done(int t, int ptn)
{
    if (t >= 0 && t < 16)
        os_hash[t] = trac_hash(t, ptn);
    copy(MIRROR + ptn * PTN_STR + rec_off(t), trac_of(t, ptn), rec_len(t));
    *(volatile int32_t *)(DBPTR + DIRTY_OFF) = 1;
    DIRTY_G = 1;
    NOTIFY();
    LOCK_COLL();
}

/* the type into the trigs: every step's trig and its PTCH and VOL locks are the type's */
/* a note as a PTCH lock: the Octatrack's PTCH is 5 a semitone (stock's own MIDI and CHROMATIC notes write
 * 64 + 5 x semitones), so 60 an octave and about +-12.8 semitones about the middle. A note past either end
 * comes back by octaves, keeping its place in the scale. (Before build 9 a note was 1 a semitone: a fifth of
 * a semitone, hence the odd, narrow tunings.) */
static int ptch_of(int base, int semis)
{
    int v = base + 5 * semis;
    while (v > 127)
        v -= 60;
    while (v < 0)
        v += 60;
    return v;
}

/* an OCTA-303 track (OCTA303 in the remix: a FLEX track signed 'T','B',1 in NEIGHBOR's column): its PTCH is
 * TUNE, one a semitone, 40..88 (C1..C5), so a note there is base + semitones, back by octaves into range */
extern char o3_chrom[] __attribute__((weak));
static int is303(int t)
{
    const uint8_t *part = DBPTR + UI_PART * PART_STR;
    const uint8_t *sig = part + 0x8ed80 + 60 + 30 * t;
    return o3_chrom && t >= 0 && t < 8 && part[MACH_OFF + t] == 1 && sig[0] == 'T' && sig[1] == 'B' && sig[2] == 1;
}
static int ptch_of_t(int t, int base, int semis)
{
    int v;
    if (!is303(t))
        return ptch_of(base, semis);
    v = base + semis;
    while (v > 88)
        v -= 12;
    while (v < 40)
        v += 12;
    return v;
}

/* A MIDI track: NOTE locks the note (the track's NOTE + the type's semitones, back by octaves into 0-127),
 * VEL the velocity (the track's VEL + the type's VOL steps, 1-127), LEN 185's HOLD (the stage, 6 a step) and
 * SHADE's slides (a step and a half, so the note runs on into the next and a synth set to legato glides).
 * Every other step keeps the track's own LEN locks from before the type. */
static void midi_write_steps(int t, int s0, int s1)
{
    struct trk *k = &os_t[t];
    int ptn = k->ptn, len = track_len(t), s;
    uint8_t *tr = trac_of(t, ptn);
    const uint8_t *p1 = DBPTR + UI_PART * PART_STR + M_P1 + 0x20 * (t - 8);
    int note0 = p1[MF_NOTE], vel0 = p1[MF_VEL];
    run_type(t, len);
    for (s = s0; s < s1; s++) {
        int byte = 7 - (s >> 3), bit = 1 << (s & 7);
        uint8_t *lk = tr + M_LOCK0 + s * 32;
        tr[byte] &= (uint8_t)~bit;
        lk[MF_NOTE] = 0xff;
        lk[MF_VEL] = 0xff;
        lk[MF_LEN] = os_keep[t][M_LOCK0 + s * 32 + MF_LEN];
        if (st_f[s] & F_TRIG) {
            tr[byte] |= (uint8_t)bit;
            tr[MASK_TL + byte] &= (uint8_t)~bit;       /* a trig, not a trigless lock */
            if (st_note[s]) {
                int n = note0 + st_note[s];
                while (n > 127)
                    n -= 12;
                while (n < 0)
                    n += 12;
                lk[MF_NOTE] = (uint8_t)n;
            }
            if (st_vol[s])
                lk[MF_VEL] = (uint8_t)clampi(vel0 + st_vol[s], 1, 127);
            if (st_hold[s])
                lk[MF_LEN] = (uint8_t)clampi(st_hold[s] * 6, 1, 126);
            else if (st_f[s] & F_SLIDE)
                lk[MF_LEN] = 9;
        }
    }
    trac_done(t, ptn);
}

static void type_write_steps(int t, int s0, int s1)
{
    struct trk *k = &os_t[t];
    if (t >= 8) {
        midi_write_steps(t, s0, s1);
        return;
    }
    int ptn = k->ptn, len = track_len(t), s;
    uint8_t *tr = trac_of(t, ptn);
    const uint8_t *part = DBPTR + UI_PART * PART_STR;
    int mach = part[MACH_OFF + t];
    int vol = part[AMP_OFF + t * 24 + 3];
    int ptch = part[PLAY_OFF + t * 30 + mach * 6];
    int pitched = mach == 0 || mach == 1 || mach == 4;    /* STATIC, FLEX, PICKUP: PTCH on A */
    /* FLEX-SLICE (the SLICE machine: a FLEX track signed 'S','L',1 in NEIGHBOR's column) with SLCE (STRT)
     * at its first slice: the notes pick slices instead (note 0 the first slice, +1 the next, ...) */
    const uint8_t *sig = part + 0x8ed80 + 60 + 30 * t;
    int slices = mach == 1 && sig[0] == 'S' && sig[1] == 'L' && sig[2] == 1 && part[PLAY_OFF + t * 30 + 6 + 1] == 0;
    run_type(t, len);
    for (s = s0; s < s1; s++) {
        int byte = 7 - (s >> 3), bit = 1 << (s & 7);
        uint8_t *lk = tr + LOCK0 + s * 32;
        tr[byte] &= (uint8_t)~bit;
        tr[MASK_SL + byte] &= (uint8_t)~bit;
        lk[FLAT_PTCH] = 0xff;
        lk[FLAT_VOL] = 0xff;
        if (slices)
            lk[FLAT_STRT] = 0xff;
        /* 185's HOLD stages lock AMP HOLD; every other step keeps the track's own lock from before the type */
        lk[FLAT_HOLD] = st_hold[s] ? (uint8_t)hold_raw(st_hold[s]) : os_keep[t][LOCK0 + s * 32 + FLAT_HOLD];
        if (st_f[s] & F_TRIG) {
            tr[byte] |= (uint8_t)bit;
            tr[MASK_TL + byte] &= (uint8_t)~bit;       /* a trig, not a trigless lock */
            if (st_f[s] & F_SLIDE)
                tr[MASK_SL + byte] |= (uint8_t)bit;     /* a slide trig: on to the next step's pitch */
            if (st_vol[s])
                lk[FLAT_VOL] = (uint8_t)clampi(vol + st_vol[s], 0, 127);
            if (slices) {
                int sl = st_note[s];
                while (sl < 0)
                    sl += 12;                           /* below the first slice: up by octaves */
                if (sl)                                 /* STRT is 2 a slice (stock's SLICES keys write 2n) */
                    lk[FLAT_STRT] = (uint8_t)clampi(2 * sl, 0, 126);
            } else if (st_note[s] && pitched)
                lk[FLAT_PTCH] = (uint8_t)ptch_of_t(t, ptch, st_note[s]);
        }
    }
    trac_done(t, ptn);
}
static void type_write(int t) { type_write_steps(t, 0, 64); }

/* ---- the live take: while the Octatrack records live (REC + PLAY), a type no longer rewrites the whole
 * pattern when a knob turns; it writes each step just before the playhead reaches it, with the settings
 * of that moment, so what has played stays and knob moves are recorded in time (DIGISEQ's live recording).
 * When the recording stops, TYPE goes to OFF on the tracks it wrote: the take stays in the trigs. */
#define LIVE_REC  (*(volatile int32_t *)0x460d172a)   /* the live recorder's block runs (cxosc's LIVEREC_AT) */
#define GRID_REC  (*(volatile int32_t *)0x460d1736)   /* grid recording (a trig held there also sets LIVE_REC) */
#define SCHED     (*(volatile int32_t *)0x800065b8)   /* 1: the sequencer runs */
#define LED_STEP  (*(volatile uint8_t *)0x800065b5)   /* the step playing (the LEDs' byte) */
void os_draw(void);
static int32_t os_timer = -1;
static int32_t take_on = 0, take_mask = 0;
static int8_t take_last[16] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

/* STORE's handlers (octaseq.s) after OCTASEQ.WORK is read: ok, the settings are the project's; not (no file, an old
 * or a damaged one), every track starts afresh at TYPE OFF. A new project: afresh. Engine task. */
/* a version-1 block (build 33) read into os_p: moved on to this layout in place, the new settings at their
 * defaults (octaseq.s os_pst_read, before os_pst_loaded) */
void os_pst_v1(void)
{
    uint8_t *b = (uint8_t *)&os_p;
    uint32_t o1 = (uint32_t)__builtin_offsetof(struct os_pst1, hash);
    uint32_t o2 = (uint32_t)__builtin_offsetof(struct os_pst, hash);
    uint32_t i = sizeof os_p.hash + sizeof os_p.keep;
    struct trk1 old;
    int t, c;
    while (i--)                                     /* the fingerprints and the kept records, up */
        b[o2 + i] = b[o1 + i];
    for (t = 15; t >= 0; t--) {                     /* each track from the top: no track overwrites one unread */
        struct trk *k = &os_p.t[t];
        copy((uint8_t *)&old, b + (uint32_t)t * sizeof(struct trk1), (int)sizeof old);
        for (c = 0; c < NSETS; c++)
            k->v[c] = c < NSETS_V1 ? old.v[c] : sd[c].def;
        k->page = old.page;
        k->held = old.held;
        k->bank = old.bank;
        k->ptn = old.ptn;
        k->reg = old.reg;
        k->seed = old.seed;
        k->sel = old.sel;
        k->gate = old.gate;
        copy((uint8_t *)k->cnote, (const uint8_t *)old.cnote, 8);
        copy((uint8_t *)k->cvol, (const uint8_t *)old.cvol, 8);
        copy((uint8_t *)k->spitch, (const uint8_t *)old.spitch, 8);
        copy((uint8_t *)k->svol, (const uint8_t *)old.svol, 8);
        copy(k->spulses, old.spulses, 8);
        copy(k->smode, old.smode, 8);
        copy(k->sdiv, old.sdiv, 8);
        copy(&k->hseed[0][0], &old.hseed[0][0], (int)sizeof old.hseed);
    }
}

static int32_t ts_valid = 0;
void os_pst_loaded(int ok)
{
    int t;
    ts_valid = 0;                                   /* a project load: TEMP SAVE's copy is another project's */
    take_on = 0;
    take_mask = 0;
    for (t = 0; t < 16; t++)
        take_last[t] = -1;
    if (ok) {
        for (t = 0; t < 16; t++) {
            struct trk *k = &os_t[t];
            if ((unsigned)k->v[S_TYPE] >= NTYPES)
                ok = 0;
            else if (k->page < 0 || k->page >= npages[(int)k->v[S_TYPE]])
                k->page = 0;
        }
    }
    if (ok) {
        os_ready = 1;
        return;
    }
    for (t = 0; t < 16; t++) {
        os_t[t].held = 0;
        os_t[t].v[S_TYPE] = T_OFF;
    }
    os_ready = 0;                                       /* defaults() at the next use */
}

static int taking(void) { return LIVE_REC && !GRID_REC && SCHED == 1; }

static void kb_rec_flush(void);
static int kb_take_over(void);
static void os_tick(void)
{
    int t, live = taking();
    kb_rec_flush();                                    /* what ARP recorded: the copy, the marks */
    if (live) {
        int st = LED_STEP;
        take_on = 1;
        for (t = 0; t < 16; t++) {
            struct trk *k = &os_t[t];
            int len, nx;
            if (!os_ready || !k->held || k->bank != CUR_BANK || k->ptn != UI_PTN)
                continue;
            if (st == take_last[t])
                continue;
            take_last[t] = (int8_t)st;
            len = track_len(t);
            nx = (st + 1) % (len > 0 ? len : 16);        /* the step about to play */
            type_write_steps(t, nx, nx + 1);
            take_mask |= 1 << t;
        }
        return;
    }
    if (take_on) {                                     /* the take is over: the types let go */
        int n = 0;
        take_on = 0;
        for (t = 0; t < 16; t++) {
            take_last[t] = -1;
            if ((take_mask >> t) & 1 && os_t[t].held) {
                os_t[t].held = 0;
                os_t[t].v[S_TYPE] = T_OFF;
                os_t[t].page = 0;
                n++;
            }
        }
        take_mask = 0;
        n += kb_take_over();                           /* the ARP tracks it recorded: TYPE OFF */
        if (n)
            TOAST("TAKE RECORDED", 0x30);
        if (os_win)
            os_draw();
    }
}
static void take_timer(void)
{
    if (os_timer < 0)
        os_timer = TIMER(2, os_tick);
}

/* still the bank and pattern the type took the track in? If not, let go (what it wrote stays) */
static int still_here(int t)
{
    struct trk *k = &os_t[t];
    if (k->held && (k->bank != CUR_BANK || k->ptn != UI_PTN)) {
        k->held = 0;
        k->v[S_TYPE] = T_OFF;
        k->page = 0;
    }
    return k->held;
}

static void take(int t)                 /* OFF -> a type: keep a copy, then write */
{
    struct trk *k = &os_t[t];
    k->bank = CUR_BANK;
    k->ptn = UI_PTN;
    copy(os_keep[t], trac_of(t, k->ptn), rec_len(t));
    os_hash[t] = trac_hash(t, k->ptn);
    k->held = 1;
    take_timer();
    if (!taking())
        type_write(t);
}

static void give_back(int t)            /* a type -> OFF: the copy back */
{
    struct trk *k = &os_t[t];
    if (still_here(t) && trac_hash(t, k->ptn) == os_hash[t]) {
        copy(trac_of(t, k->ptn), os_keep[t], rec_len(t));
        trac_done(t, k->ptn);
    }
    k->held = 0;
}

/* ---- drawing: the window's plane, x 0..108, y 0..63 from the top ------------------------------ */
static uint8_t *fb = 0;
static void *surf = 0;
static void px(int x, int y)
{
    if ((unsigned)x >= WINW || (unsigned)y > 63u)
        return;
    fb[(x << 3) + (7 - (y >> 3))] |= (uint8_t)(1u << (y & 7));
}
static void fill(int x0, int y0, int x1, int y1)
{
    int x, y;
    for (x = x0; x <= x1; x++)
        for (y = y0; y <= y1; y++)
            px(x, y);
}
static void box(int x0, int y0, int x1, int y1)
{
    fill(x0, y0, x1, y0); fill(x0, y1, x1, y1);
    fill(x0, y0, x0, y1); fill(x1, y0, x1, y1);
}
static void text(int x, int y, const char *s) { TEXT(FONT, surf, x, 57 - y, -1, s); }
static void ctext(int cx, int y, const char *s) { text(cx - TWIDTH(FONT, -1, s) / 2, y, s); }
static void rtext(int rx, int y, const char *s) { text(rx - TWIDTH(FONT, -1, s), y, s); }

static void s_cat(char *b, const char *t) { while (*b) b++; while (*t) *b++ = *t++; *b = 0; }
static void s_int(char *b, int v, int sign)
{
    char t[8];
    int i = 0;
    while (*b) b++;
    if (v < 0) { *b++ = '-'; v = -v; }
    else if (sign && v > 0) *b++ = '+';
    do t[i++] = (char)('0' + v % 10); while ((v /= 10) && i < 7);
    while (i) *b++ = t[--i];
    *b = 0;
}

static void cellval(char *b, const struct trk *k, int c)
{
    int v = getv(k, c);
    b[0] = 0;
    switch (sd[c].kind) {
    case K_TYPE:   s_cat(b, type_names[clampi(v, 0, NTYPES - 1)]); return;
    case K_CLOCK:  s_cat(b, clock_names[v & 3]); return;
    case K_SCALE:  return;
    case K_KEY:    kb_key_text(b, (int)(k - os_t)); return;
    case K_AMODE:  s_cat(b, amode_names[clampi(v, 0, 11)]); return;
    case K_SPD:    s_cat(b, spd_names[clampi(v, 0, 5)]); return;
    case K_PART:   s_cat(b, part_names[clampi(v, 0, 2)]); return;
    case K_LOCK:   s_cat(b, lock_names[clampi(v, 0, 2)]); return;
    case K_SHAPE:  s_cat(b, shape_names[clampi(v, 0, SHAPES - 1)]); return;
    case K_STYLE:  s_cat(b, style_names[clampi(v, 0, GSTYLES - 1)]); return;
    case K_EVERY:  s_int(b, 1 << clampi(v, 0, 2), 0); s_cat(b, "X"); return;
    case K_CLICK:  s_cat(b, "LINE"); return;
    case K_DIR:    s_cat(b, dir_names[clampi(v, 0, 4)]); return;
    case K_MODE:   s_cat(b, mode_names[v & 3]); return;
    case K_ONOFF:  s_cat(b, v ? "ON" : "OFF"); return;
    case K_ONE:    s_int(b, v + 1, 0); return;
    case K_LEVEL:  if (!v) { s_cat(b, "PART"); return; } s_int(b, v, 1); return;
    case K_SIGNED: s_int(b, v, 1); return;
    case K_PCT:    s_int(b, v, 0); s_cat(b, "%"); return;
    default:       s_int(b, v, 0); return;
    }
}

#define COLX(i) (18 + (i) * 36)
#define KNOB_PUSHED(k) ((*(volatile uint8_t *)0x46100b1f >> (k)) & 1)   /* knob A-F held down (0x38 + k) */

static int cur_page(struct trk *k)
{
    int n = npages[clampi(k->v[S_TYPE], 0, NTYPES - 1)];
    if (k->page < 0 || k->page >= n)
        k->page = 0;
    return k->page;
}
static int on_cells(const struct trk *k)        /* SNAKE's CELLS or 185's STAGE */
{
    return (k->v[S_TYPE] == T_SNAKE || k->v[S_TYPE] == T_185) && k->page == 2;
}

static void kb_draw_keys(int t);
/* the track OCTASEQ shows: T1-T8 (0-7), or with MIDI lit M1-M8 (8-15) */
static int ui_t(void) { return (os_track & 7) + (MIDI_MODE ? 8 : 0); }
void os_draw(void)
{
    struct trk *k;
    const struct page *p;
    char b[24];
    int i, pg, ty, s, x0, w, len;
    if (!os_win)
        return;
    defaults();
    k = &os_t[ui_t()];
    still_here(ui_t());
    surf = (char *)os_win + 36;
    fb = *(uint8_t **)((char *)surf + 12);
    CLEAR(surf);
    box(0, 0, WINW - 1, WINH - 1);
    ty = clampi(k->v[S_TYPE], 0, NTYPES - 1);
    pg = cur_page(k);
    p = os_arpv ? &pg_arpv : &pages[ty][pg];
    b[0] = 0;
    if (pg == 0 && !os_arpv)
        s_cat(b, "OCTASEQ ");              /* so it's clear what TRACK + SRC opened */
    s_cat(b, p->name);
    if (npages[ty] > 1 && !os_arpv) {
        s_cat(b, " ");
        s_int(b, pg + 1, 0);
        s_cat(b, "/");
        s_int(b, npages[ty], 0);
    }
    text(3, 2, b);
    b[0] = 0;
    s_cat(b, MIDI_MODE ? "MIDI T" : "T");
    s_int(b, (os_track & 7) + 1, 0);
    rtext(WINW - 4, 2, b);
    fill(0, 11, WINW - 1, 11);
    for (i = 0; i < 6; i++) {
        int c = p->id[i], cx = COLX(i % 3), y = i < 3 ? 14 : 31;
        const char *lab;
        if (c < 0)
            continue;
        lab = sd[c].lab;
        if (MIDI_MODE && lab[0] == 'V' && lab[1] == 'O' && lab[2] == 'L' && !lab[3])
            lab = "VEL";                    /* a MIDI track: velocity, from the track's VEL */
        else if (MIDI_MODE && lab[0] == 'A' && lab[1] == 'V' && lab[2] == 'O' && lab[3] == 'L' && !lab[4])
            lab = "AVEL";
        ctext(cx, y, lab);
        cellval(b, k, c);
        ctext(cx, y + 8, b);
    }
    if (on_cells(k)) {
        /* the eight cells (stages): the selected one filled; SNAKE's gated-off cells, 185's OFF stages dotted */
        w = 12;
        x0 = (WINW - (8 * w - 2)) / 2;
        for (s = 0; s < 8; s++) {
            int x = x0 + s * w;
            int off = ty == T_SNAKE ? !((k->gate >> s) & 1) : k->smode[s] == M_OFF;
            if (s == (k->sel & 7))
                fill(x, 51, x + 9, 60);
            else if (off)
                px(x + 4, 56), px(x + 5, 56);
            else
                box(x, 51, x + 9, 60);
        }
        SCRDIRTY = 1;
        return;
    }
    if (os_arpv) {
        kb_draw_keys(os_track & 7);
        SCRDIRTY = 1;
        return;
    }
    /* what the trigs hold: the first 16 steps; hits filled, accents taller, rests outlined */
    len = track_len(ui_t());
    run_type(ui_t(), len);
    w = 6;
    x0 = (WINW - (16 * w - 1)) / 2;
    for (s = 0; s < 16; s++) {
        int x = x0 + s * w;
        if (s >= len) { px(x + 2, 59); continue; }
        if (!(st_f[s] & F_TRIG)) { box(x, 55, x + 4, 60); continue; }
        if (st_f[s] & F_ACC) fill(x, 50, x + 4, 60);
        else if (ty == T_MARBLES)                     /* MARBLES: a bar as high as its note */
            fill(x, 58 - clampi((st_note[s] - k->v[S_NOTE]) * 8 / clampi(k->v[M_RANGE], 1, 36), 0, 8), x + 4, 60);
        else fill(x, 54, x + 4, 60);
        if (st_f[s] & F_SLIDE) px(x + 5, 52);     /* a slide: a dot bridging to the next */
    }
    SCRDIRTY = 1;
}

/* after a change: write it if the type holds the track */
static void changed(int t)
{
    if (still_here(t) && !taking())
        type_write(t);
    os_draw();
}

static void kb_changed(int t);
static void kb_arp_reset(int t);
static void kb_pick_scale(int t);

/* ---- knobs and keys --------------------------------------------------------------------------- */
void os_enc_c(int knob, int delta)
{
    int t = ui_t(), c, v, was, hi;
    struct trk *k;
    if (!os_win || !delta || knob < 0 || knob > 5 || (MIDI_MODE && os_arpv))
        return;
    defaults();
    k = &os_t[t];
    still_here(t);
    c = os_arpv ? pg_arpv.id[knob] : pages[clampi(k->v[S_TYPE], 0, NTYPES - 1)][cur_page(k)].id[knob];
    if (c < 0 || c == X_NEW)
        return;
    was = getv(k, c);
    hi = c < NSETS ? set_hi(k->v, c) : sd[c].max;
    if (FUNC_HELD && sd[c].kind != K_TYPE)          /* FUNC + turn: to the end of the range, as stock */
        v = delta < 0 ? sd[c].min : hi;
    else                                            /* pushed and turned: big steps on wide ranges, as stock */
        v = was + (KNOB_PUSHED(knob) && hi - sd[c].min > 20 ? delta * 8 : delta);
    v = clampi(v, sd[c].min, hi);
    if (v == was)
        return;
    putv(k, c, v);
    sets_check(k->v);
    if (c == S_TYPE) {
        k->page = 0;
        if (v == T_OFF)
            give_back(t);
        else if (!k->held)
            take(t);
        else if (!taking())
            type_write(t);
        os_draw();
    } else if (c == C_CELL || c == Q_SEL) {
        os_draw();
    } else if (c == G_KEY) {
        kb_changed(t);
    } else if (os_arpv) {
        if (c == A_MODE) {                  /* OFF lets go; another mode carries on with the notes held */
            if (!v)
                kb_arp_reset(t);
            else
                take_timer();
        }
        os_draw();
    } else {
        changed(t);
    }
}

/* LEFT / RIGHT: the pages, SETUP first */
void os_page_c(int code, int edge)
{
    struct trk *k = &os_t[ui_t()];
    int pg, n;
    if (edge != 1 || !os_win || os_arpv)
        return;
    defaults();
    n = npages[clampi(k->v[S_TYPE], 0, NTYPES - 1)];
    pg = cur_page(k) + (code == 0x34 ? -1 : 1);
    k->page = (int8_t)clampi(pg, 0, n - 1);
    os_draw();
}

/* ---- SRC + YES: a new page (DIGISEQ's randomise); SRC + NO: the page as it was --------------- */
static int rnd_n(int n) { return n > 0 ? (int)(xorshift(&ui_rnd) % (uint32_t)n) : 0; }

static void randomise(struct trk *k)
{
    static const uint8_t clk[8] = { 0, 0, 0, 0, 0, 1, 1, 2 };
    int8_t *u = k->v;
    int ty = u[S_TYPE], pg = k->page, c, r;
    ui_rnd ^= ENTROPY;
    if (pg == 0) {                                  /* CLOCK (and EUCLID's ANOT): TYPE, NOTE, VOL stay */
        static const int8_t anot[8] = { 0, 0, 0, 12, 12, 7, -12, 5 };
        u[S_CLOCK] = (int8_t)clk[rnd_n(8)];
        if (ty == T_EUCLID)
            u[U_ANOT] = anot[rnd_n(8)];
        return;
    }
    switch (ty) {
    case T_EUCLID: {                                /* a pattern: STEPS, HITS, ROT, accents */
        static const uint8_t steps[8] = { 16, 16, 16, 12, 8, 7, 5, 13 };
        int n = steps[rnd_n(8)];
        u[U_STEPS] = (int8_t)n;
        u[U_HITS] = (int8_t)(1 + rnd_n(n - 1 > 1 ? n - 1 : 1));
        u[U_ROT] = (int8_t)rnd_n(n);
        u[U_ACC] = (int8_t)rnd_n(u[U_HITS] + 1);
        u[U_AROT] = (int8_t)rnd_n(u[U_HITS]);
        break;
    }
    case T_TURING:                                  /* a new register */
        k->reg = (uint16_t)(xorshift(&ui_rnd) >> 5);
        k->seed = xorshift(&ui_rnd);
        break;
    case T_MARBLES:                                 /* a new memory, and where the notes lean */
        k->seed = xorshift(&ui_rnd);
        u[M_BIAS] = (int8_t)(20 + rnd_n(61));
        u[M_SPREAD] = (int8_t)(25 + rnd_n(76));
        break;
    case T_GRIDS:                                   /* a new place on the map; the part stays */
        u[G_X] = (int8_t)rnd_n(128);
        u[G_Y] = (int8_t)rnd_n(128);
        break;
    case T_SNAKE:
        if (pg == 1) {                              /* everything but SCALE */
            u[N_SHAPE] = (int8_t)rnd_n(SHAPES);
            u[N_DIR] = (int8_t)rnd_n(5);
            u[N_STEPS] = (int8_t)(3 + rnd_n(6));
            u[N_RANGE] = (int8_t)(5 + rnd_n(20));
            u[N_SHIFT] = (int8_t)rnd_n(8);
        } else {                                    /* the cells: notes in RANGE, levels, gates */
            r = u[N_RANGE];
            for (c = 0; c < 8; c++) {
                uint32_t x = xorshift(&ui_rnd);
                k->cnote[c] = (int8_t)((int)(x % (uint32_t)(2 * r + 1)) - r);
                k->cvol[c] = (int8_t)((x >> 12) % 3 ? 0 : -(int)((x >> 16) % 33));
                if ((x >> 20) % 100 < 65)
                    k->gate |= (uint8_t)(1u << c);
                else
                    k->gate &= (uint8_t)~(1u << c);
            }
            if (!k->gate)
                k->gate = (uint8_t)(1u << rnd_n(8));
        }
        break;
    case T_SHADE:
        if (pg == 1)                                /* a new line: new seeds, the knobs as they are */
            gho_seed(k, xorshift(&ui_rnd));
        else if (pg == 2)                           /* a new STYLE */
            u[W_STYLE] = (int8_t)rnd_n(GSTYLES);
        else {                                      /* a new SHIFTER: the first stays home */
            static const int8_t iv[12] = { 0, 0, 3, 5, 7, -2, -5, 2, -4, 12, 10, -7 };
            u[J_P1] = 0;
            for (c = 1; c < 4; c++)
                u[J_P1 + c] = iv[rnd_n(12)];
        }
        break;
    case T_185:
        if (pg == 1) {                              /* DIR, STAGES, RANGE, SHIFT */
            u[P_DIR] = (int8_t)rnd_n(5);
            u[P_STAGES] = (int8_t)(3 + rnd_n(6));
            u[P_RANGE] = (int8_t)(5 + rnd_n(20));
            u[P_SHIFT] = (int8_t)rnd_n(8);
        } else {                                    /* the stages: pitch in RANGE, pulses, modes, divs */
            static const uint8_t l[16] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 4, 4, 6, 8, 2 };
            static const uint8_t dv[8] = { 1, 1, 1, 1, 2, 2, 3, 4 };
            r = u[P_RANGE];
            for (c = 0; c < 8; c++) {
                uint32_t x = xorshift(&ui_rnd), v = (x >> 12) % 100;
                k->spitch[c] = (int8_t)((int)(x % (uint32_t)(2 * r + 1)) - r);
                k->spulses[c] = l[(x >> 8) & 15];
                k->smode[c] = (uint8_t)(v < 45 ? M_ONE : v < 70 ? M_HOLD : v < 85 ? M_ALL : M_OFF);
                k->sdiv[c] = dv[(x >> 4) & 7];
                k->svol[c] = (int8_t)((x >> 24) % 3 ? 0 : -(int)((x >> 26) % 33));
            }
            for (c = 0; c < 8 && k->smode[c] == M_OFF; c++)
                ;
            if (c == 8)
                k->smode[rnd_n(8)] = M_ONE;
        }
        break;
    default:
        break;
    }
    sets_check(u);
}

/* the settings and cells as they were (the take, the page and where it came from stay) */
static void restore(struct trk *k, const struct trk *from)
{
    int8_t page = k->page, held = k->held, sel = k->sel, ty = k->v[S_TYPE];
    uint8_t bank = k->bank, ptn = k->ptn;
    copy((uint8_t *)k, (const uint8_t *)from, sizeof *k);
    k->page = page;
    k->held = held;
    k->sel = sel;
    k->bank = bank;
    k->ptn = ptn;
    k->v[S_TYPE] = ty;
}

/* ---- CHANCE (build 34): a track's trig probability, on AMP's F knob ---------------------------------
 * The page resolver's AMP descriptor (0x40031e88, octaseq.s os_ampres) is a clone of stock's with p5, XVOL,
 * drawn on the page as well as with a scene key held (nibble 9; stock's 8 is the scene-held case alone).
 * Turned with no scene key held, F is CHANCE: its handler moves the track's CHANCE and hands back the value
 * it was given, so XVOL's own byte never changes; its formatter prints CHANCE. With a scene key held stock
 * installs its scene-lock knob handlers over every encoder, so F locks XVOL as ever, and the formatter, the
 * name and the widget are XVOL's. CHANCE lives in the Part (NEIGHBOR's unused PLAYBACK column, the byte after
 * KEY's: 100 - CHANCE, so a Part from before reads 100%), both copies, so it saves and reloads with the Part.
 * The step handler's condition test (0x4009d34e, octaseq.s os_cgate) rolls it for each trig the track plays
 * that has no condition of its own (a trig with one keeps it; trigless locks are left alone): a failed roll
 * skips the trig and its locks, as a failed % condition does. Audio tracks (MIDI tracks have no AMP page). */
#define AMP_E      ((const uint8_t *)(0x400d3988 - 0x38))  /* stock's AMP descriptor, from its entry start */
#define AMP_ELEN   (0x38 + 0x192)
#define XVOL_FMT   ((void (*)(char *, int))0x4003b484)
#define XVOL_KNOB  ((int (*)(int, int, int))0x40032ba4)
#define XVOL_WIDG  0x400475f8u
#define SCENE_HELD (*(volatile uint8_t *)0x46100b1b & 0x06)   /* SCENE A (0x19) or B (0x1a) down */
#define TRIGS_HELD (*(volatile uint16_t *)0x460d174a)         /* trig keys held (TRIG MUTE's HELD) */
#define CH_AT      (0x8ed80 + 0x3c + 5)                       /* Part + this + 30t: 100 - CHANCE */
#define AMP_TRK    (*(volatile uint8_t *)0x80000000)          /* the active track (the AMP page's) */
static uint8_t amp_e[AMP_ELEN] = {1};
static int32_t amp_built = 0;
static uint32_t ch_rnd = 0x6a09e667UL;
static int32_t ch_mixed = 0;

static int chance_of(int t)
{
    unsigned v = (DBPTR + UI_PART * PART_STR + CH_AT + 30 * t)[0];
    return v > 100 ? 100 : 100 - (int)v;
}
static void chance_put(int t, int ch)
{
    uint8_t *w = DBPTR + UI_PART * PART_STR + CH_AT + 30 * t;
    volatile uint8_t *b = (volatile uint8_t *)(uintptr_t)(SRAM_PART + UI_PART * PART_STR + 0x3c + 5 + 30 * t);
    w[0] = b[0] = (uint8_t)(100 - clampi(ch, 0, 100));
}
typedef void (*widget_t)(int, int, int, int, int, int, int);
static int chance_of(int t);
/* p5's widget, as the knob drawer calls it (0x4004e7a0: the value 4th): the dial at CHANCE (0-100% as 0-127),
 * or XVOL's own with a scene key held */
void os_chance_widget(int a, int b, int c, int value, int e, int f, int g)
{
    if (SCENE_HELD) {
        ((widget_t)XVOL_WIDG)(a, b, c, value, e, f, g);
        return;
    }
    ((widget_t)0x400479b4u)(a, b, c, (chance_of(AMP_TRK & 7) * 127 + 50) / 100, e, f, g);
}
static void amp_slot5(int scene)                    /* p5's name: PROB, or XVOL with a scene key held */
{
    uint8_t *p = amp_e + 0x38;
    static const char xv[6] = "XVOL", ch[6] = "PROB";
    copy(p + 0x16 + 5 * 6, (const uint8_t *)(scene ? xv : ch), 6);
    *(uint32_t *)(p + 0xfa + 5 * 4) = (uint32_t)(uintptr_t)os_chance_widget;
}
void os_chance_fmt(char *buf, int value)
{
    int sc = SCENE_HELD;
    amp_slot5(sc);
    if (sc) {
        XVOL_FMT(buf, value);
        return;
    }
    buf[0] = 0;
    s_int(buf, chance_of(AMP_TRK & 7), 0);
    s_cat(buf, "%");
}
int os_chance_knob(int slot, int detents, int value)
{
    int t = AMP_TRK & 7;
    if (SCENE_HELD)
        return XVOL_KNOB(slot, detents, value);
    if (!TRIGS_HELD && detents) {                   /* not a lock: XVOL is no lock */
        int ch = chance_of(t);
        if (FUNC_HELD)                              /* FUNC + turn: to 0% or 100%, as stock */
            ch = detents < 0 ? 0 : 100;
        else
            ch += ((*(volatile uint8_t *)0x46100b1f >> 5) & 1) ? detents * 8 : detents;   /* F pushed: big steps */
        chance_put(t, ch);
    }
    SCRDIRTY = 1;
    return value;                                   /* XVOL's byte as it was */
}
uint32_t os_amp_desc(int t)                         /* the resolver, an audio track's AMP page (not the master) */
{
    (void)t;
    if (!amp_built) {
        uint8_t *p = amp_e + 0x38;
        uint32_t w;
        copy(amp_e, AMP_E, AMP_ELEN);
        *(uint32_t *)(p + 0xca + 5 * 4) = (uint32_t)(uintptr_t)os_chance_fmt;
        *(uint32_t *)(p + 0x12a + 5 * 4) = (uint32_t)(uintptr_t)os_chance_knob;
        p[0x5e + 5] = 0;
        w = *(uint32_t *)(p + 0x18e);               /* p5's nibble: 8 (scene held) -> 9 (on the page too) */
        *(uint32_t *)(p + 0x18e) = (w & ~(0xfu << 20)) | (0x9u << 20);
        amp_built = 1;
    }
    amp_slot5(SCENE_HELD);
    return (uint32_t)(uintptr_t)(amp_e + 0x38);
}
#define MASTER_ON  (*(volatile uint8_t *)0x80000034)        /* T8 is the master track */
int os_lock_ok(int flat)                            /* the trig-held lock editor: AMP p5 (CHANCE) takes none */
{
    int t = (*(volatile uint8_t *)0x100b14cc) & 7;
    return !(flat == 17 && !MIDI_MODE && !(t == 7 && MASTER_ON));
}
int os_reclock_ok(int t, int flat)                 /* the live recorder: an audio track's AMP p5 takes none */
{
    return !(flat == 17 && t >= 0 && t < 8 && !(t == 7 && MASTER_ON));
}
/* the step handler's condition test, the trig's own condition passed -> 1 skips it (a failed roll) */
int os_chance_c(int t, int step, int cond, const uint8_t *bank, int ptn)
{
    const uint8_t *tr;
    int ch;
    if ((unsigned)t > 7 || cond || (unsigned)step > 63 || (unsigned)ptn > 15 || !bank)
        return 0;
    tr = bank + ptn * PTN_STR + t * TRK_STR;
    if (!((tr[7 - (step >> 3)] >> (step & 7)) & 1))
        return 0;                                   /* a trigless lock: CHANCE leaves it */
    ch = (bank + UI_PART * PART_STR + CH_AT + 30 * t)[0];
    ch = ch > 100 ? 100 : 100 - ch;
    if (ch >= 100)
        return 0;
    if (!ch_mixed) {
        ch_rnd ^= ENTROPY;
        ch_mixed = 1;
    }
    return (int)(xorshift(&ch_rnd) % 100UL) >= ch;
}

/* ---- SRC held: DIGISEQ's TRIG (build 34). octaseq.s hands SRC's edges to os_src_c while OCTASEQ is open:
 * a press registers os_src_layer (YES, NO and REC) over OCTASEQ's keys; the release takes it away, and when
 * nothing was pressed with it, OCTASEQ closes and the SRC page opens, as a tap of SRC did before.
 *   SRC + YES          randomise the page (DIGISEQ's rules)
 *   SRC + NO           undo it (again: redo)
 *   SRC + FUNC + REC   PRINT: the trigs stay, the type lets go (TYPE OFF, nothing put back)
 * YES alone shows how to print; FUNC + YES rolls new (TURING's register, GRIDS' CHAOS, MARBLES' memory). */
#define LPUSH ((void (*)(void *))0x40031494)
#define LPOP  ((void (*)(void *))0x4003146c)
extern uint8_t os_src_layer[];
static int32_t src_armed = 0, src_used = 0;

void os_src_drop(void)                          /* the SRC layer away (a release, or OCTASEQ closing) */
{
    if (src_armed) {
        src_armed = 0;
        LPOP(os_src_layer);
    }
}

/* SRC's page-key edge while OCTASEQ is open -> 0 ours (dropped), 1 a tap: close, then stock's SRC press and
 * this release, 2 close and hand this edge to stock (FUNC + SRC, or the ARP page) */
int os_src_c(int edge)
{
    if (edge == 1 || edge == 3) {               /* a press (3: a double press) */
        if (os_arpv || FUNC_HELD)
            return 2;
        if (!src_armed) {
            src_armed = 1;
            src_used = 0;
            LPUSH(os_src_layer);
        }
        return 0;
    }
    if (edge != 0 || !src_armed)                /* a repeat, or the release of TRACK + SRC */
        return 0;
    os_src_drop();
    return src_used ? 0 : 1;
}

static void do_print(int t, struct trk *k)
{
    if (k->held) {
        k->held = 0;
        k->v[S_TYPE] = T_OFF;
        k->page = 0;
        TOAST("PRINTED", 0x30);
    } else
        TOAST("NOTHING TO PRINT", 0x30);
    (void)t;
    os_draw();
}

/* SRC + YES: a new page */
void os_syes_c(int code, int edge)
{
    int t = ui_t();
    struct trk *k = &os_t[t];
    (void)code;
    if (edge != 1 || !os_win || os_arpv)
        return;
    src_used = 1;
    defaults();
    still_here(t);
    if (k->v[S_TYPE] == T_OFF)
        return;
    cur_page(k);
    copy((uint8_t *)&os_undo, (const uint8_t *)k, sizeof *k);
    os_undo_t = t;
    randomise(k);
    TOAST("RANDOMISED", 0x30);
    changed(t);
}

/* SRC + NO: undo the last SRC + YES (or another undo: they swap) */
void os_sno_c(int code, int edge)
{
    int t = ui_t();
    struct trk *k = &os_t[t];
    struct trk was;
    (void)code;
    if (edge != 1 || !os_win)
        return;
    src_used = 1;
    defaults();
    if (os_arpv || os_undo_t != t || k->v[S_TYPE] == T_OFF)
        return;
    copy((uint8_t *)&was, (const uint8_t *)k, sizeof was);
    restore(k, &os_undo);
    copy((uint8_t *)&os_undo, (const uint8_t *)&was, sizeof was);
    sets_check(k->v);
    TOAST("UNDONE", 0x30);
    changed(t);
}

/* SRC + REC alone: nothing (REC is ours while SRC is held: no page copy) */
void os_srec_c(int code, int edge)
{
    (void)code;
    if (edge == 1 && os_win)
        src_used = 1;
}

/* SRC + FUNC + REC: PRINT (REC in the map SRC's layer gives FUNC) */
void os_sfrec_c(int code, int edge)
{
    int t = ui_t();
    (void)code;
    if (edge != 1 || !os_win)
        return;
    src_used = 1;
    if (os_arpv)
        return;
    defaults();
    still_here(t);
    do_print(t, &os_t[t]);
}

/* YES: how to print. FUNC + YES: a new roll (TURING's register, GRIDS' CHAOS, MARBLES' memory), written at once */
void os_yes_c(int code, int edge)
{
    int t = ui_t();
    struct trk *k = &os_t[t];
    (void)code;
    if (edge != 1 || !os_win || os_arpv)
        return;
    defaults();
    still_here(t);
    if (FUNC_HELD) {
        uint32_t r = k->seed ^ ENTROPY ^ ((uint32_t)t << 24);
        k->seed = xorshift(&r);
        k->reg = (uint16_t)(xorshift(&r) >> 8);
        TOAST("NEW ROLL", 0x30);
        changed(t);
        return;
    }
    TOAST("PRINT: SRC+FUNC+REC", 0x30);
}

/* NO: close */
void os_no_c(int code, int edge)
{
    (void)code;
    if (edge != 1 || !os_win)
        return;
    os_close();
}

/* TRIG 1-8: SNAKE's cell, 185's stage (to its page); the trig keys are OCTASEQ's while it's open */
void os_trig_c(int code, int edge)
{
    int t = ui_t();
    struct trk *k = &os_t[t];
    if (edge != 1 || !os_win)
        return;
    defaults();
    still_here(t);
    code &= 0xff;
    if (code > 7 || (k->v[S_TYPE] != T_SNAKE && k->v[S_TYPE] != T_185))
        return;
    if (on_cells(k) && k->sel == code && k->v[S_TYPE] == T_SNAKE) {
        k->gate ^= (uint8_t)(1u << code);       /* the selected cell again: its GATE */
        changed(t);
        return;
    }
    k->sel = (int8_t)code;
    k->page = 2;
    os_draw();
}

/* a knob pushed: F on SHADE's STYLE page draws a new line (SRC + NO undoes it) */
void os_push_c(int code, int edge)
{
    int t = ui_t();
    struct trk *k = &os_t[t];
    if (edge != 1 || !os_win)
        return;
    defaults();
    still_here(t);
    if (os_arpv) {                              /* the ARP page: F pushed opens SCALES' chooser for the KEY */
        if ((code & 0xff) == 0x3d)
            kb_pick_scale(t);
        return;
    }
    if ((code & 0xff) != 0x3d || k->v[S_TYPE] != T_SHADE || cur_page(k) != 2)
        return;
    copy((uint8_t *)&os_undo, (const uint8_t *)k, sizeof *k);
    os_undo_t = t;
    ui_rnd ^= ENTROPY;
    gho_seed(k, xorshift(&ui_rnd));
    TOAST("NEW LINE", 0x30);
    changed(t);
}

/* ---- TEMP SAVE (build 36): FUNC + YES keeps a copy of the active pattern and its Part, FUNC + NO puts both
 * back, playing or not. OCTASEQ's own version of the idea (modwerk's temp-save, whose source isn't public).
 * The FUNC layer's YES and NO (ARM ALL / DISARM ALL, 0x4005e3d8 / 0x4005e1fc) come here first (octaseq.s
 * os_fyes / os_fno); windows with keys of their own (sample lists, SRC SETUP, AED, dialogs ...) keep theirs.
 * The copy lives in memory only (lost at power-off, a project load forgets it). A restore writes the pattern
 * as a paste does (both copies, the edited marks) and the Part as stock's RELOAD PART does (0x4004aab4: both
 * copies, the Part's edited mark, then the engine re-applied when it is the sounding Part), from the copy
 * instead of the saved Part. While OCTASEQ is open, FUNC + YES is its new roll. */
#define TS_PART_OFF 0x8ed80
#define SRAM_PART0  ((volatile uint8_t *)0x100a4eceu)
#define PART_APPLY  ((void (*)(int, int))0x40009848)        /* (bank, part): the Part to the engine */
#define MACH_APPLY  ((void (*)(int, int, int))0x400972fc)   /* (part, track, old machine) */
#define SOUND_PART  (*(volatile uint8_t *)0x80000003)
static uint8_t ts_ptn_buf[PTN_STR] = {1};
static uint8_t ts_part_buf[PART_STR] = {1};
static int32_t ts_bank = -1, ts_ptn = -1, ts_part = -1;

static void ts_save(void)
{
    int ptn = UI_PTN & 15, part = UI_PART & 3;
    copy(ts_ptn_buf, DBPTR + ptn * PTN_STR, PTN_STR);
    copy(ts_part_buf, DBPTR + TS_PART_OFF + part * PART_STR, PART_STR);
    ts_bank = CUR_BANK;
    ts_ptn = ptn;
    ts_part = part;
    ts_valid = 1;
    TOAST("TEMP SAVED", 0x30);
}

static void ts_restore(void)
{
    int ptn = UI_PTN & 15, part = UI_PART & 3, t;
    uint8_t oldm[8], *pp;
    if (!ts_valid || ts_bank != CUR_BANK || ts_ptn != ptn || ts_part != part) {
        TOAST("NO TEMP SAVE", 0x30);
        return;
    }
    /* the pattern, as a paste writes it */
    copy(DBPTR + ptn * PTN_STR, ts_ptn_buf, PTN_STR);
    copy(MIRROR + ptn * PTN_STR, ts_ptn_buf, PTN_STR);
    /* the Part, as RELOAD PART writes it */
    pp = DBPTR + TS_PART_OFF + part * PART_STR;
    copy(oldm, pp + (MACH_OFF - TS_PART_OFF), 8);
    copy(pp, ts_part_buf, PART_STR);
    {
        volatile uint8_t *b = SRAM_PART0 + part * PART_STR;
        int i;
        for (i = 0; i < PART_STR; i++)
            b[i] = ts_part_buf[i];
    }
    DBPTR[0x95048] |= (uint8_t)(1u << part);       /* the Part edited (it differs from its saved copy) */
    *(volatile uint8_t *)0x100b145e |= (uint8_t)(1u << part);
    *(volatile int32_t *)(DBPTR + DIRTY_OFF) = 1;
    DIRTY_G = 1;
    if (SOUND_PART == part) {
        PART_APPLY(CUR_BANK, part);
        for (t = 0; t < 8; t++)
            MACH_APPLY(part, t, (int8_t)oldm[t]);
    }
    NOTIFY();
    LOCK_COLL();
    /* OCTASEQ lets go of a track it no longer holds as it wrote it */
    for (t = 0; t < 16; t++)
        if (os_t[t].held && os_t[t].ptn == ptn && trac_hash(t, ptn) != os_hash[t]) {
            os_t[t].held = 0;
            os_t[t].v[S_TYPE] = T_OFF;
        }
    TOAST("RELOADED", 0x30);
}

/* the FUNC layer's YES (yes 1) or NO (0), any edge -> 1: ours (stock's ARM / DISARM ALL never run) */
int os_ts_key(int yes, int edge)
{
    if (edge != 1)
        return 1;
    if (os_win) {                                   /* OCTASEQ open: FUNC + YES is its new roll */
        if (yes)
            os_yes_c(0x31, 1);
        return 1;
    }
    defaults();
    if (yes)
        ts_save();
    else
        ts_restore();
    return 1;
}

#include "keys.c"
