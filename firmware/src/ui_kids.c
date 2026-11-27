/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP KIDS (ROBO BEAT): the FM-1 as a groovebox a five-year-old can play.
 *
 * One button, one job: no pages, no menus, nothing held to reach something else. The same engine, sequencer and
 * sounds as SLOOP; only the panel and the screen change. The screen is a clock: the loops of the four friends as
 * four rings, 16 steps round, the hand going round: what plays when. The robot in the middle answers what the child
 * does (a key: it looks there, hops, raises that hand, a note flies off); it dances to the beat only when asked (HOME).
 * What the sequencer plays lights its chest lamps (one per friend).
 *
 *   keys            play the friend picked (the drum friend: 16 drums on the white keys)
 *   FX SEL ENV LFO  pick a friend: 1 PIANO (blue), 2 BASS (green), 3 STAR (yellow), 4 DRUMS (orange)
 *   ALGORITHM       pick a friend too
 *   PRESETS         the friend's sound (a short list of sounds that are fun on their own)
 *   SELECT          tempo (slow 60 .. fast 180)
 *   KNOB 1..4       each friend's volume (the knob of its colour)
 *   PLAY            play / stop
 *   REC             record into the loop (stopped: 4 counts, then it records); hold: clear the friend's loop
 *   SEQ             STEP mode on / off: the friend's grid full screen, a row per sound (drums: 11 sounds; the others:
 *                   do re mi so la over 2 octaves) and 16 steps; the black keys pick the row, the white keys put a
 *                   step on it / take it off
 *   EDIT            undo (again: redo)
 *   GLO             a ready-made loop for the friend (drums: 7 beats; the others: 3 tunes), then none
 *   ARP             sparkle: the friend's arpeggiator on / off
 *   SAVE            the friend goes to sleep (mute) / wakes up
 *   HOME            the robot dances: off, JUMP, WAVE, ROBOT, SPIN
 *   OCT- / OCT+     lower / higher (both: back to the middle)
 *   HOME + SAVE     held 3 s: the grown-up SLOOP (and back again)
 *
 * The keys play in C major, every key in tune: white keys as they are, a black key the white key below it (SNAP).
 * Recording counts in one bar with the click and quantises to the grid; a cleared or overwritten loop is one
 * undo away. Everything is kept by SLOOP's autosave. */
#ifndef UI_SMALL
#define UI_SMALL
#endif

/* ------------------------------------------------------------ friends --- */
#define KD_NSND 8u
typedef struct { uint8_t eng; const char *name; } kd_snd_t;
/* the sounds of the three synth friends: a factory preset of an engine, found by name (the order of the factory
 * lists may change, a name does not); the drum friend: kits by name */
static const kd_snd_t KD_SND[NPART][KD_NSND] = {
    {{4, "GRAND PNO"}, {1, "MUSIC BOX"}, {1, "XYLOPHONE"}, {1, "MARIMBA"}, {1, "GLOCKEN"}, {10, "STEEL PAN"},
     {7, "SOUL ORGAN"}, {5, "CHOIR AAH"}},
    {{0, "FUNK BASS"}, {4, "UP BASS"}, {3, "GB BASS"}, {10, "PLUCK BASS"}, {1, "FM BASS"}, {6, "FAT BASS"},
     {5, "WOW BASS"}, {0, "MONO BASS"}},
    {{3, "GAME LEAD"}, {5, "ROBOT"}, {0, "PAN FLUTE"}, {4, "LOFI FLUTE"}, {6, "ACCORDION"}, {10, "NYLON GTR"},
     {5, "HARMONICA"}, {5, "TALKBOX"}},
};
static const char *const KD_KIT[KD_NSND] = {"808", "ACOUSTIC", "909", "DISCO", "CHIP", "LATIN", "HOUSE", "JAZZ"};

/* ready-made beats (GLO): a 16-step mask per lane */
static const uint8_t KD_LANE[10] = {0, 2, 3, 4, 5, 13, 7, 14, 11, 15};   /* kick snare clap hat open shaker rim conga
                                                                         * crash cowbell */
#define KD_NBEAT 7u
static const uint16_t KD_BEAT[KD_NBEAT][10] = {
    {0x0501, 0x1010, 0, 0x5555, 0, 0, 0, 0, 0x0001, 0},         /* ROCK */
    {0x1111, 0, 0x1010, 0x1111, 0x4444, 0, 0, 0, 0, 0},         /* DISCO */
    {0x0489, 0x1010, 0, 0x5555, 0, 0, 0, 0, 0, 0},              /* HIP HOP */
    {0x0405, 0x1010, 0, 0xFFFF, 0, 0, 0, 0, 0, 0x1111},         /* FUNK */
    {0x0909, 0, 0, 0, 0, 0xFFFF, 0x1449, 0x8080, 0, 0},         /* LATIN */
    {0x1111, 0, 0x1010, 0xAAAA, 0x4444, 0, 0, 0, 0, 0},         /* DANCE */
    {0x0101, 0xD010, 0, 0, 0, 0, 0, 0, 0x0001, 0},              /* MARCH */
};
static const char *const KD_BEAT_NAME[KD_NBEAT] = {"ROCK", "DISCO", "HIP HOP", "FUNK", "LATIN", "DANCE", "MARCH"};

/* ready-made tunes (SEQ): 16 steps, a MIDI note or 0 (rest); the piano friend's first one plays chords */
#define KD_NTUNE 3u
static const uint8_t KD_TUNE[NPART][KD_NTUNE][16] = {
    {{60, 0, 0, 0, 0, 0, 60, 0, 65, 0, 0, 0, 67, 0, 0, 0},                       /* chords: C . C . F . G */
     {60, 0, 64, 0, 67, 0, 72, 0, 67, 0, 64, 0, 60, 0, 67, 0},
     {72, 0, 67, 0, 64, 0, 67, 0, 69, 0, 67, 0, 64, 0, 62, 0}},
    {{48, 0, 0, 48, 0, 0, 55, 0, 48, 0, 0, 48, 0, 55, 57, 0},
     {48, 0, 60, 0, 48, 0, 60, 0, 53, 0, 65, 0, 55, 0, 67, 0},
     {48, 0, 52, 0, 55, 0, 57, 0, 60, 0, 57, 0, 55, 0, 52, 0}},
    {{72, 0, 76, 0, 79, 0, 76, 0, 74, 0, 77, 0, 79, 0, 0, 0},
     {84, 79, 76, 79, 84, 79, 76, 79, 86, 81, 77, 81, 86, 81, 77, 81},
     {79, 0, 0, 76, 0, 0, 72, 0, 74, 0, 76, 0, 0, 0, 0, 0}},
};
static const char *const KD_DANCE_NAME[5] = {"STAND", "JUMP!", "WAVE!", "ROBOT!", "SPIN!"};
/* STEP mode, the black keys: the drum friend's 11 sounds (lanes), the others' 11 notes (C major pentatonic) */
static const uint8_t KD_PEN_LANE[11] = {0, 2, 3, 4, 5, 7, 9, 10, 11, 13, 15};
static const char *const KD_PEN_DRUM[11] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN HAT", "RIM", "LOW TOM", "HI TOM",
                                            "CRASH", "SHAKER", "COWBELL"};
static const uint8_t KD_PENTA[11] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24};
static const uint8_t KD_BASE[NPART] = {60, 48, 72};
static const char *const KD_ROW_DRUM[11] = {"KICK", "SNR", "CLAP", "HAT", "OHAT", "RIM", "LTOM", "HTOM", "CRSH", "SHKR",
                                            "BELL"};
static const uint8_t KD_LANE_ROW[16] = {0, 0, 1, 2, 3, 4, 3, 5, 1, 6, 7, 8, 8, 9, 6, 10};   /* a lane's row (the lanes
                                                                         * without one: the nearest sound's) */
static const char *const KD_SOLFA[12] = {"DO", "", "RE", "", "MI", "FA", "", "SO", "", "LA", "", "TI"};
/* a colour per note (C red .. B purple) and per drum sound: the same colour on the black key and on its steps */
static const uint16_t KD_PC_COL[12] = {RGB(240, 50, 50), 0, RGB(255, 140, 20), 0, RGB(255, 220, 30), RGB(150, 220, 40), 0,
                                       RGB(40, 200, 90), 0, RGB(40, 150, 255), 0, RGB(170, 90, 240)};
static const uint16_t KD_LANE_COL[16] = {RGB(240, 50, 50), 0, RGB(255, 140, 20), RGB(255, 220, 30), RGB(150, 220, 40),
                                         RGB(40, 200, 90), 0, RGB(40, 200, 200), 0, RGB(40, 150, 255), RGB(90, 110, 255),
                                         RGB(170, 90, 240), 0, RGB(240, 90, 200), 0, RGB(200, 160, 120)};

/* ---------------------------------------------------------------- state --- */
#define KD_NP 14u                                   /* flying notes and stars */
enum { KP_NONE, KP_TEXT, KP_VOL };
static struct {
    uint8_t dance, swallow, hs_both, rec_on, clearing, sleep, step;
    uint8_t snd[NTRK], beat, tune[NPART], pen[NTRK];
    uint8_t s_tempo, s_count, s_qoff;               /* the REC screen's settings, given back on leaving */
    int16_t s_click;
    uint32_t combo_t0, rec_t0, idle_ms, step_sess;
    uint8_t rec_prev, wait_prev;
    uint8_t aud_on, aud_trk, aud_note, aud_t;       /* STEP mode: a note heard from the UI, its time left */
    int16_t hy, hv;                                 /* the hop: height and speed (1/16 px) */
    int16_t arm[2], joy, surprise;
    int8_t look;
    uint8_t act[NTRK];
    uint8_t cell_t[NTRK], cell_s[NTRK];             /* the step that just played: it pops */
    int8_t last_ph[NTRK];
    uint8_t pop, pop_t, pop_arg;
    uint16_t pop_col;
    char pop_txt[16];
    struct { int16_t x, y, vx, vy; uint8_t life, kind; uint16_t col; } p[KD_NP];
    uint32_t rnd;
} kd;
/* the keyboard as drawn: key k (0 = F3 .. 26 = G5): its x (left edge), black or not, its white key number */
static uint8_t kd_kw[27];
static uint32_t kd_black;                           /* bit per key */
UI_SMALL static void kd_keys_init(void)
{
    uint32_t k, w = 0;
    kd_black = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t pc = (53u + k) % 12u;
        if ((0x54Au >> pc) & 1u) {                  /* C# D# F# G# A# */
            kd_black |= 1u << k;
            kd_kw[k] = (uint8_t)(w - 1u);           /* (the white key left of it) */
        } else {
            kd_kw[k] = (uint8_t)w++;
        }
    }
}
UI_SMALL static uint32_t kd_black_n(uint32_t k)     /* the black key's number 0..10 */
{
    uint32_t n = 0, i;
    for (i = 0; i < k; i++)
        n += (kd_black >> i) & 1u;
    return n;
}


UI_SMALL static uint32_t kd_rand(void)
{
    kd.rnd = kd.rnd * 1664525u + 1013904223u;
    return kd.rnd >> 16;
}
UI_SMALL static void kd_say(const char *s, uint16_t c)
{
    str_cpy(kd.pop_txt, s, sizeof kd.pop_txt);
    kd.pop = KP_TEXT;
    kd.pop_col = c;
    kd.pop_t = 45;
}

/* ------------------------------------------------------------- sounds --- */
UI_SMALL static int kd_find(uint32_t f, uint32_t i, uint32_t *pi)
{
    uint32_t k;
    if (f == TRK_DRUM) {
        for (k = 0; k < DRUM_KITS; k++)
            if (str_eq(DRUM_KIT_NAMES[k], KD_KIT[i % KD_NSND])) {
                *pi = k;
                return 1;
            }
        return 0;
    } else {
        const kd_snd_t *s = &KD_SND[f % NPART][i % KD_NSND];
        const engine_t *e = ENGINES[s->eng % NENGINES];
        for (k = 0; k < e->npresets; k++)
            if (str_eq(e->presets[k].name, s->name)) {
                *pi = k;
                return 1;
            }
    }
    return 0;
}
UI_SMALL static void kd_load(uint32_t f, uint32_t i)
{
    uint32_t pi;
    kd.snd[f % NTRK] = (uint8_t)(i % KD_NSND);
    if (!kd_find(f, i, &pi))
        return;
    if (f == TRK_DRUM) {
        TDRUM->p[P_E0] = (int16_t)pi;
        audition_lane(0);
    } else {
        track_t *t = &trk[f];
        uint32_t e = KD_SND[f][i % KD_NSND].eng;
        if (t->eng_req != e)
            set_engine_of(t, e);
        apply_preset_to(t, pi);
    }
}
UI_SMALL static const char *kd_snd_name(uint32_t f)
{
    return f == TRK_DRUM ? KD_KIT[kd.snd[f] % KD_NSND] : KD_SND[f % NPART][kd.snd[f % NTRK] % KD_NSND].name;
}
/* the sound a friend has now, in its list (else the list's first) */
UI_SMALL static void kd_snd_sync(uint32_t f)
{
    uint32_t i, pi;
    kd.snd[f] = 0;
    for (i = 0; i < KD_NSND; i++)
        if (kd_find(f, i, &pi) && (f == TRK_DRUM ? (uint32_t)TDRUM->p[P_E0] == pi
                                                 : trk[f].eng_req == KD_SND[f][i].eng && !trk[f].user && trk[f].preset == pi))
            kd.snd[f] = (uint8_t)i;
}

/* ------------------------------------------------------- the patterns --- */
UI_SMALL static void kd_beat(uint32_t n)             /* n = 0: none, else KD_BEAT[n - 1] */
{
    track_t *t = TDRUM;
    uint32_t s, l;
    undo_mark(t, (undo_sess += 4u) | 3u);
    fm1_irq_off();
    steps_clear(t);
    t->p[P_SLEN] = 16;
    if (n)
        for (l = 0; l < 10u; l++)
            for (s = 0; s < 16u; s++)
                if ((KD_BEAT[n - 1u][l] >> s) & 1u)
                    dstep_set(&t->dstep[s], KD_LANE[l], LV_NORM, 0);
    fm1_irq_on();
    kd_say(n ? KD_BEAT_NAME[n - 1u] : "NO BEAT", TE_COL_DEF[3]);
    if (n && !song.playing)
        transport_req = 1;
}
/* the diatonic triad (C major) on note n */
UI_SMALL static uint32_t kd_up2(uint32_t n)
{
    uint32_t k = 0;
    do {
        n++;
        if ((0xAB5u >> (n % 12u)) & 1u)
            k++;
    } while (k < 2u);
    return n;
}
UI_SMALL static void kd_tune(uint32_t f, uint32_t n)  /* n = 0: none, else KD_TUNE[f][n - 1] */
{
    track_t *t = &trk[f % NPART];
    uint32_t s;
    undo_mark(t, (undo_sess += 4u) | 3u);
    fm1_irq_off();
    steps_clear(t);
    t->p[P_SLEN] = 16;
    if (n)
        for (s = 0; s < 16u; s++) {
            step_t *st = &t->step[s];
            uint32_t note = KD_TUNE[f % NPART][n - 1u][s];
            if (!note)
                continue;
            st->time = ST_NOTE;
            st->note[0] = (uint8_t)note;
            st->n = 1;
            st->vel = 100;
            if (f == 0u && n == 1u && t->p[P_VOICE] == V_POLY) {
                st->note[1] = (uint8_t)kd_up2(note);
                st->note[2] = (uint8_t)kd_up2(st->note[1]);
                st->n = 3;
            }
        }
    fm1_irq_on();
    if (n) {
        char b[8] = "TUNE 1";
        b[5] = (char)('0' + n);
        kd_say(b, TE_COL_DEF[f % NPART]);
        if (!song.playing)
            transport_req = 1;
    } else {
        kd_say("NO TUNE", TE_COL_DEF[f % NPART]);
    }
}

/* ------------------------------------------------------- enter / leave --- */
UI_SMALL static void kd_step_mode(int on);
UI_SMALL static void kids_enter(void)
{
    uint32_t l, i;
    kids_on = 1;
    ui.menu = 0;
    layer_unlock();
    ly_lock = LY_PLAY;
    vis_on = 0;
    ui.sheet = 0;
    song.seq_mode = 0;
    punch.hold = 0;
    thr_req = 0;
    for (l = 0; l < LY_COUNT; l++)                  /* no layer: the keys always play */
        ly_bit[l] = 0;
    dyn_bit[0] = dyn_bit[1] = 0;
    kd.s_tempo = rec_tempo, kd.s_count = rec_count, kd.s_qoff = rec_quant_off, kd.s_click = song.g[G_CLOCK];
    rec_tempo = 1;                                  /* REC: a bar of counts at the tempo, never a free take */
    rec_count = 1;
    rec_quant_off = 0;
    song.g[G_CLOCK] = CLICK_REC;                    /* the click while recording */
    arrangement_enabled = 0;
    song.solo = 0;
    for (i = 0; i < NPART; i++) {                   /* C major, every key in tune */
        trk[i].p[P_ROOT] = 0;
        trk[i].p[P_SCALE] = 1;
        trk[i].p[P_QUANT] = 1;
        trk[i].p[P_CHORD] = 0;
    }
    song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM], 60, 180);
    song.octave = 0;
    if (project_empty())
        for (i = 0; i < NTRK; i++)
            kd_load(i, 0);
    for (i = 0; i < NTRK; i++)
        kd_snd_sync(i);
    led_pos_init();
    kd_keys_init();
    for (i = 0; i < NPART; i++)
        kd.pen[i] = 0;
    kd.pen[TRK_DRUM] = 0;
    kd.step = 0;
    kd.idle_ms = fm1_ms;
    kd.rnd ^= fm1_ms;
    lcd_fill(0, 0, 240, 240, C_BLACK);
}
UI_SMALL static void kids_leave(void)
{
    kids_on = 0;
    kd_step_mode(0);
    layers_init();
    rec_tempo = kd.s_tempo, rec_count = kd.s_count, rec_quant_off = kd.s_qoff, song.g[G_CLOCK] = kd.s_click;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    go_home();
    ui.force = 1;
}
/* HOME + SAVE held 3 s: kids <-> SLOOP, from either side; the buttons are then ignored until all are up */
UI_SMALL static int kids_combo(void)
{
    uint32_t both = (1u << panel.btn[B_HOME]) | (1u << panel.btn[B_SAVE]);
    if (kd.swallow) {
        fm1_input_edges(0);
        fm1_input_note_edges();
        if (fm1_in.buttons & 0x3FFFu)
            return 1;
        kd.swallow = 0;
        ui.home_t0 = 0;
        return 1;
    }
    if ((fm1_in.buttons & both) != both) {
        kd.combo_t0 = 0;
        return 0;
    }
    if (!kd.combo_t0) {
        kd.combo_t0 = fm1_ms | 1u;
    } else if (fm1_ms - kd.combo_t0 > 3000u) {
        kd.combo_t0 = 0;
        kd.swallow = 1;
        if (kids_on)
            kids_leave();
        else
            kids_enter();
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------- STEP --- */
/* STEP mode: the keys are the STEP layer's (seq.c key_down: lk_q events, nothing sounds), locked on with a
 * button bit no button has */
#define KD_STEP_BIT (1u << 20)
UI_SMALL static void kd_aud_off(void)
{
    if (kd.aud_on) {
        fm1_irq_off();
        trk_note_off(&trk[kd.aud_trk % NPART], kd.aud_note);
        fm1_irq_on();
        kd.aud_on = 0;
    }
}
UI_SMALL static void kd_aud(uint32_t f, uint32_t note)       /* hear a note or a drum sound (lane) now */
{
    if (f == TRK_DRUM) {
        audition_lane(note);
        return;
    }
    kd_aud_off();
    fm1_irq_off();
    trk_note_on(&trk[f % NPART], note, 100);
    fm1_irq_on();
    kd.aud_on = 1, kd.aud_trk = (uint8_t)f, kd.aud_note = (uint8_t)note, kd.aud_t = 14;
}
UI_SMALL static void kd_step_mode(int on)
{
    kd_aud_off();
    kd.step = (uint8_t)on;
    ly_bit[LY_STEP] = on ? KD_STEP_BIT : 0u;
    ly_lock = on ? LY_STEP : LY_PLAY;
    kd.step_sess = (undo_sess += 4u) | 3u;          /* one undo for what this STEP session writes */
}
UI_SMALL static uint32_t kd_pen_note(uint32_t f)    /* what the friend's pen writes: a note (a lane on drums) */
{
    if (f == TRK_DRUM)
        return KD_PEN_LANE[kd.pen[f] % 11u];
    return (uint32_t)clamp((int32_t)KD_BASE[f % NPART] + KD_PENTA[kd.pen[f] % 11u] + 12 * song.octave, 0, 127);
}
UI_SMALL static const char *kd_pen_name(uint32_t f)
{
    return f == TRK_DRUM ? KD_PEN_DRUM[kd.pen[f] % 11u] : KD_SOLFA[kd_pen_note(f) % 12u];
}
UI_SMALL static uint16_t kd_note_col(uint32_t f, uint32_t n)  /* a note's (a lane's) colour */
{
    return f == TRK_DRUM ? KD_LANE_COL[n & 15u] : KD_PC_COL[n % 12u];
}
/* a key in STEP mode: a black key picks the pen (and plays it), a white key turns its step on / off */
UI_SMALL static void kd_step_key(uint32_t k)
{
    uint32_t f = song.sel % NTRK, pen;
    track_t *t = &trk[f];
    if ((kd_black >> k) & 1u) {
        kd.pen[f] = (uint8_t)kd_black_n(k);
        kd_aud(f, kd_pen_note(f));
        kd_say(kd_pen_name(f), kd_note_col(f, kd_pen_note(f)));
        return;
    }
    pen = kd_pen_note(f);
    undo_mark(t, kd.step_sess);
    fm1_irq_off();
    if (t->p[P_SLEN] != 16)
        t->p[P_SLEN] = 16;
    if (f == TRK_DRUM) {
        dstep_t *d = &t->dstep[kd_kw[k] & 15u];
        if (dstep_has(d, pen))
            dstep_clr(d, pen), pen = 0xFFu;
        else
            dstep_set(d, pen, LV_NORM, 0);
    } else {
        step_t *s = &t->step[kd_kw[k] & 15u];
        if (s->time == ST_NOTE && s->n && s->note[0] == pen) {
            memset(s, 0, sizeof *s);
            s->time = ST_REST;
            pen = 0xFFu;
        } else {
            memset(s, 0, sizeof *s);
            s->time = ST_NOTE;
            s->note[0] = (uint8_t)pen;
            s->n = 1;
            s->vel = 100;
        }
    }
    fm1_irq_on();
    if (pen != 0xFFu) {
        if (!song.playing)
            kd_aud(f, pen);
        if (!song.playing)
            transport_req = 1;                      /* the first step: the loop starts, it is heard at once */
    }
}

UI_SMALL static void kd_rec_press(void)
{
    kd.rec_prev = song.rec;
    kd.wait_prev = rec_wait;
    if (song.rec || rec_wait || ci_on) {
        song.rec = 0;
        rec_wait = 0;
    } else if (song.playing) {
        rec_begin();
        kd_say("REC!", TE_RED);
    } else {
        rec_wait = 1;                               /* PLAY with REC armed: 4 counts, then it records */
        transport_req = 1;
    }
}
UI_SMALL static void kids_input(void)
{
    uint32_t pressed = fm1_input_edges(0), notes = fm1_input_note_edges(), id, k;
    uint32_t hb = 1u << panel.btn[B_HOME], sb = 1u << panel.btn[B_SAVE], rb = 1u << panel.btn[B_REC];
    track_t *t = TSEL;
    int32_t s;
    enc_hold = 0;
    if (pressed || notes) {
        ui_input_ms = fm1_ms;
        if (kd.sleep)
            kd.surprise = 20;
        kd.idle_ms = fm1_ms;
    }
    pc_poll();
    midi_chan_fix();
    fm6_poll();
    if (notes) {                                     /* the robot looks at the key, hops, raises that hand; a note flies
                                                     * up from the key */
        for (k = 0; k < 27u; k++)
            if ((notes >> k) & 1u) {
                uint32_t j;
                kd.look = (int8_t)(((int32_t)k - 13) / 3);
                kd.arm[k >= 13u] = 512;
                for (j = 0; j < KD_NP && kd.p[j].life; j++)
                    ;
                if (j < KD_NP) {
                    kd.p[j].life = 24;
                    kd.p[j].kind = (uint8_t)(kd.step || song.sel == TRK_DRUM);
                    kd.p[j].col = TE_COL_DEF[song.sel % NTRK];
                    kd.p[j].x = (int16_t)(120 + ((int32_t)k - 13) * 2);
                    kd.p[j].y = 104;
                    kd.p[j].vx = (int16_t)(k < 13u ? -1 : 1);
                    kd.p[j].vy = -2;
                }
            }
        if (kd.hy == 0)
            kd.hv = 60;
        kd.joy = 10;
    }
    while (lk_r != lk_w) {                           /* STEP mode: the keys (seq.c key_down) */
        uint32_t e = lk_q[lk_r % LKQ];
        lk_r++;
        if (kd.step && (e & 0x80u) && (e & 0x7Fu) < 27u)
            kd_step_key(e & 0x7Fu);
    }
    if (kd.aud_on && !--kd.aud_t)
        kd_aud_off();
    /* HOME and SAVE act on release, unless both were down (the way to SLOOP) */
    if ((fm1_in.buttons & (hb | sb)) == (hb | sb))
        kd.hs_both = 1;
    {
        static uint32_t prev;
        uint32_t up = prev & ~fm1_in.buttons & (hb | sb);
        prev = fm1_in.buttons;
        if (up && !kd.hs_both) {
            if (up & hb) {
                kd.dance = (uint8_t)((kd.dance + 1u) % 5u);
                kd_say(KD_DANCE_NAME[kd.dance], C_WHITE);
            }
            if (up & sb) {
                t->p[P_MUTE] = (int16_t)!t->p[P_MUTE];
                kd_say(t->p[P_MUTE] ? "ZZZ..." : "HELLO!", TE_COL_DEF[song.sel % NTRK]);
            }
        }
        if (!(fm1_in.buttons & (hb | sb)))
            kd.hs_both = 0;
    }
    /* REC: a tap records (or stops recording); held 2 s: the friend's loop is cleared (the tap undone first) */
    if (pressed & rb) {
        kd.rec_on = 1;
        kd.rec_t0 = fm1_ms;
        kd_rec_press();
    }
    if (kd.rec_on && (fm1_in.buttons & rb)) {
        if (!kd.clearing && fm1_ms - kd.rec_t0 >= 700u) {
            song.rec = kd.rec_prev;
            rec_wait = kd.wait_prev;
            kd.clearing = 1;
        }
        if (kd.clearing && fm1_ms - kd.rec_t0 >= 2000u) {
            undo_mark(t, (undo_sess += 4u) | 3u);
            fm1_irq_off();
            steps_clear(t);
            t->nheld = 0;
            t->arp_phys = 0;
            fm1_irq_on();
            if (song.sel == TRK_DRUM)
                kd.beat = 0;
            else
                kd.tune[song.sel] = 0;
            kd_say("CLEAN!", C_WHITE);
            kd.surprise = 20;
            kd.clearing = 0;
            kd.rec_on = 0;
        }
    } else {
        kd.rec_on = 0;
        kd.clearing = 0;
    }
    for (id = 0; id < 14u; id++) {
        if (!((pressed >> id) & 1u))
            continue;
        switch (panel_btn_of(id)) {
        case B_PLAY:
            transport_req = song.playing || ci_on ? 2 : 1;
            break;
        case B_FX: track_select(0); break;
        case B_SCL: track_select(1); break;
        case B_ENV: track_select(2); break;
        case B_LFO: track_select(3); break;
        case B_EDIT:
            if (undo_swap(undo.valid && undo.undone))
                kd_say("UNDO", C_WHITE);
            break;
        case B_GLO:                                 /* a ready-made loop for the friend */
            if (song.sel == TRK_DRUM) {
                kd.beat = (uint8_t)((kd.beat + 1u) % (KD_NBEAT + 1u));
                kd_beat(kd.beat);
            } else {
                kd.tune[song.sel] = (uint8_t)((kd.tune[song.sel] + 1u) % (KD_NTUNE + 1u));
                kd_tune(song.sel, kd.tune[song.sel]);
            }
            break;
        case B_SEQ:                                 /* STEP mode on / off */
            kd_step_mode(!kd.step);
            kd_say(kd.step ? "STEP" : "PLAY", C_WHITE);
            break;
        case B_ARP:
            if (!is_drum(t)) {
                t->p[P_AMODE] = (int16_t)(t->p[P_AMODE] ? 0 : 1);
                t->p[P_ARATE] = 2;                  /* 1/16 */
                t->p[P_AOCT] = 2;
                kd_say(t->p[P_AMODE] ? "SPARKLE!" : "NO SPARKLE", TE_COL_DEF[song.sel % NTRK]);
            }
            break;
        case B_OCTDN:
        case B_OCTUP: {
            uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
            if ((fm1_in.buttons & both) == both)
                song.octave = 0;
            else if (panel_btn_of(id) == B_OCTDN)
                song.octave = (int8_t)(song.octave > -2 ? song.octave - 1 : -2);
            else
                song.octave = (int8_t)(song.octave < 2 ? song.octave + 1 : 2);
            break;
        }
        default:
            break;
        }
    }
    if ((s = panel_enc(EN_ALGO)) != 0)
        track_select((uint32_t)clamp((int32_t)song.sel + (s > 0 ? 1 : -1), 0, NTRK - 1));
    if (kd.step && kd.step_sess && undo.trk != song.sel)
        kd.step_sess = (undo_sess += 4u) | 3u;       /* (another friend: its own undo)*/
    if ((s = panel_enc(EN_PRESET)) != 0) {
        uint32_t f = song.sel % NTRK;
        kd_load(f, (kd.snd[f] + (s > 0 ? 1u : KD_NSND - 1u)) % KD_NSND);
        kd_say(kd_snd_name(f), TE_COL_DEF[f]);
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {
        char b[12] = "SPEED ";
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + 4 * s, 60, 180);
        fmt_int(b + 6, song.g[G_BPM]);
        kd_say(b, C_WHITE);
    }
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) {
            int16_t *v = k == TRK_DRUM ? &song.g[G_DRLVL] : &trk[k].p[P_LEVEL];
            *v = (int16_t)clamp(*v + 4 * s, 0, 127);
            kd.pop = KP_VOL;
            kd.pop_arg = (uint8_t)k;
            kd.pop_t = 40;
        }
    if (song.rec || ci_on)
        kd.idle_ms = fm1_ms;
}

/* ---------------------------------------------------------------- LEDs --- */
/* ---------------------------------------------------------------- LEDs --- */
UI_SMALL static uint32_t kd_step_on(const track_t *t, uint32_t s, uint32_t *note)   /* step s holds something */
{
    if (is_drum(t)) {
        *note = KD_PEN_LANE[kd.pen[TRK_DRUM] % 11u];
        return dstep_mask(&t->dstep[s]) != 0u;
    }
    *note = t->step[s].note[0];
    return t->step[s].time == ST_NOTE && t->step[s].n;
}
UI_SMALL static int32_t kd_playhead(const track_t *t)         /* the step playing (0..15), -1: none */
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
    if (!song.playing || t->seq_abs == SEQ_NONE)
        return -1;
    return (int32_t)(t->seq_idx % len);
}
UI_SMALL static void kids_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, dl[FM1_NCOL] = {0};
    static const uint8_t FB[4] = {B_FX, B_SCL, B_ENV, B_LFO};
    uint32_t k, c, keys = 0, dim = 0, blink = (fm1_ms / 125u) & 1u, n;
    const track_t *t = TSEL;
    int32_t ph = kd_playhead(t);
    for (k = 0; k < 4u; k++)
        led_put(k == song.sel ? nl : dl, panel.btn[FB[k]], 1);
    led_put(nl, panel.btn[B_PLAY], play_led() || (ci_on && ci_u % BEAT_U < BEAT_U / 4u));
    led_put(nl, panel.btn[B_REC], song.rec != 0u || ((rec_wait || ci_on) && blink) || (kd.clearing && ((fm1_ms / 50u) & 1u)));
    led_put(t->p[P_MUTE] ? nl : dl, panel.btn[B_SAVE], 1);
    led_put(!is_drum(t) && t->p[P_AMODE] ? nl : dl, panel.btn[B_ARP], 1);
    led_put(kd.step ? nl : dl, panel.btn[B_SEQ], 1);
    led_put(kd.dance ? nl : dl, panel.btn[B_HOME], 1);
    led_put(dl, panel.btn[B_GLO], 1);
    led_put(dl, panel.btn[B_EDIT], 1);
    led_put(song.octave < 0 ? nl : dl, panel.btn[B_OCTDN], 1);
    led_put(song.octave > 0 ? nl : dl, panel.btn[B_OCTUP], 1);
    if (kd.step) {                                  /* the steps on the white keys, the play head blinks; the pen */
        for (k = 0; k < 27u; k++) {
            uint32_t on;
            if ((kd_black >> k) & 1u) {
                if (kd_black_n(k) == kd.pen[song.sel % NTRK] % 11u)
                    keys |= 1u << k;
                continue;
            }
            on = is_drum(t) ? dstep_has(&t->dstep[kd_kw[k]], KD_PEN_LANE[kd.pen[TRK_DRUM] % 11u]) : kd_step_on(t, kd_kw[k], &n);
            if ((int32_t)kd_kw[k] == ph)
                on = !on || blink;
            else if (!on && is_drum(t) && dstep_mask(&t->dstep[kd_kw[k]]))
                dim |= 1u << k;                     /* (another drum sound there) */
            if (on)
                keys |= 1u << k;
        }
    } else {
        keys = fm1_in.notes | keys_sounding(t);
    }
    for (k = 0; k < 27u; k++) {
        led_put(nl, 14u + k, (int)((keys >> k) & 1u));
        led_put(dl, 14u + k, (int)((dim >> k) & 1u));
    }
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led[c] = nl[c];
        fm1_led_dim[c] = (uint8_t)(dl[c] & ~nl[c]);
        fm1_led_bg[c] = 0;
    }
    fm1_led_bg_ns = 0;
}


/* -------------------------------------------------------------- drawing --- */
/* the robot's place and size: feet at (kd_cx, kd_by), scale kd_sx / kd_sy (1/256; x shrinks as it spins) */
static int32_t kd_cx, kd_by, kd_sx, kd_sy;
UI_SMALL static int32_t KX(int32_t x) { return kd_cx + x * kd_sx / 256; }
UI_SMALL static int32_t KY(int32_t y) { return kd_by + y * kd_sy / 256; }
UI_SMALL static uint16_t kd_light(uint16_t c) { return (uint16_t)(((c & 0xF7DEu) >> 1) + 0x7BEFu); }   /* halfway to white */
UI_SMALL static uint16_t kd_dark(uint16_t c) { return rgb565_scale(c, 1u, 2u); }
UI_SMALL static void kd_ell(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)   /* filled ellipse */
{
    int32_t x, y, r2;
    if (rx < 1)
        rx = 1;
    if (ry < 1)
        ry = 1;
    r2 = rx * rx * ry * ry;
    for (y = -ry; y <= ry; y++)
        for (x = -rx; x <= rx; x++)
            if (x * x * ry * ry + y * y * rx * rx <= r2 + rx * ry)
                cv_pset(cx + x, cy + y, c);
}
UI_SMALL static void kd_rrect(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t t;
    if (x0 > x1)
        t = x0, x0 = x1, x1 = t;
    if (r * 2 > x1 - x0)
        r = (x1 - x0) / 2;
    if (r * 2 > y1 - y0)
        r = (y1 - y0) / 2;
    cv_rect(x0 + r, y0, x1 - x0 - 2 * r + 1, y1 - y0 + 1, c);
    cv_rect(x0, y0 + r, x1 - x0 + 1, y1 - y0 - 2 * r + 1, c);
    te_disc(x0 + r, y0 + r, r, c);
    te_disc(x1 - r, y0 + r, r, c);
    te_disc(x0 + r, y1 - r, r, c);
    te_disc(x1 - r, y1 - r, r, c);
}
UI_SMALL static void kr_rrect(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)   /* robot coords */
{
    kd_rrect(KX(x0), KY(y0), KX(x1), KY(y1), r * kd_sx / 256, c);
}
UI_SMALL static void kr_rect(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)                  /* robot coords */
{
    int32_t a = KX(x0), b = KX(x1), t;
    if (a > b)
        t = a, a = b, b = t;
    cv_rect(a, KY(y0), b - a + 1, KY(y1) - KY(y0) + 1, c);
}
UI_SMALL static void kr_ell(int32_t x, int32_t y, int32_t r, uint16_t c)
{
    kd_ell(KX(x), KY(y), r * kd_sx / 256, r * kd_sy / 256, c);
}
UI_SMALL static void kd_thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy), i;
    n = n / 2 + 1;
    for (i = 0; i <= n; i++)
        te_disc(x0 + dx * i / n, y0 + dy * i / n, r, c);
}
/* text from the small font, k times as big, centred on cx */
UI_SMALL static void kd_big(int32_t cx, int32_t y, const char *s, int32_t k, uint16_t c)
{
    const felucca_font_t *f = &FONT_S;
    int32_t x = cx - text_w(f, s) * k / 2;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), w = f->bw[gi], gx, gy, bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t on;
                if (f->bits == 1u) {
                    uint32_t i = gy * w + gx;
                    on = (gd[i >> 3] >> (7u - (i & 7u))) & 1u;
                } else {
                    uint32_t v = gd[gy * bpr + gx / 2u];
                    on = ((gx & 1u) ? (v & 15u) : (v >> 4)) >= 8u;
                }
                if (on)
                    cv_rect(x + ((int32_t)gx - f->pad) * k, y + (int32_t)gy * k, k, k, c);
            }
        x += f->adv[gi] * k;
    }
}
/* a star: r outside, r / 2 inside (point in polygon over its box) */
UI_SMALL static void kd_star(int32_t cx, int32_t cy, int32_t r, uint32_t rot, uint16_t c)
{
    int32_t vx[10], vy[10], x, y, i, j;
    for (i = 0; i < 10; i++) {
        int32_t rr = (i & 1) ? r * 2 / 5 : r;
        uint32_t a = rot + (uint32_t)i * 1024u / 10u;
        vx[i] = (SINE[a & 1023u] * rr) >> 15;
        vy[i] = -((SINE[(a + 256u) & 1023u] * rr) >> 15);
    }
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++) {
            int in = 0;
            for (i = 0, j = 9; i < 10; j = i++)
                if ((vy[i] > y) != (vy[j] > y) && x < vx[i] + (vx[j] - vx[i]) * (y - vy[i]) / (vy[j] - vy[i]))
                    in = !in;
            if (in)
                cv_pset(cx + x, cy + y, c);
        }
}
UI_SMALL static void kd_note(int32_t x, int32_t y, int32_t two, uint16_t c)   /* a quaver (two: a pair) */
{
    kd_ell(x, y, 5, 4, c);
    cv_rect(x + 3, y - 14, 2, 14, c);
    if (two) {
        kd_ell(x + 12, y - 2, 5, 4, c);
        cv_rect(x + 15, y - 16, 2, 14, c);
        cv_rect(x + 3, y - 16, 14, 3, c);
    } else {
        cv_line(x + 4, y - 14, x + 10, y - 8, c);
        cv_line(x + 5, y - 14, x + 11, y - 8, c);
    }
}
UI_SMALL static void kd_icon(uint32_t f, int32_t cx, int32_t cy, uint16_t c, uint16_t bg)   /* each friend's picture */
{
    switch (f) {
    case 0:                                         /* keys */
        cv_rect(cx - 11, cy - 8, 22, 16, C_WHITE);
        cv_rect(cx - 4, cy - 8, 1, 16, bg), cv_rect(cx + 3, cy - 8, 1, 16, bg);
        cv_rect(cx - 7, cy - 8, 4, 9, RGB(20, 20, 30)), cv_rect(cx + 1, cy - 8, 4, 9, RGB(20, 20, 30));
        break;
    case 1:                                         /* a pair of notes */
        kd_note(cx - 8, cy + 6, 1, C_WHITE);
        break;
    case 2:
        kd_star(cx, cy, 11, 0, C_WHITE);
        break;
    default:                                        /* a drum and its sticks */
        cv_rect(cx - 10, cy - 3, 21, 11, C_WHITE);
        kd_ell(cx, cy - 3, 10, 3, c);
        cv_line(cx - 9, cy - 12, cx - 1, cy - 4, C_WHITE);
        cv_line(cx + 9, cy - 12, cx + 1, cy - 4, C_WHITE);
        break;
    }
}

/* the beat as seen (the sound leaves ~9 ms after it is rendered): beats since PLAY, and 0..255 into the beat */
UI_SMALL static uint32_t kd_phase(uint32_t *beat)
{
    uint32_t p = clk_pos, b = clk_beat, lat = HALF_FRAMES * 3u / 2u * (uint32_t)song.g[G_BPM];
    if (p >= lat)
        p -= lat;
    else
        p += BEAT_U - lat, b = b ? b - 1u : 0u;
    *beat = b;
    return p / (BEAT_U / 256u) & 255u;
}
/* the robot. It moves for what the child does (kd.hy the hop, kd.arm the hands, kd.look the eyes, kd.joy the singing
 * face); it dances to the beat only with a dance on (HOME). What plays lights its chest lamps and its antenna */
UI_SMALL static void kd_robot(uint32_t beat, uint32_t ph)
{
    uint16_t col = TE_COL_DEF[song.sel % NTRK], lt = kd_light(col), dk = kd_dark(col);
    uint16_t face = RGB(16, 24, 44), eye = RGB(150, 250, 255), grey = RGB(150, 156, 170);
    int32_t S = 96 - song.octave * 8, lift = kd.hy / 16, dip = 0, sway = 0, back = 0, i;
    int32_t arm[2] = {40, 40}, h = (int32_t)(4u * ph * (256u - ph) / 256u);   /* h: 0 on the beat .. 256 between */
    int32_t sx = S;
    const track_t *t = TSEL;
    if (song.playing && kd.dance && !t->p[P_MUTE]) {
        switch (kd.dance) {
        case 1:                                     /* JUMP: up between the beats, down on them */
            lift += h * 16 / 256;
            arm[0] = arm[1] = 140 + h;
            if (ph < 40u)
                dip = (40 - (int32_t)ph) / 5;
            break;
        case 2:                                     /* WAVE: side to side over two beats, one arm up, then the other */
            sway = (SINE[((beat & 1u) * 512u + ph * 2u) & 1023u] * 10) >> 15;
            arm[beat & 1u] = 380 + (h >> 1);
            arm[!(beat & 1u)] = 90;
            lift += h * 4 / 256;
            break;
        case 3: {                                   /* ROBOT: a pose a beat, no in-between */
            static const int16_t POSE[4][2] = {{256, 20}, {20, 256}, {512, 140}, {140, 512}};
            arm[0] = POSE[beat & 3u][0];
            arm[1] = POSE[beat & 3u][1];
            if (ph < 48u)
                dip = 3;
            break;
        }
        default: {                                  /* SPIN: a turn every two beats (it thins out and turns its back) */
            int32_t c = SINE[(((beat & 1u) * 256u + ph) * 2u + 256u) & 1023u];
            sx = S * c / 32768;
            if (sx < 0)
                back = 1, sx = -sx;
            if (sx < S / 8)
                sx = S / 8;
            arm[0] = arm[1] = 256;
            lift += h * 5 / 256;
            break;
        }
        }
    } else if (kd.sleep) {
        dip = 5, arm[0] = arm[1] = 10;
    }
    for (i = 0; i < 2; i++)
        if (kd.arm[i] > arm[i])
            arm[i] = kd.arm[i];
    kd_sy = S;
    kd_sx = sx;
    kd_cx = 120 + sway * 2 / 3;
    kd_by = 166;
    kd_ell(kd_cx, 167, (44 - lift) * S / 256, 2, RGB(30, 10, 50));    /* its shadow, smaller as it jumps */
    kd_by = 166 - lift * S / 256;
    kr_rrect(-24, -9, -6, 0, 3, dk);                /* feet, legs */
    kr_rrect(6, -9, 24, 0, 3, dk);
    kr_rect(-19, -36 + dip, -11, -9, grey);
    kr_rect(11, -36 + dip, 19, -9, grey);
    kd_by += dip * S / 256;                         /* everything above the knees dips */
    for (i = 0; i < 2; i++) {                       /* arms: 0 down .. 512 up */
        int32_t side = i ? 1 : -1, a = arm[i], L = 30;
        int32_t x0 = KX(side * 32), y0 = KY(-74);
        int32_t x1 = x0 + side * ((SINE[a & 1023] * L) >> 15) * kd_sx / 256;
        int32_t y1 = y0 + ((SINE[(a + 256) & 1023] * L) >> 15) * kd_sy / 256;
        kd_thick(x0, y0, x1, y1, 5 * kd_sy / 256, grey);
        kd_ell(x1, y1, 8 * kd_sx / 256, 8 * kd_sy / 256, lt);
    }
    kr_rrect(-32, -84, 32, -34, 9, col);            /* body; the chest: a lamp per friend, lit while it plays */
    kr_rrect(-24, -72, 24, -44, 4, back ? dk : face);
    if (!back)
        for (i = 0; i < 4; i++)
            kr_ell(-15 + i * 10, -58, 4, kd.act[i] ? TE_COL_DEF[i] : RGB(40, 44, 60));
    kr_rrect(-8, -90, 8, -82, 1, grey);             /* neck, ears, head */
    kr_rrect(-46, -122, -36, -100, 3, dk);
    kr_rrect(36, -122, 46, -100, 3, dk);
    kr_rrect(-38, -140, 38, -88, 11, col);
    kd_thick(KX(0), KY(-140), KX(0), KY(-154), 2, grey);   /* the antenna: lit while the friend picked plays */
    kr_ell(0, -159, 7, kd.act[song.sel % NTRK] ? C_WHITE : lt);
    if (back) {
        kr_rrect(-12, -124, 12, -104, 3, dk);
        return;
    }
    kr_rrect(-30, -132, 30, -96, 7, face);          /* the face */
    {
        int32_t lk = kd.look, ey = -118, e;
        int sleepy = kd.sleep || t->p[P_MUTE], blink = (fm1_ms + 1700u) % 3300u < 130u;
        for (e = -1; e <= 1; e += 2) {
            int32_t ex = e * 13 + lk;
            if (kd.surprise) {
                kr_ell(ex, ey, 9, eye);
                kr_ell(ex, ey, 4, face);
            } else if (sleepy || blink) {
                kr_rect(ex - 7, ey, ex + 7, ey + 2, eye);
            } else if (kd.joy) {                    /* playing: ^ ^ */
                kd_thick(KX(ex - 7), KY(ey + 3), KX(ex), KY(ey - 5), 2, eye);
                kd_thick(KX(ex), KY(ey - 5), KX(ex + 7), KY(ey + 3), 2, eye);
            } else {
                kr_ell(ex, ey, 6, eye);
                kr_ell(ex + 2, ey - 2, 2, C_WHITE);
            }
        }
        if (kd.joy && !sleepy)                      /* singing while the child plays, else a smile */
            kr_ell(lk / 2, -104, 6, eye);
        else
            for (e = -9; e <= 9; e++)
                cv_rect(KX(e + lk / 2), KY(-101 - e * e / 14), 2, 2, eye);
        kr_ell(-24, -106, 3, RGB(255, 120, 150));
        kr_ell(24, -106, 3, RGB(255, 120, 150));
    }
}

/* a step's cell: the steps grouped by four (a beat), the play head's column lit */
UI_SMALL static int32_t kd_col_x(uint32_t s, int32_t x0, int32_t w) { return x0 + (int32_t)s * w + (int32_t)(s / 4u); }

/* STEP mode: the friend picked, full screen. A row per sound (the drums: 11 sounds, kick at the bottom; the others:
 * do re mi so la over two octaves, high at the top), 16 steps. The black keys pick the row (from the left: the bottom
 * row up), the white keys put a step on it or take it off. */
UI_SMALL static void kd_grid_step(void)
{
    uint32_t f = song.sel % NTRK, s, j, pen = kd.pen[f] % 11u;
    const track_t *t = TSEL;
    int32_t ph = kd_playhead(t);
    char lb[6];
    cv_rect(0, 32, 240, 208, RGB(14, 10, 30));
    for (j = 0; j < 11u; j++) {
        int32_t y = 36 + (10 - (int32_t)j) * 16;
        uint32_t note = f == TRK_DRUM ? KD_PEN_LANE[j] : KD_BASE[f % NPART] + KD_PENTA[j] + 12 * song.octave;
        uint16_t rc = kd_note_col(f, note);
        if (j == pen) {
            cv_rect(0, y - 1, 240, 16, RGB(70, 66, 100));
            cv_rect(0, y - 1, 44, 16, C_WHITE);
        }
        cv_rect(2, y + 2, 6, 11, rc);
        if (f == TRK_DRUM) {
            str_cpy(lb, KD_ROW_DRUM[j], sizeof lb);
        } else {
            str_cpy(lb, KD_SOLFA[note % 12u], sizeof lb);
            if (j >= 5u)
                str_cpy(lb + str_len(lb), j == 10u ? "3" : "2", 2);
        }
        cv_text(10, y, &FONT_S, lb, j == pen ? C_BLACK : C_WHITE);
        for (s = 0; s < 16u; s++) {
            int32_t x = kd_col_x(s, 46, 12);
            uint32_t exact = 0, near = 0;
            if (f == TRK_DRUM) {
                uint32_t l;
                for (l = 0; l < 16u; l++)
                    if (dstep_has(&t->dstep[s], l) && KD_LANE_ROW[l] == j)
                        exact |= l == KD_PEN_LANE[j], near |= l != KD_PEN_LANE[j];
            } else if (t->step[s].time == ST_NOTE && t->step[s].n) {
                uint32_t k;
                for (k = 0; k < t->step[s].n && k < 4u; k++) {
                    int32_t d = (int32_t)t->step[s].note[k] - (int32_t)note, best = 99, b = 0, i;
                    if (!d) {
                        exact = 1;
                        continue;
                    }
                    for (i = 0; i < 11; i++) {      /* (a note off the rows: on the nearest row, smaller) */
                        int32_t e = (int32_t)t->step[s].note[k] - (int32_t)(KD_BASE[f % NPART] + KD_PENTA[i] + 12 * song.octave);
                        if (e < 0)
                            e = -e;
                        if (e < best)
                            best = e, b = i;
                    }
                    near |= (uint32_t)b == j;
                }
            }
            if ((int32_t)s == ph)
                cv_rect(x - 1, y - 1, 12, 16, RGB(200, 200, 220));
            cv_rect(x, y, 10, 14, exact ? rc : s % 4u ? RGB(40, 38, 60) : RGB(58, 56, 84));
            if (near && !exact)
                cv_rect(x + 2, y + 3, 6, 8, rc);
        }
    }
    if (kd.pop_t && kd.pop == KP_TEXT)
        kd_big(120, 218, kd.pop_txt, 1, kd.pop_col);
    else
        kd_big(120, 218, kd_snd_name(f), 1, TE_COL_DEF[f]);
    if (ci_on) {
        char d[2] = {(char)('4' - (ci_beat & 3u)), 0};
        kd_big(120, 70, d, 6, TE_RED);
    }
}

/* the clock: the loop of the four friends as four rings round the robot (inside out: piano, bass, star; the drums
 * outside), 16 steps clockwise from 12 o'clock (a beat at 12, 3, 6 and 9), the hand going round. What a step plays is
 * drawn in it: a note in its colour (do red, re orange, mi yellow, so green, la blue) in a ring of the friend's colour, further out the higher; the
 * drums by shape (kick a red ball, snare / clap a star, toms a blue dot, cymbals a ring, hats a white dot). A step that
 * plays pops, and a note or a star flies off it. */
#define KD_CY 136
static const uint8_t KD_RING[NTRK] = {46, 60, 74, 93};
UI_SMALL static void kd_cell_xy(uint32_t f, uint32_t s, int32_t d, int32_t *x, int32_t *y)
{
    uint32_t a = (s & 15u) * 64u;
    int32_t R = KD_RING[f % NTRK] + d;
    *x = 120 + ((SINE[a & 1023u] * R) >> 15);
    *y = KD_CY - ((SINE[(a + 256u) & 1023u] * R) >> 15);
}
UI_SMALL static void kd_drum_glyph(int32_t x, int32_t y, uint32_t m, int32_t big, uint32_t dim)
{
    uint32_t q = dim ? 2u : 1u;
    if (m & 0x1800u) {                              /* crash, ride: a ring */
        te_disc(x, y, 9 + big, rgb565_scale(RGB(255, 210, 60), 1u, q));
        te_disc(x, y, 6 + big, RGB(14, 10, 30));
    }
    if (m & 0x0003u)                                /* kicks: a red ball */
        te_disc(x, y, 8 + big, rgb565_scale(RGB(240, 50, 50), 1u, q));
    if (m & 0x010Cu)                                /* snares, clap: a star */
        kd_star(x, y, 9 + big, 0, rgb565_scale(RGB(255, 150, 30), 1u, q));
    if (m & 0xE680u)                                /* rim, toms, shaker, conga, cowbell: a blue dot */
        te_disc(x, y, 4 + big / 2, rgb565_scale(RGB(60, 150, 255), 1u, q));
    if (m & 0x0070u)                                /* hats: a white dot */
        te_disc(x, y, 2 + big / 2, rgb565_scale(C_WHITE, 1u, q));
}
UI_SMALL static void kd_clock(uint32_t beat, uint32_t ph)
{
    uint32_t f, s, i;
    for (f = 0; f < NTRK; f++) {
        const track_t *t = &trk[f];
        uint16_t fc = TE_COL_DEF[f], guide = f == song.sel ? rgb565_scale(fc, 2u, 3u) : rgb565_scale(fc, 1u, 3u);
        uint32_t mute = (uint32_t)t->p[P_MUTE];
        for (i = 0; i < 128u; i++) {                /* the ring's line */
            int32_t R = KD_RING[f];
            cv_pset(120 + ((SINE[(i * 8u) & 1023u] * R) >> 15), KD_CY - ((SINE[(i * 8u + 256u) & 1023u] * R) >> 15), guide);
        }
        for (s = 0; s < 16u; s++) {
            int32_t x, y, big = kd.cell_t[f] && kd.cell_s[f] == s ? 3 : 0;
            uint32_t n;
            kd_cell_xy(f, s, 0, &x, &y);
            if (f == TRK_DRUM && dstep_mask(&t->dstep[s])) {
                kd_drum_glyph(x, y, dstep_mask(&t->dstep[s]), big, mute);
            } else if (f != TRK_DRUM && kd_step_on(t, s, &n)) {
                int32_t d = clamp(((int32_t)n - (int32_t)KD_BASE[f]) / 4, -3, 4);
                uint16_t c = KD_PC_COL[n % 12u] ? KD_PC_COL[n % 12u] : fc;
                kd_cell_xy(f, s, d, &x, &y);
                te_disc(x, y, 7 + big, big ? C_WHITE : mute ? rgb565_scale(fc, 1u, 3u) : fc);   /* the friend's colour */
                te_disc(x, y, 4 + big, mute ? rgb565_scale(c, 1u, 3u) : c);                   /* round the note's */
                if (t->step[s].n > 1u)              /* a chord: a white heart */
                    te_disc(x, y, 1, C_WHITE);
            } else if (f != TRK_DRUM && t->step[s].time == ST_TIE) {
                te_disc(x, y, 3, rgb565_scale(fc, 1u, mute ? 4u : 2u));   /* a held note goes on */
            } else {
                te_disc(x, y, s % 4u ? 1 : 2, s % 4u ? guide : rgb565_scale(fc, 1u, 2u));
            }
        }
    }
    if (song.playing) {                             /* the hand */
        uint32_t a = (beat & 3u) * 256u + ph;
        int32_t sx = SINE[a & 1023u], cy = SINE[(a + 256u) & 1023u];
        cv_line(120 + ((sx * 40) >> 15), KD_CY - ((cy * 40) >> 15), 120 + ((sx * 104) >> 15), KD_CY - ((cy * 104) >> 15), C_WHITE);
        cv_line(121 + ((sx * 40) >> 15), KD_CY - ((cy * 40) >> 15), 121 + ((sx * 104) >> 15), KD_CY - ((cy * 104) >> 15), C_WHITE);
    }
}

/* in the middle: a word said just now (a sound's name, the tempo, a beat), or a friend's volume, on a label */
UI_SMALL static void kd_label(void)
{
    if (ci_on) {                                    /* the count-in, huge, in place of the robot */
        char d[2] = {(char)('4' - (ci_beat & 3u)), 0};
        te_disc(120, KD_CY, 38, RGB(20, 16, 40));
        kd_big(120, KD_CY - 32, d, 4, TE_RED);
        return;
    }
    if (!kd.pop_t)
        return;
    if (kd.pop == KP_VOL) {
        int32_t v = kd.pop_arg == TRK_DRUM ? song.g[G_DRLVL] : trk[kd.pop_arg & 3u].p[P_LEVEL];
        kd_rrect(70, KD_CY + 10, 170, KD_CY + 30, 6, C_WHITE);
        cv_rect(74, KD_CY + 14, 92, 12, RGB(50, 50, 70));
        cv_rect(74, KD_CY + 14, v * 92 / 127, 12, TE_COL_DEF[kd.pop_arg & 3u]);
        return;
    }
    {
        int32_t w = text_w(&FONT_S, kd.pop_txt) / 2 + 8;
        kd_rrect(120 - w - 2, KD_CY + 8, 120 + w + 2, KD_CY + 30, 7, C_WHITE);
        kd_rrect(120 - w, KD_CY + 10, 120 + w, KD_CY + 28, 6, RGB(20, 16, 40));
        kd_big(120, KD_CY + 11, kd.pop_txt, 1, kd.pop_col);
    }
}

UI_SMALL static void kd_scene(void)
{
    uint32_t beat = 0, ph = song.playing ? kd_phase(&beat) : 0u, i, k;
    int32_t y;
    if (kd.step) {
        kd_grid_step();
    } else {
        for (y = 32; y < 240; y += 4) {             /* the night sky */
            uint32_t q = (uint32_t)(y - 32) * 24u / 208u;
            cv_rect(0, y, 240, 4, RGB(10 + q, 8 + q / 2, 32 + q * 2));
        }
        for (i = 0; i < 6u; i++)                    /* (still stars in the corners) */
            cv_rect((i & 1u) ? 226 - (int32_t)i * 3 : 8 + (int32_t)i * 3, (i & 2u) ? 222 - (int32_t)i : 40 + (int32_t)i * 2, 2, 2,
                    RGB(140, 140, 190));
        te_disc(120, KD_CY, 38, rgb565_scale(TE_COL_DEF[song.sel % NTRK], 1u, 4u));
        kd_clock(beat, ph);
        if (!ci_on)
            kd_robot(beat, ph);
        kd_label();
    }
    for (i = 0; i < KD_NP; i++)                     /* notes and stars flying off the robot */
        if (kd.p[i].life && !kd.step) {
            if (kd.p[i].kind == 2u)
                kd_big(kd.p[i].x, kd.p[i].y, "Z", 2, C_WHITE);
            else if (kd.p[i].kind)
                kd_star(kd.p[i].x, kd.p[i].y, 7, kd.p[i].life * 20u, kd.p[i].col);
            else
                kd_note(kd.p[i].x, kd.p[i].y, 0, kd.p[i].col);
        }
    cv_rect(0, 0, 240, 32, RGB(8, 6, 24));         /* the top: the four friends, the speed, REC */
    for (k = 0; k < 4u; k++) {
        int32_t bx = 4 + (int32_t)k * 38;
        uint16_t c = TE_COL_DEF[k], bg = k == song.sel ? c : rgb565_scale(c, 1u, 3u);
        if (k == song.sel)
            kd_rrect(bx - 2, 0, bx + 35, 31, 6, C_WHITE);
        kd_rrect(bx, 2 - (kd.act[k] ? 2 : 0), bx + 33, 29 - (kd.act[k] ? 2 : 0), 5, bg);   /* (it hops as it plays) */
        kd_icon(k, bx + 17, 16 - (kd.act[k] ? 2 : 0), bg, bg);
        if (trk[k].p[P_MUTE])
            cv_text(bx + 23, 0, &FONT_S, "z", C_WHITE);
    }
    {
        uint32_t n = ((uint32_t)song.g[G_BPM] - 60u) / 25u + 1u;
        for (k = 0; k < 5u; k++)
            cv_rect(162 + (int32_t)k * 7, 26 - (int32_t)k * 4, 5, 4 + (int32_t)k * 4,
                    k < n ? RGB(80 + k * 40, 230 - k * 30, 60) : RGB(40, 40, 60));
    }
    te_disc(222, 16, 10, song.rec || ((rec_wait || ci_on) && ((fm1_ms / 250u) & 1u)) ? TE_RED : RGB(60, 20, 30));
    if (song.rec)                                   /* recording: a red frame */
        cv_rect(0, 32, 3, 208, TE_RED), cv_rect(237, 32, 3, 208, TE_RED);
}

/* once a drawn frame: what played since (the lamps), the hop, the hands, the particles */
UI_SMALL static void kd_update(void)
{
    uint32_t hit, i;
    fm1_irq_off();
    hit = vis_hit;
    vis_hit = 0;
    vis_kick_hit = 0;
    fm1_irq_on();
    for (i = 0; i < NTRK; i++) {
        if (kd.act[i])
            kd.act[i]--;
        if ((hit >> i) & 1u)
            kd.act[i] = 5;
        if (kd.cell_t[i])
            kd.cell_t[i]--;
        {
            int32_t ph = kd_playhead(&trk[i]);
            uint32_t n;
            if (ph != kd.last_ph[i] && ph >= 0 && ph < 16 && kd_step_on(&trk[i], (uint32_t)ph, &n) && !trk[i].p[P_MUTE]) {
                uint32_t j, a = (uint32_t)ph * 64u;
                kd.cell_t[i] = 4;
                kd.cell_s[i] = (uint8_t)ph;
                for (j = 0; j < KD_NP && kd.p[j].life; j++)
                    ;
                if (j < KD_NP && !kd.step) {
                    int32_t x, y;
                    kd_cell_xy(i, (uint32_t)ph, 0, &x, &y);
                    kd.p[j].life = 12;
                    kd.p[j].kind = (uint8_t)(i == TRK_DRUM);
                    kd.p[j].col = i == TRK_DRUM ? TE_COL_DEF[3] : KD_PC_COL[n % 12u] ? KD_PC_COL[n % 12u] : TE_COL_DEF[i];
                    kd.p[j].x = (int16_t)x;
                    kd.p[j].y = (int16_t)y;
                    kd.p[j].vx = (int16_t)((SINE[a & 1023u] * 3) >> 15);
                    kd.p[j].vy = (int16_t)(-((SINE[(a + 256u) & 1023u] * 3) >> 15));
                }
            }
            kd.last_ph[i] = (int8_t)ph;
        }
    }
    if (kd.hy || kd.hv) {
        kd.hy = (int16_t)(kd.hy + kd.hv);
        kd.hv = (int16_t)(kd.hv - 10);
        if (kd.hy <= 0)
            kd.hy = 0, kd.hv = 0;
    }
    for (i = 0; i < 2u; i++)
        kd.arm[i] = (int16_t)(kd.arm[i] > 40 ? kd.arm[i] - 40 : 0);
    if (kd.joy)
        kd.joy--;
    if (kd.surprise)
        kd.surprise--;
    if (kd.pop_t)
        kd.pop_t--;
    if (!kd.pop_t)
        kd.pop = KP_NONE;
    if (!kd.joy && kd.look)                         /* the eyes come back to the middle */
        kd.look = (int8_t)(kd.look > 0 ? kd.look - 1 : kd.look + 1);
    kd.sleep = !song.playing && fm1_ms - kd.idle_ms > 40000u;   /* alone for 40 s: asleep, Zs float up */
    if (kd.sleep && (fm1_ms / 33u) % 45u == 0u) {
        for (i = 0; i < KD_NP && kd.p[i].life; i++)
            ;
        if (i < KD_NP) {
            kd.p[i].life = 40, kd.p[i].kind = 2;
            kd.p[i].x = 140, kd.p[i].y = 100, kd.p[i].vx = 1, kd.p[i].vy = -1;
        }
    }
    for (i = 0; i < KD_NP; i++)
        if (kd.p[i].life) {
            kd.p[i].life--;
            kd.p[i].x = (int16_t)(kd.p[i].x + kd.p[i].vx);
            kd.p[i].y = (int16_t)(kd.p[i].y + kd.p[i].vy);
            if (kd.p[i].y < 34)
                kd.p[i].life = 0;
        }
}

UI_SMALL static void kids_draw(void)
{
    uint32_t pass;
    ui.frame++;
    rec_go = 0;
    ft_bars = 0;
    ui.msg_t = 0;
    pads_tick();                                    /* (the drum hits: the keys they light, ui_studio.c) */
    if (ui.frame & 1u)                              /* 30 frames a second */
        return;
    kd_update();
    for (pass = 0; pass < 2u; pass++) {
        cv_begin(240, 120, C_BLACK);
        cv_oy = -(int32_t)(pass * 120u);
        kd_scene();
        cv_oy = 0;
        cv_blit(0, pass * 120u);
    }
}

/* the boot screen: the robot and the name */
UI_SMALL static void kids_splash(void)
{
    uint32_t pass;
    kd_keys_init();
    kd.joy = 1;
    for (pass = 0; pass < 2u; pass++) {
        cv_begin(240, 120, C_BLACK);
        cv_oy = -(int32_t)(pass * 120u);
        kd_scene();
        cv_rect(0, 0, 240, 34, RGB(8, 6, 24));
        kd_big(120, 2, "ROBO BEAT", 2, C_WHITE);
        cv_oy = 0;
        cv_blit(0, pass * 120u);
    }
    kd.joy = 0;
}
