/* SPDX-License-Identifier: GPL-3.0-or-later
 * OCTASEQ for the Octatrack MKII (OS 1.40C): KEYBOARD and the audio ARP (builds 15-16). By Robbie.
 * Included at the end of octaseq.c (it shares the tracks' settings); octaseq.s holds the stubs.
 *
 * KEY (a track's, octaseq.c track_key): FUNC + AMP's ARP page, knob F. Turned: OFF, C .. B; pushed: SCALES'
 * chooser (52 scales). Kept in the Part, so it saves and reloads with it.
 *
 * KEYBOARD: the trig keys in CHROMATIC on an audio track play its KEY, a scale note a key (Elektron's keyboard
 * fold): key 1 is the tonic an octave down at OCTAVE 0, each key the scale's next note; a note past PTCH's reach
 * comes back an octave. KEY OFF: stock's keyboard. FUNC + LEFT / RIGHT steps OCTAVE (0-3, every track). The keys
 * light the KEY: its tonic yellow, the rest red (OFF: SCALES' / stock's). On a SLICER track with SLCE on NOTE the
 * keys play slices: key 1 slice 1, OCTAVE a bank of 16 further on (STRT = 2 a slice, slice 1 as 1, which plays
 * slice 1 and shows as 1, not NOTE); with SLCE on a slice they play its pitch, in the KEY.
 *
 *   0x4004fb94  the CHROMATIC key handler (track, key, down): an arp track's keys are held for the arp
 *   0x4004fc58  its pitch, 5 x key + 4: the key's scale note (or slice)
 *   0x40045918  FUNC + LEFT / RIGHT in CHROMATIC: OCTAVE, stock's octave word kept 0 (all 16 keys reach)
 *   0x400449b8  the CHROMATIC screen's octave number: OCTAVE
 *   0x400442e2  the trig LEDs' CHROMATIC pass: the KEY's colours (else SCALES' kl_chromatic)
 *   0x400a2d82  the sequencer tick right after the step builder (DRUMMER's site): the arp's step
 *
 * ARP (FUNC + AMP on an audio track; FUNC + AMP again: stock's AMP SETUP): DIGISEQ for Digitakt's arp, played
 * from the keys held in CHROMATIC (HOLD: a latch, until a key goes down with none held) while the sequencer
 * runs, in place of the track's trigs: a note every SPEED steps, put in at the step builder as a trig with its
 * PTCH (SLICER on NOTE: STRT) lock, so it lands on the grid as the sequencer's own trigs do. MODE (OFF, then
 * 11), SPEED, RANGE (octaves of the KEY, SLICER 16 slices), REPEAT, HOLD. Stopped, the keys play as ever. While
 * the Octatrack records live (REC + PLAY) each arp note is written on its step; when the recording stops MODE
 * goes to OFF on those tracks, so the take plays.
 */

#define U8(a)  (*(volatile uint8_t *)(uintptr_t)(a))
#define U32(a) (*(volatile uint32_t *)(uintptr_t)(a))

#define LIVE_LOCK  0x46c7dfdau                  /* + 32t: a key's locks for its start (PTCH +0, STRT +1) */
#define STEPCTR    0x800064d0u                  /* a byte a track: the step being built */
#define KIND       0x46c7a810u                  /* + 4t: 29 a sample trig, 1 a trigless one (the builder's) */
#define MTIME      0x46c7a830u                  /* + 4t: micro-timing */
#define COUNT      0x46c7a14cu                  /* + 4t */
#define LENGTH     0x46c77bfau                  /* + 4t: 2646000 x scale for a count of 1 */
#define STAGE      0x46c7aa24u                  /* + 32t: the step's staged locks (0xff none), n = -1 */
#define PENDING    0x46c7ab30u                  /* + 32 (n x 8 + t): pending lock slot n */
#define SCALE_UNIT 2646000u
#define CUR_TRK    (*(volatile uint8_t *)0x80000000)
#define UI_TRACK   (*(volatile uint8_t *)0x100b14cc)
#define CHROM_OCT  (*(volatile int32_t *)0x460d16fc)   /* stock's CHROMATIC octave, 0 or 1: kept 0 */
#define E956       (*(volatile uint32_t *)0x46c7e956)
#define SET_LEVEL  ((void (*)(int, int))0x400135b0)     /* (LED, level): 2k red, 2k + 1 green */
#define LED_ON     ((void (*)(int))0x400131a0)
#define LEDS       ((void (*)(int))0x4007e998)          /* the LED dispatcher: the trig LEDs again */
#define REC_STEP   ((int (*)(int, uint32_t))0x40042d1c) /* the live recorder: a trig now -> its step */
#define REC_STEP_F ((int (*)(int, uint32_t))0x4004271c) /* the same with FUNC held (a trigless one) */
#define REC_LOCK   ((void (*)(int, int, int, int, uint32_t))0x40042158)   /* (track, lock, value, step, .) */
#define GRID_LOCK  ((void (*)(int, int, int))0x4004f5f8)  /* (track, lock, value): a held trig's lock */

#define MAXHELD 8

struct live {                           /* the keys held on an ARP track (UI task) */
    int8_t note[MAXHELD];               /* each one's place (kb_pos), as played */
    uint8_t key[MAXHELD];               /* its trig key */
    volatile uint8_t n;
    uint16_t down;                      /* bit k: key k down */
    uint16_t ate;                       /* bit k: key k's down went to the arp, so its up does */
};
struct parp {                           /* the arp (the step builder) */
    uint8_t run, fire, p, rep, last, nheld;
    int8_t walk;
    uint16_t elapsed;
    int16_t out;
    int8_t held[MAXHELD], order[MAXHELD];
    uint8_t perm[MAXHELD * 4];
};
static struct live kb_live[8] = {{{0}, {0}, 0, 0, 0}};
static struct parp kb_arp[8] = {{0, 0, 0, 0, 0, 0, 0, 0, 0, {0}, {0}, {0}}};
static uint8_t kb_scl[8] = { 6, 6, 6, 6, 6, 6, 6, 6 };   /* the track's scale (6 = 1X) as its trigs show it */
static uint8_t kb_recptn[8] = {0};
static volatile uint8_t kb_recmask = 0, kb_recorded = 0;
static uint32_t kb_rnd = 0x7f4a7c15UL;

/* ---- the key ---------------------------------------------------------------------------------- */
static int kb_tones(int t, int8_t *tn, int *tonic)   /* the KEY's notes above its tonic; OFF: C, every semitone */
{
    unsigned m = track_key(t, tonic);
    int i, n = 0;
    if (!m) {
        m = 0xfff;
        *tonic = 0;
    }
    for (i = 0; i < 12; i++)
        if ((m >> i) & 1)
            tn[n++] = (int8_t)i;
    if (!n)
        tn[n++] = 0;
    return n;
}
static int kb_semis(int t, int p)       /* a place (scale notes from the tonic) in semitones from C */
{
    int8_t tn[12];
    int tonic, nt = kb_tones(t, tn, &tonic), q = p >= 0 ? p / nt : -((nt - 1 - p) / nt);
    return tonic + tn[p - q * nt] + 12 * q;
}
static const uint8_t *kb_part(void) { return DBPTR + UI_PART * PART_STR; }
static int kb_slicer(const uint8_t *part, int t)
{
    const uint8_t *sig = part + 0x8ed80 + 60 + 30 * t;
    return part[MACH_OFF + t] == 1 && sig[0] == 'S' && sig[1] == 'L' && sig[2] == 1;
}
/* a SLICER track with SLCE on NOTE (STRT 0): notes pick slices */
static int slice_notes(int t)
{
    const uint8_t *part = kb_part();
    return t >= 0 && t < 8 && kb_slicer(part, t) && part[PLAY_OFF + t * 30 + 6 + 1] == 0;
}
static int kb_strt(int p) { p = clampi(p, 0, 63); return p ? 2 * p : 1; }   /* slice p + 1's STRT */
static int kb_pos(int t, int key)       /* a key's place: a scale note from the tonic, or (NOTE) a slice */
{
    int8_t tn[12];
    int tonic;
    if (slice_notes(t))
        return key + 16 * kb_oct;
    return key + kb_tones(t, tn, &tonic) * (kb_oct - 1);
}
static int kb_raw(int t, int p) { return ptch_of_t(t, 64, kb_semis(t, p)); }

/* the KEY knob's text: OFF, or the tonic and the scale's short name */
extern uint32_t kb_sc_short(uint32_t id);  /* -> its 4-character name (NUL-padded), 0 none */
static void kb_key_text(char *b, int t)
{
    int k1 = key_tonic1(t), i;
    const char *sh;
    char *e;
    if (k1 < 1 || k1 > 12) {
        s_cat(b, "OFF");
        return;
    }
    s_cat(b, root_names[k1 - 1]);
    sh = (const char *)(uintptr_t)kb_sc_short((uint32_t)key_id(t));
    if (!sh)
        return;
    if (k1 == 2 || k1 == 4 || k1 == 7 || k1 == 9 || k1 == 11) {
        e = b;
        while (*e)
            e++;
    } else {
        s_cat(b, " ");
        e = b;
        while (*e)
            e++;
    }
    for (i = 0; i < 4 && sh[i]; i++)
        *e++ = sh[i];
    *e = 0;
}

extern void os_open_arp(void);
/* KEY pushed: SCALES' chooser; the scale chosen comes to kb_picked_c (os_track's) */
extern void kb_sc_pick(uint32_t first);
static void kb_pick_scale(int t)
{
    (void)t;
    kb_sc_pick((uint32_t)key_id(os_track & 7));
}
void kb_picked_c(uint32_t id)
{
    int t = os_track & 7, k1 = key_tonic1(t);
    if (id < 1 || id > 127)
        return;
    key_put(t, k1 >= 1 && k1 <= 12 ? k1 : 1, (int)id);      /* a scale chosen with KEY OFF: on C */
    if (!os_win) {                          /* the chooser's window put the ARP page away: back to it */
        U8(0x100b14cc) = (uint8_t)t;
        os_open_arp();
    }
    kb_changed(t);
}

/* the CHROMATIC key's pitch (UI task, in stock's handler): a2 = 5 x key + 4 becomes the key's scale note.
 * A SLICER track: the slice in the live lock (recorded as a STRT lock, as stock's SLICES keys are), PTCH
 * the Part's. */
int kb_pitch_c(int t, int key)
{
    const uint8_t *part;
    int p;
    if (MIDI_MODE || t < 0 || t > 7 || key < 0 || key > 24)
        return key * 5 + 4;
    defaults();
    part = kb_part();
    p = kb_pos(t, key);
    if (slice_notes(t)) {
        int strt = kb_strt(p);
        U8(LIVE_LOCK + 32u * (unsigned)t + 1u) = (uint8_t)strt;
        if (LIVE_REC) {
            int st = FUNC_HELD ? REC_STEP_F(t, E956) : REC_STEP(t, E956);
            if (st >= 0)
                REC_LOCK(t, FLAT_STRT, strt, st, E956);
        } else if (UI_TRACK == t) {
            GRID_LOCK(t, FLAT_STRT, strt);
        }
        return part[PLAY_OFF + t * 30 + 6];
    }
    return kb_raw(t, p);
}

/* FUNC + LEFT / RIGHT in CHROMATIC (audio): OCTAVE; stock's own octave word stays 0 */
void kb_octkey_c(int code)
{
    int was = kb_oct;
    CHROM_OCT = 0;
    if (code == 0x34)
        kb_oct = (int8_t)clampi(kb_oct - 1, 0, 3);
    else if (code == 0x21)
        kb_oct = (int8_t)clampi(kb_oct + 1, 0, 3);
    if (kb_oct != was && os_win)
        os_draw();
}
int kb_num_c(void) { return kb_oct; }

/* the trig LEDs in CHROMATIC (audio, a KEY or SLICER on NOTE): the tonic's keys yellow, every other key red (each
 * is a scale note); NOTE: key 1 yellow; an arp's keys held green. Else 0: SCALES' (MIDI, KEY OFF). */
int kb_leds_c(void)
{
    int t = CUR_TRK, k, sn, tonic, nt;
    int8_t tn[12];
    const struct live *L;
    if (MIDI_MODE || t < 0 || t > 7)
        return 0;
    defaults();
    sn = slice_notes(t);
    if (!sn && !track_key(t, &tonic) && !os_t[t].v[A_MODE])
        return 0;
    nt = kb_tones(t, tn, &tonic);
    L = &kb_live[t];
    for (k = 0; k < 16; k++) {
        int red = 15, green = 0, i, r;
        if (sn) {
            if (k == 0)
                green = 15;
        } else {
            r = kb_pos(t, k) % nt;
            if (r == 0)
                green = 15;
        }
        if (os_t[t].v[A_MODE])
            for (i = 0; i < L->n; i++)
                if (L->key[i] == k) {
                    red = 0;
                    green = 15;
                }
        SET_LEVEL(2 * k, red);
        LED_ON(2 * k);
        SET_LEVEL(2 * k + 1, green);
        LED_ON(2 * k + 1);
    }
    return 1;
}

/* ---- ARP: the keys held --------------------------------------------------------------------- */
static void live_drop(struct live *L, int i)
{
    int j, n = L->n;
    for (j = i; j + 1 < n; j++) {
        L->note[j] = L->note[j + 1];
        L->key[j] = L->key[j + 1];
    }
    L->n = (uint8_t)(n - 1);
}

static void kb_arp_reset(int t)
{
    kb_arp[t & 7].run = 0;
    kb_live[t & 7].n = 0;
    kb_live[t & 7].down = 0;
    kb_live[t & 7].ate = 0;
}

/* a CHROMATIC key on track t (the handler's entry, UI task): on an ARP track it joins the keys held (HOLD:
 * a key down with none down starts a new set). Running, the arp plays it and stock does not (-> 1); stopped,
 * stock plays it as ever and it stays held, so a HOLD set waits for PLAY. */
int kb_key_c(int t, int key, int down)
{
    struct live *L;
    int i, bit;
    if (MIDI_MODE || t < 0 || t > 7 || key < 0 || key > 15)
        return 0;
    defaults();
    L = &kb_live[t];
    bit = 1 << key;
    if (!os_t[t].v[A_MODE]) {
        if (L->n || L->down)
            kb_arp_reset(t);
        return 0;
    }
    if (down) {
        int note = kb_pos(t, key);
        if (os_t[t].v[A_HOLD] && !L->down)
            L->n = 0;
        L->down = (uint16_t)(L->down | bit);
        for (i = 0; i < L->n && L->key[i] != key; i++)
            ;
        if (i < L->n) {
            L->note[i] = (int8_t)note;
        } else {
            if (L->n >= MAXHELD)
                live_drop(L, 0);
            L->note[L->n] = (int8_t)note;
            L->key[L->n] = (uint8_t)key;
            L->n = (uint8_t)(L->n + 1);
        }
        take_timer();
        LEDS(0);
        if (os_win)
            os_draw();
        if (SCHED == 1) {
            L->ate = (uint16_t)(L->ate | bit);
            return 1;
        }
        L->ate = (uint16_t)(L->ate & ~bit);
        return 0;
    }
    L->down = (uint16_t)(L->down & ~bit);
    if (!os_t[t].v[A_HOLD])
        for (i = 0; i < L->n; i++)
            if (L->key[i] == key) {
                live_drop(L, i);
                break;
            }
    LEDS(0);
    if (os_win)
        os_draw();
    if (L->ate & bit) {
        L->ate = (uint16_t)(L->ate & ~bit);
        return 1;
    }
    return 0;
}

/* ---- ARP: the engine (DIGISEQ for Digitakt's arp_next) --------------------------------------- */
enum { AM_UP, AM_DOWN, AM_UPDN, AM_UPDN2, AM_CONV, AM_DIV, AM_PINKY, AM_THUMB, AM_ORDER, AM_RAND, AM_SHUF };

static void kb_hold(struct parp *a, const struct live *L)
{
    int i, j, n = L->n;
    int8_t x;
    if (n > MAXHELD)
        n = MAXHELD;
    for (i = 0; i < n; i++)
        a->order[i] = a->held[i] = L->note[i];
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && a->held[j - 1] > a->held[j]; j--) {
            x = a->held[j];
            a->held[j] = a->held[j - 1];
            a->held[j - 1] = x;
        }
    a->nheld = (uint8_t)n;
}
static int arp_period(int mode, int m)
{
    switch (mode) {
    case AM_UPDN:  return m < 2 ? 1 : 2 * m - 2;
    case AM_UPDN2: return 2 * m;
    case AM_PINKY:
    case AM_THUMB: return m < 2 ? 1 : 2 * (m - 1);
    default:       return m;
    }
}
static int conv_index(int p, int m) { int k = p / 2; return (p & 1) ? m - 1 - k : k; }
static int arp_index(struct parp *a, int mode, int p, int m)
{
    switch (mode) {
    case AM_DOWN:  return m - 1 - p;
    case AM_UPDN:  return p < m ? p : 2 * m - 2 - p;
    case AM_UPDN2: return p < m ? p : 2 * m - 1 - p;
    case AM_CONV:  return conv_index(p, m);
    case AM_DIV:   return conv_index(m - 1 - p, m);
    case AM_PINKY: return m < 2 ? 0 : (p & 1) ? m - 1 : p / 2;
    case AM_THUMB: return m < 2 ? 0 : (p & 1) ? p / 2 + 1 : 0;
    case AM_RAND:  return (int)(xorshift(&kb_rnd) % (uint32_t)m);
    case AM_SHUF:  return a->perm[p % (MAXHELD * 4)];
    default:       return p;                /* UP, ORDER */
    }
}
static void arp_shuffle(struct parp *a, int m)
{
    int i, j;
    uint8_t x;
    for (i = 0; i < m; i++)
        a->perm[i] = (uint8_t)i;
    for (i = m - 1; i > 0; i--) {
        j = (int)(xorshift(&kb_rnd) % (uint32_t)(i + 1));
        x = a->perm[i];
        a->perm[i] = a->perm[j];
        a->perm[j] = x;
    }
}
static int kb_arp_next(int t, int slicer)  /* the next note's place */
{
    struct parp *a = &kb_arp[t];
    const int8_t *u = os_t[t].v;
    int n, rng = clampi(u[A_RNG], 1, 4), mode = clampi(u[A_MODE] - 1, 0, 10), rpt = clampi(u[A_RPT], 1, 4);
    int m, period, idx, oct, note;
    int8_t tn[12];
    const int8_t *list;
    kb_hold(a, &kb_live[t]);
    n = a->nheld;
    if (n < 1)
        return 0;
    {
        int tonic;
        oct = slicer ? 16 : kb_tones(t, tn, &tonic);
    }       /* an octave: the scale's notes, or 16 slices */
    m = n * rng;
    period = arp_period(mode, m);
    if (a->p >= period)
        a->p = 0;
    if (mode == AM_SHUF && a->p == 0 && a->rep == 0)
        arp_shuffle(a, m);
    idx = arp_index(a, mode, a->p, m);
    if (idx < 0 || idx >= m)
        idx = 0;
    if (!u[A_WALK])
        a->walk = 0;
    list = mode == AM_ORDER ? a->order : a->held;
    note = list[idx % n] + oct * (idx / n) + a->walk;
    if (++a->rep >= rpt) {
        a->rep = 0;
        if (++a->p >= period) {
            int w = a->walk + u[A_WALK];
            a->p = 0;
            a->walk = (int8_t)(w > 48 || w < -48 ? 0 : w);
        }
    }
    return note;
}

/* while the Octatrack records live: the arp's note on its step (a trig, its PTCH or STRT lock) */
static void kb_rec(int t, int ptn, int s, int slicer, int v)
{
    uint8_t *tr, *lk;
    int byte, bit;
    if (s < 0 || s > 63 || ptn != UI_PTN)
        return;
    tr = trac_of(t, ptn);
    lk = tr + LOCK0 + s * 32;
    byte = 7 - (s >> 3);
    bit = 1 << (s & 7);
    tr[byte] |= (uint8_t)bit;
    tr[MASK_TL + byte] &= (uint8_t)~bit;
    tr[MASK_SL + byte] &= (uint8_t)~bit;
    if (slicer)
        lk[FLAT_STRT] = (uint8_t)v;
    else
        lk[FLAT_PTCH] = (uint8_t)v;
    kb_recptn[t] = (uint8_t)ptn;
    kb_recmask |= (uint8_t)(1u << t);
    kb_recorded |= (uint8_t)(1u << t);
}

/* the sequencer tick, right after the step builder built track t's coming step (n: its lock slot, -1 the
 * staging). An ARP track with keys held, the sequencer running: a step SPEED says plays gets the arp's note
 * (a trig if it had none, its PTCH / STRT lock), any other step's trig turns trigless (its locks only). */
void kb_on_step(unsigned t, int lock_slot, unsigned bank, unsigned ptn, unsigned step)
{
    struct parp *a;
    const uint8_t *part;
    unsigned kind, idx;
    uint32_t blk;
    int dup, slicer, v;
    (void)bank;
    (void)step;
    if (t > 7 || !os_ready || MIDI_MODE)
        return;
    a = &kb_arp[t];
    kind = U32(KIND + 4u * t);
    if (kind == 29 && U32(COUNT + 4u * t) == 1) {     /* the track's scale, as a trig shows it */
        unsigned sc = U32(LENGTH + 4u * t) / SCALE_UNIT;
        if (sc && sc < 64)
            kb_scl[t] = (uint8_t)sc;
    }
    if (!os_t[t].v[A_MODE] || SCHED != 1 || !kb_live[t].n) {
        a->run = 0;
        return;
    }
    part = kb_part();
    (void)part;
    slicer = slice_notes((int)t);
    idx = U8(STEPCTR + t);
    dup = a->run && idx == a->last;
    if (!dup) {
        if (!a->run) {
            a->run = 1;
            a->elapsed = 0;
            a->p = a->rep = 0;
            a->walk = 0;
        } else {
            a->elapsed++;
        }
        a->last = (uint8_t)idx;
        a->fire = a->elapsed % spd_steps[clampi(os_t[t].v[A_SPD], 0, 5)] == 0;
        if (a->fire)
            a->out = (int16_t)kb_arp_next((int)t, slicer);
    }
    if (!a->fire) {
        if (kind == 29)
            U32(KIND + 4u * t) = 1;                    /* the arp plays in place of the track's trigs */
        return;
    }
    blk = lock_slot < 0 ? STAGE + 32u * t : PENDING + 32u * ((unsigned)lock_slot * 8u + t);
    if (kind != 29) {                                  /* a trig of its own (DRUMMER's recipe) */
        unsigned i;
        for (i = 0; i < 32; i++)
            U8(blk + i) = 0xff;
        U32(KIND + 4u * t) = 29;
        U32(COUNT + 4u * t) = 1;
        U32(MTIME + 4u * t) = 0;
        U32(LENGTH + 4u * t) = SCALE_UNIT * kb_scl[t];
    }
    if (slicer) {
        v = kb_strt(a->out);
        U8(blk + FLAT_STRT) = (uint8_t)v;
    } else {
        v = kb_raw((int)t, a->out);
        U8(blk + FLAT_PTCH) = (uint8_t)v;
    }
    if (!dup && LIVE_REC && !GRID_REC)
        kb_rec((int)t, (int)ptn, (int)idx, slicer, v);
}

/* UI timer: what ARP recorded, into the battery-backed copy with the edited marks */
static void kb_rec_flush(void)
{
    int t;
    uint8_t m = kb_recmask;
    if (!m)
        return;
    kb_recmask &= (uint8_t)~m;
    for (t = 0; t < 8; t++)
        if ((m >> t) & 1)
            trac_done(t, kb_recptn[t]);
}
static int kb_take_over(void)           /* the recording stopped: the ARP tracks it wrote go OFF */
{
    int t, n = 0;
    uint8_t m = kb_recorded;
    kb_recorded = 0;
    for (t = 0; t < 8; t++)
        if ((m >> t) & 1 && os_t[t].v[A_MODE]) {
            os_t[t].v[A_MODE] = 0;
            kb_arp_reset(t);
            n++;
        }
    if (n)
        LEDS(0);
    return n;
}

/* a track's KEY changed: the type written again (it snaps to the KEY), the keys' LEDs */
static void kb_changed(int t)
{
    if (still_here(t) && os_t[t].held && !taking())
        type_write(t);
    LEDS(0);
    os_draw();
}

/* the ARP page's picture: the 16 keys, the ones held filled */
static void kb_draw_keys(int t)
{
    int w = 6, x0 = (WINW - (16 * w - 1)) / 2, k, i;
    const struct live *L = &kb_live[t];
    for (k = 0; k < 16; k++) {
        int x = x0 + k * w, on = 0;
        for (i = 0; i < L->n; i++)
            if (L->key[i] == k)
                on = 1;
        if (on)
            fill(x, 52, x + 4, 60);
        else
            box(x, 55, x + 4, 60);
    }
}

/* FUNC + AMP on an audio track (the page-key handler, octaseq.s os_src): the track's ARP page (-> 1, AMP
 * stock's no more). FUNC + AMP again while it shows: it closes and stock's AMP SETUP opens (-> 0). */
static uint8_t amp_ours = 0;
int os_amp_c(int edge)
{
    if (edge != 1) {
        if (amp_ours) {
            amp_ours = 0;
            return 1;                       /* our combo's release */
        }
        return 0;
    }
    if (!FUNC_HELD || MIDI_MODE)
        return 0;
    if (os_win && os_arpv) {
        os_close();                         /* again: AMP SETUP */
        return 0;
    }
    if (os_win)
        os_close();
    defaults();
    amp_ours = 1;
    os_open_arp();
    return 1;
}
