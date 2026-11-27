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
 *                   do re mi so la over 2 octaves), top down as the black keys left to right, and 16 steps; the
 *                   black keys pick the row, the white keys put a
 *                   step on it / take it off
 *   EDIT            TRANSFORM: held, the keys are the 27 effects (each while its key is held), the robot transformed;
 *                   tapped: one by chance for a bar
 *   GLO             a ready-made loop for the friend (drums: 7 beats; the others: 3 tunes), then none; held 1 s: the
 *                   ACID song (piano, bass, drums and the tempo; the star's loop stays). An empty project starts with it
 *   ARP             sparkle: the friend's arpeggiator on / off
 *   SAVE            the friend goes to sleep (mute) / wakes up; held: the friend alone (solo), held again: all
 *   HOME            tapped: undo (again: redo); held: the robot dances: off, JUMP, WAVE, ROBOT, SPIN
 *   OCT- / OCT+     lower / higher (both: back to the middle)
 *
 * The keys play in C major, every key in tune: white keys as they are, a black key the white key below it (SNAP).
 * Recording counts in one bar (on screen, no click) and quantises to the grid; a cleared or overwritten loop is one
 * undo away. Everything is kept by SLOOP's autosave. */
#ifndef UI_SMALL
#define UI_SMALL
#endif
#if FELUCCA_KIDS

/* ------------------------------------------------------------ friends --- */
#define KD_NSND 8u
typedef struct { uint8_t eng; const char *name; } kd_snd_t;
/* the sounds of the three synth friends: a factory preset of an engine, found by name (the order of the factory
 * lists may change, a name does not); the drum friend: kits by name */
static const kd_snd_t KD_SND[NPART][KD_NSND] = {
    {{4, "GRAND PNO"}, {1, "MUSIC BOX"}, {1, "XYLOPHONE"}, {1, "MARIMBA"}, {1, "GLOCKEN"}, {10, "STEEL PAN"},
     {7, "SOUL ORGAN"}, {5, "CHOIR AAH"}},
    {{0, "ACID 303"}, {4, "UP BASS"}, {3, "GB BASS"}, {10, "PLUCK BASS"}, {1, "FM BASS"}, {6, "FAT BASS"},
     {5, "WOW BASS"}, {0, "FUNK BASS"}},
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

/* the ACID song: what an empty project starts with, and GLO held. A minor at 126: the 909 kit (four on the floor,
 * the clap on 2 and 4, closed hats with an open one off the beat), the ACID 303 bass (accents loud), piano stabs */
#define KD_ACID_BPM 126
static const uint16_t KD_ACID_BEAT[10] = {0x1111, 0, 0x1010, 0xBBBB, 0x4444, 0, 0, 0, 0, 0};
static const uint8_t KD_ACID_BASS[16] = {45, 45, 57, 0, 45, 0, 55, 57, 45, 45, 0, 52, 57, 0, 48, 55};
#define KD_ACID_ACC 0x1084u                         /* the bass's accents: steps 2, 7, 12 */
static const uint8_t KD_ACID_STAB[3][4] = {{2, 57, 60, 64}, {7, 57, 60, 64}, {12, 55, 59, 62}};   /* step, chord */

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
/* TRANSFORM: the effects' six families and their colours (blue: repeat, yellow: time and speed, green: filters,
 * pink: funny voices, purple: space, orange: move and vanish) */
static const uint8_t KD_FXFAM[PUNCH_NFX] = {0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 5, 4, 5,
                                            2, 2, 2, 1, 1, 4, 5, 4, 0, 3, 5};
static const uint16_t KD_FAMCOL[6] = {RGB(40, 124, 255), RGB(255, 198, 24), RGB(30, 204, 112), RGB(255, 90, 180),
                                      RGB(170, 110, 255), RGB(255, 98, 26)};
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
enum { KP_NONE, KP_TEXT, KP_VOL };
static struct {
    uint8_t dance, rec_on, clearing, sleep, step;
    uint8_t snd[NTRK], beat, tune[NPART], pen[NTRK];
    uint8_t home_on, edit_on, edit_key;             /* HOME, EDIT down (since home_t0 / edit_t0); a key with EDIT */
    int8_t fx;                                      /* the transformation (an effect, -1 none) asked by EDIT tapped */
    uint32_t fx_seen;                               /* the effects last seen playing (punch_on_mask) */
    uint8_t fx_pop;                                 /* the label shows their names */
    uint32_t home_t0, edit_t0, fx_end;
    uint8_t save_on, glo_on;                        /* SAVE, GLO down (since save_t0, glo_t0) */
    uint32_t save_t0, glo_t0;
    uint32_t rec_t0, idle_ms, step_sess;
    uint8_t rec_prev, wait_prev;
    uint8_t aud_on, aud_trk, aud_note, aud_key;     /* a note heard from the UI (a sound picked), the black key holding it
                                                     * (0xFF: none, it ends at aud_end) */
    uint32_t aud_end;
    int16_t hy, hv;                                 /* the hop: height and speed (1/16 px) */
    int16_t arm[2], joy, surprise;
    uint8_t hand_t[2], kick, nod, leg_t, leg, hat_t;   /* what the music does to it: a hand, the knees, the head, a foot */
    int8_t ant;                                     /* the antenna's lean (the hats) */
    int8_t turn;                                    /* which way it faces: -10 left .. 10 right */
    uint8_t fall, fall_dir;                         /* falling over: frames left (66 .. 0), which way */
    uint8_t star_t, love_t, wink_t, mash, bar_seen; /* star eyes (the whole band), hearts (a new sound), a wink; keys
                                                     * mashed (it falls); the friends heard in this bar */
    uint32_t last_bar;
    int8_t look;
    uint8_t act[NTRK];
    uint8_t cell_t[NTRK], cell_s[NTRK];             /* the step that just played: it pops */
    int8_t last_ph[NTRK];
    uint8_t pop, pop_t, pop_arg;
    uint16_t pop_col;
    char pop_txt[32];
    uint8_t key_t, bar_t;                           /* the rings: a key played, a bar begun */
    uint32_t rnd;
} kd;
/* the keyboard as drawn: key k (0 = F3 .. 26 = G5): its x (left edge), black or not, its white key number */
static uint8_t kd_kx[27], kd_kw[27];
static uint32_t kd_black;                           /* bit per key */
UI_SMALL static void kd_keys_init(void)
{
    uint32_t k, w = 0;
    kd_black = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t pc = (53u + k) % 12u;
        if ((0x54Au >> pc) & 1u) {                  /* C# D# F# G# A# */
            kd_black |= 1u << k;
            kd_kx[k] = (uint8_t)(w * 15u - 6u);
            kd_kw[k] = (uint8_t)(w - 1u);           /* (the white key left of it) */
        } else {
            kd_kx[k] = (uint8_t)(w * 15u);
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
/* a friend asleep: muted (SAVE), or another one alone (SAVE held: solo) */
static int kd_asleep(uint32_t k)
{
    return trk[k & 3u].p[P_MUTE] || (song.solo && !((song.solo >> (k & 3u)) & 1u));
}
UI_SMALL static void kd_say(const char *s, uint16_t c)
{
    str_cpy(kd.pop_txt, s, sizeof kd.pop_txt);
    kd.fx_pop = 0;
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

UI_SMALL static void kd_song(int now)              /* now: GLO held (undo, say it, play); else the empty project */
{
    uint32_t s, l, f;
    for (f = 0; f < NTRK; f++)
        if (f != 2u && now)                         /* (the star's loop is left: the child's own) */
            undo_mark(&trk[f], (undo_sess += 4u) | 3u);
    kd_load(0, 0);                                  /* GRAND PNO, ACID 303, the 909 kit */
    kd_load(1, 0);
    kd_load(TRK_DRUM, 2);
    fm1_irq_off();
    for (f = 0; f < NTRK; f++)
        if (f != 2u) {
            steps_clear(&trk[f]);
            trk[f].p[P_SLEN] = 16;
        }
    for (l = 0; l < 10u; l++)
        for (s = 0; s < 16u; s++)
            if ((KD_ACID_BEAT[l] >> s) & 1u)
                dstep_set(&TDRUM->dstep[s], KD_LANE[l], LV_NORM, 0);
    for (s = 0; s < 16u; s++)
        if (KD_ACID_BASS[s]) {
            step_t *st = &trk[1].step[s];
            st->time = ST_NOTE;
            st->note[0] = KD_ACID_BASS[s];
            st->n = 1;
            st->vel = (uint8_t)((KD_ACID_ACC >> s) & 1u ? 127 : 88);
        }
    for (l = 0; l < 3u; l++) {
        step_t *st = &trk[0].step[KD_ACID_STAB[l][0]];
        st->time = ST_NOTE;
        st->note[0] = KD_ACID_STAB[l][1];
        st->note[1] = KD_ACID_STAB[l][2];
        st->note[2] = KD_ACID_STAB[l][3];
        st->n = 3;
        st->vel = 84;
    }
    song.g[G_BPM] = KD_ACID_BPM;
    fm1_irq_on();
    kd.beat = 0;
    kd.tune[0] = kd.tune[1] = 0;
    if (now) {
        kd_say("ACID!", TE_COL_DEF[1]);
        kd.star_t = 30;
        if (!song.playing)
            transport_req = 1;
    }
}

/* ------------------------------------------------------- enter / leave --- */
UI_SMALL static void kd_step_mode(int on);
UI_SMALL static void kids_enter(void)
{
    uint32_t l, i;
    ui.menu = 0;
    layer_unlock();
    ly_lock = LY_PLAY;
    vis_on = 0;
    ui.sheet = 0;
    song.seq_mode = 0;
    punch.hold = 0;
    thr_req = 0;
    for (l = 0; l < LY_COUNT; l++)                  /* no layer: the keys always play; but EDIT held: the effects */
        ly_bit[l] = 0;
    ly_bit[LY_FX] = 1u << panel.btn[B_EDIT];
    kd.fx = -1;
    dyn_bit[0] = dyn_bit[1] = 0;
    rec_tempo = 1;                                  /* REC: a bar of counts at the tempo, never a free take */
    rec_count = 1;
    rec_quant_off = 0;
    song.g[G_CLOCK] = 0;                            /* no click (too loud for kids): the counts are seen */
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
    if (project_empty()) {                          /* a new FM-1: the sounds of the lists, the ACID song ready */
        for (i = 0; i < NTRK; i++)
            kd_load(i, 0);
        kd_song(0);
    }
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
/* --------------------------------------------------------------- STEP --- */
/* STEP mode: the keys are the STEP layer's (seq.c key_down: lk_q events, nothing sounds), locked on with a
 * button bit no button has */
#define KD_STEP_BIT (1u << 20)
UI_SMALL static void kd_aud_off(void)
{
    if (kd.aud_on) {
        fm1_irq_off();
        if (kd.aud_trk != TRK_DRUM)
            trk_note_off(&trk[kd.aud_trk % NPART], kd.aud_note);
        trk_peek = 0;                               /* (a friend asleep: asleep again) */
        fm1_irq_on();
        kd.aud_on = 0;
    }
}
UI_SMALL static void kd_aud(uint32_t f, uint32_t note)       /* hear a note or a drum sound (lane) now: for a moment
                                                             * (aud_key: until that key is let go) */
{
    kd_aud_off();
    fm1_irq_off();
    trk_peek = (uint8_t)(1u << (f & 3u));           /* heard even when the friend is asleep (muted): it is a check */
    if (f == TRK_DRUM)
        audition_lane(note);
    else
        trk_note_on(&trk[f % NPART], note, 100);
    fm1_irq_on();
    kd.aud_on = 1, kd.aud_trk = (uint8_t)f, kd.aud_note = (uint8_t)note, kd.aud_key = 0xFFu;
    kd.aud_end = fm1_ms + (f == TRK_DRUM ? 600u : 350u);   /* (in ms: ui_input runs many times a frame) */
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
        kd.aud_key = (uint8_t)k;                    /* heard while the black key is held */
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
        if (!song.playing || kd_asleep(f))          /* (asleep: heard now, the loop will not) */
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
    uint32_t hb = 1u << panel.btn[B_HOME], rb = 1u << panel.btn[B_REC];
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
                kd.look = (int8_t)(((int32_t)k - 13) / 3);
                kd.arm[k >= 13u] = 512;
                kd.key_t = 8;                       /* a ring goes out round the robot */
            }
        if (kd.hy == 0)
            kd.hv = 60;
        kd.joy = 10;
        kd.turn = (int8_t)clamp(kd.look * 3, -10, 10);   /* it turns to the keys */
        {
            uint32_t n = 0, m = notes;
            for (; m; m &= m - 1u)
                n++;
            n = kd.mash + 8u * (n > 4u ? 4u : n);
            kd.mash = (uint8_t)(n > 255u ? 255u : n);
            if (kd.mash >= 48u && !kd.fall)          /* mashed: it falls over */
                kd.fall = 66, kd.fall_dir = (uint8_t)(kd.look < 0), kd.mash = 0;
        }
    }
    while (lk_r != lk_w) {                           /* STEP mode: the keys (seq.c key_down) */
        uint32_t e = lk_q[lk_r % LKQ];
        lk_r++;
        if (kd.step && (e & 0x80u) && (e & 0x7Fu) < 27u)
            kd_step_key(e & 0x7Fu);
        else if (!(e & 0x80u) && kd.aud_on && kd.aud_key == (e & 0x7Fu))
            kd_aud_off();                           /* the black key let go: its sound ends */
    }
    if (kd.aud_on && kd.aud_key == 0xFFu && (int32_t)(fm1_ms - kd.aud_end) >= 0)
        kd_aud_off();
    /* HOME: a tap undoes (again: redoes); held: the next dance */
    if (pressed & hb)
        kd.home_on = 1, kd.home_t0 = fm1_ms;
    if (kd.home_on && (fm1_in.buttons & hb) && fm1_ms - kd.home_t0 >= 600u) {
        kd.home_on = 0;
        kd.dance = (uint8_t)((kd.dance + 1u) % 5u);
        kd_say(KD_DANCE_NAME[kd.dance], C_WHITE);
    }
    if (kd.home_on && !(fm1_in.buttons & hb)) {
        kd.home_on = 0;
        if (undo_swap(undo.valid && undo.undone))
            kd_say("UNDO", C_WHITE), kd.surprise = 10;
    }
    /* SAVE: a tap, the friend goes to sleep / wakes up (when one is alone: all wake up); held: the friend alone (solo),
     * the others asleep (held again: all awake) */
    {
        uint32_t sb = 1u << panel.btn[B_SAVE], f = song.sel % NTRK;
        if (pressed & sb)
            kd.save_on = 1, kd.save_t0 = fm1_ms;
        if (kd.save_on && (fm1_in.buttons & sb) && fm1_ms - kd.save_t0 >= 600u) {
            kd.save_on = 0;
            if (song.solo == 1u << f) {
                song.solo = 0;
                kd_say("ALL AWAKE!", C_WHITE);
            } else {
                song.solo = (uint8_t)(1u << f);
                trk[f].p[P_MUTE] = 0;
                kd_say("SOLO!", TE_COL_DEF[f]);
                kd.star_t = 30;
            }
        }
        if (kd.save_on && !(fm1_in.buttons & sb)) {
            kd.save_on = 0;
            if (song.solo) {
                song.solo = 0;
                kd_say("ALL AWAKE!", C_WHITE);
            } else {
                trk[f].p[P_MUTE] = (int16_t)!trk[f].p[P_MUTE];
                kd_say(trk[f].p[P_MUTE] ? "ZZZ..." : "HELLO!", TE_COL_DEF[f]);
            }
        }
    }
    /* EDIT, TRANSFORM: held, the keys are the 27 effects (seq.c key_down, the FX layer), each while its key is held; a
     * tap: a transformation picked by chance for a bar */
    {
        uint32_t eb = 1u << panel.btn[B_EDIT];
        if (pressed & eb)
            kd.edit_on = 1, kd.edit_key = 0, kd.edit_t0 = fm1_ms;
        if (kd.edit_on && notes)
            kd.edit_key = 1;
        if (kd.edit_on && !(fm1_in.buttons & eb)) {
            kd.edit_on = 0;
            if (!kd.edit_key && fm1_ms - kd.edit_t0 < 600u) {
                static const uint8_t KD_HEN[10] = {PX_STUT, PX_REV, PX_STOP, PX_TEL, PX_CRUSH, PX_ECHO, PX_WOBBLE,
                                                   PX_RWD, PX_OCT, PX_FREEZE};
                kd.fx = (int8_t)KD_HEN[kd_rand() % 10u];
                kd.fx_end = fm1_ms + 240000u / (uint32_t)song.g[G_BPM];   /* a bar */
                fm1_irq_off();
                punch.req = kd.fx;
                punch.keybit = 0;
                fm1_irq_on();
            }
        }
        if (kd.fx >= 0 && (int32_t)(fm1_ms - kd.fx_end) >= 0) {
            fm1_irq_off();
            if (!punch.keybit && punch.req == kd.fx)   /* (a key took it over: its release ends it) */
                punch.req = -1;
            fm1_irq_on();
            kd.fx = -1;
        }
        {   /* the effects change: the names of all playing (up to three: LOW+ECHO+GATE), in the newest one's colour
             * (one let go: the others' names; all let go: the label goes); shown as long as they play */
            uint32_t m = punch_on_mask(), nw = m & ~kd.fx_seen, i;
            if (m != kd.fx_seen && !m) {
                if (kd.fx_pop && kd.pop == KP_TEXT)
                    kd.pop_t = 0;
            } else if (m != kd.fx_seen) {
                char b[32];
                b[0] = 0;
                for (i = 0; i < PUNCH_NFX; i++)
                    if ((m >> i) & 1u) {
                        if (b[0])
                            str_cpy(b + str_len(b), "+", sizeof b - str_len(b));
                        str_cpy(b + str_len(b), PUNCH_NAME[i], sizeof b - str_len(b));
                    }
                for (i = 0; !(((nw ? nw : m) >> i) & 1u); i++)
                    ;
                if (nw || kd.fx_pop)                /* (one let go: only if its names are still shown) */
                    kd_say(b, nw ? KD_FAMCOL[KD_FXFAM[i]] : kd.pop_col), kd.fx_pop = 1;
            } else if (m && kd.fx_pop && kd.pop == KP_TEXT && kd.pop_t < 10u) {
                kd.pop_t = 10;
            }
            kd.fx_seen = m;
        }
    }
    /* GLO: a tap (let go within 1 s) the next ready-made loop; held 1 s: the ACID song */
    {
        uint32_t gb = 1u << panel.btn[B_GLO];
        if (pressed & gb) {
            kd.glo_on = 1;
            kd.glo_t0 = fm1_ms;
        }
        if (kd.glo_on && (fm1_in.buttons & gb)) {
            if (fm1_ms - kd.glo_t0 >= 1000u) {
                kd_song(1);
                kd.glo_on = 0;
            }
        } else if (kd.glo_on) {                     /* let go before: a ready-made loop for the friend */
            kd.glo_on = 0;
            if (song.sel == TRK_DRUM) {
                kd.beat = (uint8_t)((kd.beat + 1u) % (KD_NBEAT + 1u));
                kd_beat(kd.beat);
            } else {
                kd.tune[song.sel] = (uint8_t)((kd.tune[song.sel] + 1u) % (KD_NTUNE + 1u));
                kd_tune(song.sel, kd.tune[song.sel]);
            }
        }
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
        if (f == TRK_DRUM || !song.playing || kd_asleep(f))   /* hear the new sound (asleep too; the drums
                                                                     * always: a kit's kick, the row's sound in STEP) */
            kd_aud(f, kd.step ? kd_pen_note(f) : f == TRK_DRUM ? 0u
                                              : (uint32_t)clamp(KD_BASE[f] + 12 * song.octave, 0, 127));
        kd_say(kd_snd_name(f), TE_COL_DEF[f]);
        kd.love_t = 30;                             /* a new sound: hearts */
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {
        char b[12] = "SPEED ";
        if (song.g[G_BPM] < 180 && song.g[G_BPM] + 4 * s >= 180 && !kd.fall)
            kd.fall = 66, kd.fall_dir = 0;          /* too fast: it falls over */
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
    for (k = 0; k < 4u; k++) {                      /* (a friend asleep: its button breathes slowly, mostly off) */
        if (kd_asleep(k))
            led_put(k == song.sel ? nl : dl, panel.btn[FB[k]], (fm1_ms % 1500u) < 300u);
        else
            led_put(k == song.sel ? nl : dl, panel.btn[FB[k]], 1);
    }
    led_put(nl, panel.btn[B_PLAY], play_led() || (ci_on && ci_u % BEAT_U < BEAT_U / 4u));
    led_put(nl, panel.btn[B_REC], song.rec != 0u || ((rec_wait || ci_on) && blink) || (kd.clearing && ((fm1_ms / 50u) & 1u)));
    led_put(t->p[P_MUTE] || (song.solo && (fm1_ms / 250u) & 1u) ? nl : dl, panel.btn[B_SAVE], 1);   /* (solo: blinks) */
    led_put(!is_drum(t) && t->p[P_AMODE] ? nl : dl, panel.btn[B_ARP], 1);
    led_put(kd.step ? nl : dl, panel.btn[B_SEQ], 1);
    led_put(kd.dance ? nl : dl, panel.btn[B_HOME], 1);
    led_put(dl, panel.btn[B_GLO], 1);
    led_put(punch_on_mask() ? nl : dl, panel.btn[B_EDIT], 1);
    led_put(song.octave < 0 ? nl : dl, panel.btn[B_OCTDN], 1);
    led_put(song.octave > 0 ? nl : dl, panel.btn[B_OCTUP], 1);
    if (kd.step) {                                  /* the steps of the row picked on the white keys, the play head blinks;
                                                     * the black key of the row */
        for (k = 0; k < 27u; k++) {
            uint32_t on;
            if ((kd_black >> k) & 1u) {
                if (kd_black_n(k) == kd.pen[song.sel % NTRK] % 11u)
                    keys |= 1u << k;
                continue;
            }
            on = 0;                                 /* only the steps of the row picked (its sound, its note) */
            if (is_drum(t)) {
                on = dstep_has(&t->dstep[kd_kw[k]], KD_PEN_LANE[kd.pen[TRK_DRUM] % 11u]);
            } else if (kd_step_on(t, kd_kw[k], &n)) {
                const step_t *st = &t->step[kd_kw[k] & 15u];
                for (n = 0; n < st->n && n < 4u; n++)
                    on |= st->note[n] == kd_pen_note(song.sel % NTRK);
            }
            if ((int32_t)kd_kw[k] == ph)
                on = !on || blink;
            if (on)
                keys |= 1u << k;
        }
    } else {
        keys = fm1_in.notes | keys_sounding(t);
    }
    if (fm1_in.buttons & (1u << panel.btn[B_EDIT])) {   /* TRANSFORM: every key an effect, the one playing lit */
        uint32_t m = punch_on_mask(), i;
        for (keys = 0, i = 0; i < PUNCH_NFX; i++)
            if ((m >> i) & 1u)
                keys |= 1u << punch_key_of_fx(i);
            else if (punch_kind((int32_t)i) != PK_NONE)   /* (the keys that would do something: dim; three: none) */
                dim |= 1u << punch_key_of_fx(i);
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
/* the robot's place and size: its feet at (kd_cx, kd_by), scale kd_sx / kd_sy (1/256; x shrinks as it spins), kd_oy
 * added to every y (along its own up: a dip, a nod), kd_rot a quarter turn (1: lying, head to the right; 3: to the
 * left; 2: upside down). Robot coordinates: x across, y up is negative, 0 at its feet */
static int32_t kd_cx, kd_by, kd_sx, kd_sy, kd_oy, kd_rot;
UI_SMALL static void kd_xf(int32_t x, int32_t y, int32_t *X, int32_t *Y)
{
    int32_t xs = x * kd_sx / 256, ys = (y + kd_oy) * kd_sy / 256;
    *X = kd_cx + (kd_rot == 1 ? -ys : kd_rot == 3 ? ys : kd_rot == 2 ? -xs : xs);
    *Y = kd_by + (kd_rot == 1 ? xs : kd_rot == 3 ? -xs : kd_rot == 2 ? -ys : ys);
}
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
    int32_t a, b, e, f, t;
    kd_xf(x0, y0, &a, &b);
    kd_xf(x1, y1, &e, &f);
    if (b > f)
        t = b, b = f, f = t;
    kd_rrect(a, b, e, f, r * kd_sx / 256, c);
}
UI_SMALL static void kr_rect(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) { kr_rrect(x0, y0, x1, y1, 0, c); }
UI_SMALL static void kr_ell(int32_t x, int32_t y, int32_t r, uint16_t c)
{
    int32_t X, Y, rx = r * kd_sx / 256, ry = r * kd_sy / 256;
    kd_xf(x, y, &X, &Y);
    if (kd_rot & 1)
        kd_ell(X, Y, ry, rx, c);
    else
        kd_ell(X, Y, rx, ry, c);
}
UI_SMALL static void kd_thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy), i;
    n = n / 2 + 1;
    for (i = 0; i <= n; i++)
        te_disc(x0 + dx * i / n, y0 + dy * i / n, r, c);
}
UI_SMALL static void kr_thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)   /* robot coords */
{
    int32_t a, b, e, f;
    kd_xf(x0, y0, &a, &b);
    kd_xf(x1, y1, &e, &f);
    kd_thick(a, b, e, f, r, c);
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
UI_SMALL static void kd_icon(uint32_t f, int32_t cx, int32_t cy, uint16_t ink, uint16_t bg)   /* each friend's picture */
{
    switch (f) {
    case 0:                                         /* keys */
        cv_rect(cx - 9, cy - 7, 19, 14, ink);
        cv_rect(cx - 3, cy - 7, 1, 14, bg), cv_rect(cx + 3, cy - 7, 1, 14, bg);
        cv_rect(cx - 5, cy - 7, 3, 8, bg), cv_rect(cx + 2, cy - 7, 3, 8, bg);
        break;
    case 1:                                         /* a pair of notes */
        kd_note(cx - 7, cy + 6, 1, ink);
        break;
    case 2:
        kd_star(cx, cy, 9, 0, ink);
        break;
    default:                                        /* a drum and its sticks */
        cv_rect(cx - 9, cy - 2, 19, 9, ink);
        cv_rect(cx - 7, cy - 1, 15, 2, bg);
        cv_line(cx - 8, cy - 10, cx - 1, cy - 3, ink);
        cv_line(cx + 8, cy - 10, cx + 1, cy - 3, ink);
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
/* ------------------------------------------------------------- the look --- */
/* Flat and few colours, on black (after the OP-1 / OP-Z look): the four friends' colours, white, greys.
 * The robot: a light grey body with a black screen for a face, its ears and chest "knobs" in the friends' colours.
 * It moves for what the child does (kd.hy the hop, kd.arm the hands, kd.look the eyes, kd.joy the face; a key sends
 * a ring out round it) and for what plays, a part of it per friend, lit in the friend's colour as it moves: the
 * piano its left hand, the star its right, the bass its feet, the drums its knees (kick), head (snare) and antenna
 * (hats). It dances to the beat only with a dance on (HOME). What plays lights its chest knobs too. */
#define KD_BODY RGB(214, 214, 208)
#define KD_MUTE_COL RGB(96, 96, 104)            /* a friend asleep (muted): grey */
#define KD_MUTE_BG RGB(40, 40, 46)
#define KD_LIMB RGB(84, 84, 92)
#define KD_LINE RGB(54, 54, 60)
UI_SMALL static void kd_circle(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* an outline (64 points) */
{
    uint32_t i;
    for (i = 0; i < 1024u; i += 16u)
        cv_rect(cx + ((SINE[i] * r) >> 15), cy - ((SINE[(i + 256u) & 1023u] * r) >> 15), 2, 2, c);
}
/* a heart (love), a cross (dizzy): the robot's eyes */
UI_SMALL static void kr_heart(int32_t x, int32_t y, uint16_t c)
{
    int32_t k;
    kr_ell(x - 3, y - 2, 3, c);
    kr_ell(x + 3, y - 2, 3, c);
    for (k = 0; k < 6; k++)
        kr_rect(x - 6 + k, y - 1 + k, x + 6 - k, y + k, c);
}
UI_SMALL static void kd_robot(uint32_t beat, uint32_t ph)
{
    uint16_t col = TE_COL_DEF[song.sel % NTRK], eye = C_WHITE;
    int32_t S = 108 - song.octave * 8, lift = kd.hy / 16, dip = 0, sway = 0, back = 0, i, fo;
    int32_t arm[2] = {40, 40}, h = (int32_t)(4u * ph * (256u - ph) / 256u);   /* h: 0 on the beat .. 256 between */
    int32_t sx = S, lying = kd.fall > 18u && kd.fall <= 56u, flip = 0;
    uint32_t fm = punch_on_mask();               /* the effects playing (up to three: they add up) */
    uint16_t body = KD_BODY;
    const track_t *t = TSEL;
    /* TRANSFORM (EDIT): the effect playing transforms the robot */
#define KD_FX(x) ((fm >> (x)) & 1u)
#define KD_MELT (KD_FX(PX_STOP) || KD_FX(PX_HALF) || KD_FX(PX_FADE))
    if (KD_FX(PX_GATE) && ((fm1_ms / 70u) & 1u))
        return;                                     /* GATE: it blinks out */
    if (KD_FX(PX_REV) || KD_FX(PX_RWD))
        flip = 1;                                   /* REVERSE, REWIND: upside down */
    if (KD_MELT)
        kd.sleep = 1, S = S * 4 / 5;                /* STOP, HALF, FADE OUT: it melts, sleepy */
    if (KD_FX(PX_OCT) || KD_FX(PX_HPF) || KD_FX(PX_TEL))
        S = S * 3 / 5;                              /* OCT UP, HIGH, PHONE: tiny */
    if (KD_FX(PX_CRUSH) || KD_FX(PX_DOWN))
        body = TE_COL_DEF[(fm1_ms / 60u) & 3u];     /* CRUSH, ALIAS: a glitch of colours */
    else if (KD_FX(PX_FREEZE))
        body = RGB(180, 240, 255), kd.surprise = 2; /* FREEZE: ice */
    else if (KD_FX(PX_LPF) || KD_FX(PX_KLOW) || KD_FX(PX_KMID) || KD_FX(PX_KHIGH))
        body = RGB(110, 160, 255);                  /* LOW and the KILLs: under water */
    else if (KD_FX(PX_ECHO))
        body = RGB(200, 150, 255);
    else if (KD_FX(PX_MONO))
        body = RGB(110, 110, 116);
    sx = S;
    if (kd.fall) {                                  /* falling: it wobbles, lies flat, gets up */
        if (kd.fall > 56u)
            sway = (kd.fall & 2u) ? 8 : -8, arm[0] = arm[1] = 300;
        else if (lying)
            arm[0] = arm[1] = 256;
    } else if (song.playing && kd.dance && !kd_asleep(song.sel)) {
        switch (kd.dance) {
        case 1:                                     /* JUMP: up between the beats, down on them */
            lift += h * 16 / 256;
            arm[0] = arm[1] = 140 + h;
            if (ph < 40u)
                dip = (40 - (int32_t)ph) / 5;
            break;
        case 2:                                     /* WAVE: side to side over two beats, one arm up, then the other */
            sway = (SINE[((beat & 1u) * 512u + ph * 2u) & 1023u] * 7) >> 15;
            arm[beat & 1u] = 380 + (h >> 1);
            arm[!(beat & 1u)] = 90;
            lift += h * 4 / 256;
            break;
        case 3: {                                   /* ROBOT: a pose a beat, no in-between, turning left, right */
            static const int16_t POSE[4][2] = {{256, 20}, {20, 256}, {512, 140}, {140, 512}};
            arm[0] = POSE[beat & 3u][0];
            arm[1] = POSE[beat & 3u][1];
            kd.turn = (int8_t)((beat & 1u) ? 10 : -10);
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
    if (!kd.fall)
        for (i = 0; i < 2; i++)
            if (kd.arm[i] > arm[i])
                arm[i] = kd.arm[i];
    kd_sy = S;
    kd_sx = sx;
    kd_oy = 0;
    kd_rot = lying ? (kd.fall_dir ? 3 : 1) : 0;
    kd_sy = KD_MELT ? S * 3 / 5 : S;                /* (melting: squashed)*/
    if ((fm & 0x1Fu) || KD_FX(PX_LOOP8T))
        sway += ((fm1_ms / 33u) & 1u) ? 4 : -4;     /* the loops, STUTTER: it judders */
    if (KD_FX(PX_WOBBLE) || KD_FX(PX_FLANGE) || KD_FX(PX_PAN) || KD_FX(PX_ECHO))
        sway += (SINE[(fm1_ms / 2u) & 1023u] * 18) >> 15;   /* WOBBLE, FLANGER, AUTO-PAN, ECHO: it sways wide */
    kd_cx = 120 + sway;
    kd_by = 170;
    if (flip && !lying)
        kd_rot = 2, kd_by = 170 - 160 * S / 256;
    if (lying) {                                    /* on its side, on the floor, in the middle */
        kd_cx = 120 + (kd.fall_dir ? 74 : -74) * S / 256;
        kd_by = 170 - 46 * S / 256;
    }
    fo = kd.turn;                                   /* turned: the face, the ears, the knobs to that side */
    kd_oy = -lift;
    dip += kd.kick;                                 /* the kick: the knees bend */
    for (i = 0; i < 2; i++) {                       /* legs and feet; the bass stamps, a foot at a time, green */
        int32_t side = i ? 1 : -1, up = kd.leg_t && kd.leg == (uint32_t)i ? kd.leg_t : 0;
        uint16_t fc = up ? TE_COL_DEF[1] : KD_LIMB;
        kr_rect(side * 14 - 8 + fo / 2, -8 - up, side * 14 + 8 + fo / 2, -up, fc);
        kr_rect(side * 14 - 3, -36 + dip, side * 14 + 3, -8 - up, KD_LIMB);
    }
    kd_oy += dip;                                   /* everything above the knees dips */
    for (i = 0; i < 2; i++) {                       /* arms: 0 down .. 512 up */
        int32_t side = i ? 1 : -1, a = arm[i], L = 30;
        int32_t hx = side * (32 + ((SINE[a & 1023] * L) >> 15)), hy = -74 + ((SINE[(a + 256) & 1023] * L) >> 15);
        kr_thick(side * 32, -74, hx, hy, 3 * S / 256 + 1, KD_LIMB);
        kr_ell(hx, hy, 7, kd.hand_t[i] ? TE_COL_DEF[i ? 2 : 0] : body);   /* (the piano's hand blue, the star's yellow) */
    }
    kr_rrect(-32, -84, 32, -34, 4, body);        /* body; its chest: a knob per friend, lit while it plays */
    if (!back)
        for (i = 0; i < 4; i++) {
            kr_ell(-18 + i * 12 + fo / 2, -58, 5, kd.act[i] ? TE_COL_DEF[i] : KD_LINE);
            if (!kd.act[i])
                kr_ell(-18 + i * 12 + fo / 2, -58, 3, body);
        }
    kr_rect(-6, -90, 6, -84, KD_LIMB);              /* neck, ears (the friend's colour), head; the snare: a nod */
    kd_oy += kd.nod;
    kr_ell(-42 + fo * 3 / 2, -112, 7, col);
    kr_ell(42 + fo * 3 / 2, -112, 7, col);
    kr_rrect(-38, -140, 38, -88, 5, body);
    kr_thick(fo / 2, -140, kd.ant + fo / 2, -154, 1, KD_LIMB);   /* the antenna: the hats lean it; white while the */
    kr_ell(kd.ant * 5 / 4 + fo / 2, -158, 6, kd.hat_t ? TE_COL_DEF[3] : kd.act[song.sel % NTRK] ? C_WHITE : col);   /* friend plays */
    if (back)
        return;
    kr_rrect(-30 + fo, -132, 30 + fo, -96, 3, C_BLACK);   /* the face: a screen */
    {
        int32_t lk = kd.look + fo, ey = -118, e;
        int sleepy = kd.sleep || kd_asleep(song.sel), blink = (fm1_ms + 1700u) % 3300u < 130u;
        for (e = -1; e <= 1; e += 2) {
            int32_t ex = e * 13 + lk;
            if (lying) {                            /* dizzy: x x */
                kr_thick(ex - 5, ey - 5, ex + 5, ey + 5, 1, eye);
                kr_thick(ex - 5, ey + 5, ex + 5, ey - 5, 1, eye);
            } else if (kd.surprise || kd.fall)
                kr_rrect(ex - 6, ey - 8, ex + 6, ey + 8, 2, eye);
            else if (kd.love_t)                     /* a new sound: hearts */
                kr_heart(ex, ey, RGB(255, 90, 130));
            else if (kd.star_t) {                   /* the whole band plays: star eyes (below) */
            }
            else if (sleepy || blink || (kd.wink_t && e > 0))
                kr_rect(ex - 6, ey + 2, ex + 6, ey + 4, eye);
            else if (kd.joy) {                      /* playing: ^ ^ */
                kr_thick(ex - 6, ey + 3, ex, ey - 4, 1, eye);
                kr_thick(ex, ey - 4, ex + 6, ey + 3, 1, eye);
            } else
                kr_rrect(ex - 4, ey - 6, ex + 4, ey + 6, 2, eye);
            if (kd.star_t && !kd.love_t && !lying && !kd.fall) {
                int32_t X, Y;
                kd_xf(ex, ey, &X, &Y);
                kd_star(X, Y, 8 * S / 256 + 2, 0, RGB(255, 220, 60));
            }
        }
        if (lying)                                  /* the mouth: wobbly when dizzy, O surprised, open singing, a smile */
            for (e = -8; e <= 8; e += 2)
                kr_rect(lk / 2 + e, -104 + ((e & 2) ? 2 : 0), lk / 2 + e + 1, -103 + ((e & 2) ? 2 : 0), eye);
        else if (kd.surprise || kd.fall || kd.star_t)
            kr_ell(lk / 2, -104, 4, kd.star_t ? col : eye);
        else if (kd.joy && !sleepy)
            kr_rect(lk / 2 - 5, -108, lk / 2 + 5, -100, col);
        else
            kr_rect(lk / 2 - 7, -104, lk / 2 + 7, -102, eye);
    }
    if (lying) {                                    /* dizzy stars going round its head */
        int32_t X, Y, k;
        kd_xf(0, -150, &X, &Y);
        for (k = 0; k < 3; k++) {
            uint32_t a = fm1_ms / 3u + (uint32_t)k * 341u;
            kd_star(X + ((SINE[a & 1023u] * 18) >> 15), Y - 10 + ((SINE[(a + 256u) & 1023u] * 6) >> 15), 5, 0,
                    RGB(255, 220, 60));
        }
    }
    kd_rot = 0;
    kd_oy = 0;
}

/* a step's cell: the steps grouped by four (a beat), the play head's column lit */
UI_SMALL static int32_t kd_col_x(uint32_t s, int32_t x0, int32_t w) { return x0 + (int32_t)s * w + (int32_t)(s / 4u); }

/* STEP mode: the friend picked, full screen. A row per sound (the drums: 11 sounds, kick at the top; the others:
 * do re mi so la over two octaves, low at the top), 16 steps. The black keys pick the row in the same order (from
 * the left: the top row down), the white keys put a step on it or take it off. */
UI_SMALL static void kd_grid_step(void)
{
    uint32_t f = song.sel % NTRK, s, j, pen = kd.pen[f] % 11u;
    const track_t *t = TSEL;
    int32_t ph = kd_playhead(t);
    char lb[6];
    cv_rect(0, 30, 240, 210, C_BLACK);
    for (j = 0; j < 11u; j++) {
        int32_t y = 36 + (int32_t)j * 16;
        uint32_t note = f == TRK_DRUM ? KD_PEN_LANE[j] : KD_BASE[f % NPART] + KD_PENTA[j] + 12 * song.octave;
        uint16_t rc = kd_asleep(f) ? KD_MUTE_COL : kd_note_col(f, note);   /* (asleep: grey) */
        if (j == pen) {
            cv_rect(0, y - 1, 240, 16, RGB(44, 44, 50));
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
            cv_rect(x, y, 10, 14, exact ? rc : s % 4u ? RGB(28, 28, 32) : RGB(46, 46, 52));
            if (near && !exact)
                cv_rect(x + 2, y + 3, 6, 8, rc);
        }
    }
    if (kd.pop_t && kd.pop == KP_TEXT) {
        kd_big(120, 218, kd.pop_txt, 1, kd.pop_col);
    } else if (kd_asleep(f)) {                      /* asleep: say so, and how to wake it */
        cv_rect(0, 214, 240, 26, KD_MUTE_BG);
        kd_big(120, 218, "ZZZ  SAVE = WAKE UP", 1, C_WHITE);
    } else {
        kd_big(120, 218, kd_snd_name(f), 1, TE_COL_DEF[f]);
    }
    if (ci_on) {
        char d[2] = {(char)('4' - (ci_beat & 3u)), 0};
        kd_big(120, 70, d, 6, TE_RED);
    }
}

/* the clock: the loops of the four friends as four rings round the robot (inside out: piano, bass, star; the drums
 * outside), 16 steps clockwise from 12 o'clock (a beat at 12, 3, 6 and 9), the hand going round. A note is a dot of
 * its friend's colour, further out the higher (a chord: a white heart); the drums by shape: kick a big dot, snare /
 * clap a white square, toms and percussion a white dot, cymbals a ring, hats a small dot. A step that plays turns
 * white and sends a ring out; a new bar flashes the outside. */
#define KD_CY 136
static const uint8_t KD_RING[NTRK] = {48, 62, 76, 94};
UI_SMALL static void kd_cell_xy(uint32_t f, uint32_t s, int32_t d, int32_t *x, int32_t *y)
{
    uint32_t a = (s & 15u) * 64u;
    int32_t R = KD_RING[f % NTRK] + d;
    *x = 120 + ((SINE[a & 1023u] * R) >> 15);
    *y = KD_CY - ((SINE[(a + 256u) & 1023u] * R) >> 15);
}
UI_SMALL static void kd_drum_glyph(int32_t x, int32_t y, uint32_t m, int32_t big, uint16_t c)
{
    uint16_t w = big ? C_WHITE : c == TE_COL_DEF[3] ? C_WHITE : c;
    if (big)
        c = C_WHITE;
    if (m & 0x1800u)                                /* crash, ride: a ring */
        kd_circle(x, y, 8, c);
    if (m & 0x0003u)                                /* kicks: a big dot */
        te_disc(x, y, 7, c);
    if (m & 0x010Cu)                                /* snares, clap: a square */
        cv_rect(x - 4, y - 4, 9, 9, w);
    if (m & 0xE680u)                                /* rim, toms, shaker, conga, cowbell: a dot */
        te_disc(x, y, 3, w);
    if (m & 0x0070u)                                /* hats: a small dot */
        te_disc(x, y, 1, m & 0x010Fu ? C_BLACK : c);
}
UI_SMALL static void kd_clock(uint32_t beat, uint32_t ph)
{
    uint32_t f, s;
    if (kd.bar_t)                                   /* a bar begins: the outside flashes */
        kd_circle(120, KD_CY, 104 + (6 - kd.bar_t) * 2, rgb565_scale(C_WHITE, kd.bar_t, 6u));
    for (f = 0; f < NTRK; f++) {
        const track_t *t = &trk[f];
        uint16_t fc = kd_asleep(f) ? KD_MUTE_COL : TE_COL_DEF[f];   /* (asleep: grey) */
        if (f == song.sel)
            kd_circle(120, KD_CY, KD_RING[f], rgb565_scale(TE_COL_DEF[f], 1u, 2u));
        for (s = 0; s < 16u; s++) {
            int32_t x, y, pop = kd.cell_t[f] && kd.cell_s[f] == s;
            uint32_t n;
            kd_cell_xy(f, s, 0, &x, &y);
            if (f == TRK_DRUM && dstep_mask(&t->dstep[s])) {
                kd_drum_glyph(x, y, dstep_mask(&t->dstep[s]), pop, fc);
            } else if (f != TRK_DRUM && kd_step_on(t, s, &n)) {
                kd_cell_xy(f, s, clamp(((int32_t)n - (int32_t)KD_BASE[f]) / 4, -3, 4), &x, &y);
                te_disc(x, y, 4, pop ? C_WHITE : fc);
                if (t->step[s].n > 1u)
                    te_disc(x, y, 1, pop ? fc : C_WHITE);
            } else if (f != TRK_DRUM && t->step[s].time == ST_TIE) {
                te_disc(x, y, 2, rgb565_scale(fc, 1u, 2u));   /* a held note goes on */
            } else {
                cv_rect(x, y, 2, 2, s % 4u ? KD_LINE : RGB(120, 120, 128));
            }
            if (kd.cell_t[f] && kd.cell_s[f] == s)  /* the ring it sends out */
                kd_circle(x, y, 6 + (8 - kd.cell_t[f]) * 2, rgb565_scale(fc, kd.cell_t[f], 8u));
        }
    }
    if (song.playing) {                             /* the hand */
        uint32_t a = (beat & 3u) * 256u + ph;
        int32_t sx = SINE[a & 1023u], cy = SINE[(a + 256u) & 1023u];
        cv_line(120 + ((sx * 42) >> 15), KD_CY - ((cy * 42) >> 15), 120 + ((sx * 104) >> 15), KD_CY - ((cy * 104) >> 15), C_WHITE);
        cv_rect(119 + ((sx * 104) >> 15), KD_CY - 1 - ((cy * 104) >> 15), 4, 4, C_WHITE);
    }
}

/* under the robot's feet: a word said just now (a sound's name, the tempo, a beat), or a friend's volume */
UI_SMALL static void kd_label(void)
{
    if (ci_on) {                                    /* the count-in, huge, in place of the robot */
        char d[2] = {(char)('4' - (ci_beat & 3u)), 0};
        kd_big(120, KD_CY - 32, d, 4, C_WHITE);
        return;
    }
    if (!kd.pop_t)
        return;
    if (kd.pop == KP_VOL) {
        int32_t v = kd.pop_arg == TRK_DRUM ? song.g[G_DRLVL] : trk[kd.pop_arg & 3u].p[P_LEVEL];
        cv_rect(72, KD_CY + 40, 96, 16, C_WHITE);
        cv_rect(73, KD_CY + 41, 94, 14, C_BLACK);
        cv_rect(75, KD_CY + 43, v * 90 / 127, 10, TE_COL_DEF[kd.pop_arg & 3u]);
        return;
    }
    {
        int32_t w = text_w(&FONT_S, kd.pop_txt) / 2 + 6;
        cv_rect(120 - w - 1, KD_CY + 38, 2 * w + 2, 20, kd.pop_col);
        cv_rect(120 - w, KD_CY + 39, 2 * w, 18, C_BLACK);
        kd_big(120, KD_CY + 40, kd.pop_txt, 1, C_WHITE);
    }
}

/* TRANSFORM's map (EDIT held): the keyboard as on the FM-1, each key's effect as a picture, the effects in six families
 * by colour (blue: repeat, yellow: time and speed, green: filters, pink: funny voices, purple: space, orange: move
 * and vanish), the effect playing lit: a strip along the bottom, the robot transforming above it */
static const uint16_t KD_FXICON[PUNCH_NFX][11] = {   /* 11 x 11, bit 10 the left */
    {0x1E0, 0x210, 0x408, 0x43E, 0x41C, 0x208, 0x050, 0x050, 0x070, 0x010, 0x010},
    {0x1E0, 0x210, 0x408, 0x43E, 0x41C, 0x208, 0x020, 0x050, 0x020, 0x050, 0x020},
    {0x1E0, 0x210, 0x408, 0x43E, 0x41C, 0x208, 0x098, 0x1A0, 0x0B0, 0x0A8, 0x090},
    {0x1E0, 0x210, 0x408, 0x43E, 0x41C, 0x208, 0x198, 0x044, 0x088, 0x050, 0x19C},
    {0x000, 0x554, 0x554, 0x554, 0x554, 0x554, 0x554, 0x554, 0x554, 0x000, 0x000},
    {0x000, 0x080, 0x180, 0x3FE, 0x7FF, 0x3FE, 0x180, 0x080, 0x000, 0x000, 0x000},
    {0x000, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x3FE, 0x000},
    {0x100, 0x304, 0x108, 0x110, 0x12C, 0x042, 0x084, 0x108, 0x21E, 0x000, 0x000},
    {0x000, 0x7C0, 0x020, 0x010, 0x010, 0x008, 0x008, 0x004, 0x006, 0x001, 0x000},
    {0x000, 0x01F, 0x020, 0x040, 0x040, 0x080, 0x080, 0x100, 0x300, 0x400, 0x000},
    {0x000, 0x38E, 0x7DF, 0x603, 0x603, 0x000, 0x0F8, 0x1FC, 0x3FE, 0x3FE, 0x000},
    {0x000, 0x007, 0x004, 0x01C, 0x010, 0x070, 0x040, 0x1C0, 0x100, 0x700, 0x000},
    {0x000, 0x000, 0x444, 0x2AA, 0x111, 0x000, 0x444, 0x2AA, 0x111, 0x000, 0x000},
    {0x000, 0x71C, 0x514, 0x514, 0x514, 0x514, 0x514, 0x514, 0x5F7, 0x000, 0x000},
    {0x000, 0x044, 0x622, 0x722, 0x7A2, 0x722, 0x622, 0x044, 0x000, 0x000, 0x000},
    {0x000, 0x000, 0x180, 0x240, 0x421, 0x012, 0x00C, 0x000, 0x000, 0x000, 0x000},
    {0x000, 0x000, 0x000, 0x000, 0x070, 0x070, 0x570, 0x277, 0x577, 0x077, 0x000},
    {0x000, 0x700, 0x700, 0x700, 0x700, 0x700, 0x750, 0x727, 0x757, 0x707, 0x000},
    {0x000, 0x700, 0x700, 0x700, 0x770, 0x770, 0x775, 0x772, 0x775, 0x770, 0x000},
    {0x000, 0x000, 0x042, 0x0C6, 0x1CE, 0x3DE, 0x1CE, 0x0C6, 0x042, 0x000, 0x000},
    {0x020, 0x070, 0x0F8, 0x1DC, 0x326, 0x020, 0x020, 0x020, 0x020, 0x020, 0x000},
    {0x000, 0x318, 0x4A4, 0x042, 0x000, 0x318, 0x4A4, 0x042, 0x000, 0x000, 0x000},
    {0x000, 0x000, 0x104, 0x306, 0x7FF, 0x306, 0x104, 0x000, 0x000, 0x000, 0x000},
    {0x020, 0x124, 0x0A8, 0x070, 0x7FF, 0x070, 0x0A8, 0x124, 0x020, 0x000, 0x000},
    {0x1E0, 0x210, 0x408, 0x43E, 0x41C, 0x208, 0x09C, 0x148, 0x088, 0x148, 0x088},
    {0x000, 0x0E0, 0x1F0, 0x3F8, 0x3F8, 0x3F8, 0x1F0, 0x0E0, 0x000, 0x000, 0x000},
    {0x000, 0x7FF, 0x7FC, 0x7F0, 0x7C0, 0x700, 0x400, 0x000, 0x000, 0x000, 0x000},
};
UI_SMALL static void kd_fxicon(uint32_t fx, int32_t x, int32_t y, uint16_t c)
{
    uint32_t i, j;
    for (j = 0; j < 11u; j++)
        for (i = 0; i < 11u; i++)
            if ((KD_FXICON[fx % PUNCH_NFX][j] >> (10u - i)) & 1u)
                cv_pset(x + (int32_t)i, y + (int32_t)j, c);
}
UI_SMALL static void kd_fxmap(void)                 /* a strip along the bottom: the robot stays in sight */
{
    uint32_t k, pass, kind, n, on = punch_on_mask();   /* (the effects playing: white) */
    cv_rect(0, 194, 240, 46, C_BLACK);
    for (n = 0, k = on; k; k &= k - 1u)
        n++;
    for (k = 0; k < 3u; k++)                        /* three places: one filled an effect playing */
        if (k < n)
            cv_rect(206 + (int32_t)k * 11, 184, 8, 8, C_WHITE);
        else
            cv_rect(206 + (int32_t)k * 11, 184, 8, 8, KD_LINE), cv_rect(207 + (int32_t)k * 11, 185, 6, 6, C_BLACK);
    for (pass = 0; pass < 2u; pass++)               /* white keys, then black keys over them */
        for (k = 0; k < 27u; k++) {
            int32_t fx = punch_fx_of_key(k), x = kd_kx[k], black = (int32_t)((kd_black >> k) & 1u);
            uint16_t c;
            uint32_t lit;
            if (black != (int32_t)pass || fx < 0)
                continue;
            c = KD_FAMCOL[KD_FXFAM[fx]];
            lit = (on >> fx) & 1u;
            kind = on && !lit ? punch_kind(fx) : PK_ADD;   /* (effects playing: what the others would do) */
            if (!black) {                           /* held: white; joins: as before; takes the ring one's place:
                                                     * dark, its icon light; nothing: grey, no icon */
                cv_rect(x, 196, 14, 44, lit ? C_WHITE : kind == PK_ADD ? kd_light(c)
                                                   : kind == PK_SWAP ? rgb565_scale(c, 1u, 3u) : KD_MUTE_BG);
                if (kind != PK_NONE)
                    kd_fxicon((uint32_t)fx, x + 2, 227, lit ? c : kind == PK_SWAP ? kd_light(c) : C_BLACK);
            } else {
                cv_rect(x - 1, 196, 14, 26, C_BLACK);
                cv_rect(x, 196, 12, 24, lit ? C_WHITE : kind == PK_ADD ? rgb565_scale(c, 2u, 3u)
                                                   : kind == PK_SWAP ? rgb565_scale(c, 1u, 4u) : KD_MUTE_BG);
                if (kind != PK_NONE)
                    kd_fxicon((uint32_t)fx, x + 1, 205, lit ? c : kind == PK_SWAP ? kd_light(c) : C_WHITE);
            }
        }
}

UI_SMALL static void kd_scene(void)
{
    uint32_t beat = 0, ph = song.playing ? kd_phase(&beat) : 0u, k;
    if (kd.step) {
        kd_grid_step();
    } else {
        cv_rect(0, 28, 240, 212, C_BLACK);
        kd_circle(120, KD_CY, 38, song.playing && ph < 48u ? RGB(150, 150, 156) : KD_LINE);   /* the beat, round the robot */
        if (kd.key_t)                               /* a key played: a ring goes out */
            kd_circle(120, KD_CY, 40 + (8 - kd.key_t) * 2, rgb565_scale(TE_COL_DEF[song.sel % NTRK], kd.key_t, 8u));
        kd_clock(beat, ph);
        if (!ci_on)
            kd_robot(beat, ph);
        if ((kd.sleep || kd_asleep(song.sel)) && ((fm1_ms / 600u) & 1u))   /* asleep, or the friend muted */
            kd_big(152, KD_CY - 36, kd_asleep(song.sel) ? "Zz" : "Z", 2, C_WHITE);
        kd_label();
    }
    if (fm1_in.buttons & (1u << panel.btn[B_EDIT]))
        kd_fxmap();                                 /* TRANSFORM: the keys' effects */
    /* the top: the four friends (the one picked filled), the tempo and its beats, REC */
    cv_rect(0, 0, 240, 28, C_BLACK);
    for (k = 0; k < 4u; k++) {
        int32_t bx = 4 + (int32_t)k * 34;
        uint16_t c = TE_COL_DEF[k];
        if ((song.solo >> k) & 1u)                  /* alone (solo): a white frame round it */
            cv_rect(bx - 2, 0, 34, 28, C_WHITE);
        if (kd_asleep(k)) {                         /* asleep: grey, crossed out */
            cv_rect(bx, 2, 30, 24, k == song.sel ? c : KD_MUTE_COL);
            cv_rect(bx + 2, 4, 26, 20, KD_MUTE_BG);
            kd_icon(k, bx + 15, 14, KD_MUTE_COL, KD_MUTE_BG);
            cv_line(bx + 3, 23, bx + 27, 5, C_WHITE);
            cv_line(bx + 4, 23, bx + 28, 5, C_WHITE);
        } else if (k == song.sel) {
            cv_rect(bx, 2, 30, 24, c);
            kd_icon(k, bx + 15, 14, C_BLACK, c);
        } else {
            cv_rect(bx, 2, 30, 24, kd.act[k] ? C_WHITE : c);
            cv_rect(bx + 1, 3, 28, 22, C_BLACK);
            kd_icon(k, bx + 15, 14, c, C_BLACK);
        }
    }
    {
        char b[8];
        uint32_t beat = 0;
        if (song.playing)
            kd_phase(&beat);
        fmt_int(b, song.g[G_BPM]);
        cv_text(144, 2, &FONT_S, b, C_WHITE);
        cv_text(144 + text_w(&FONT_S, b) + 3, 2, &FONT_S, "BPM", RGB(110, 110, 118));
        for (k = 0; k < 4u; k++)                    /* the beats of the bar */
            cv_rect(145 + (int32_t)k * 10, 20, 7, 5, song.playing && (beat & 3u) == k ? (k ? C_WHITE : TE_COL_DEF[3]) : KD_LINE);
    }
    if (song.rec || ((rec_wait || ci_on) && ((fm1_ms / 250u) & 1u)))
        te_disc(224, 14, 8, TE_RED);
    else
        kd_circle(224, 14, 7, RGB(110, 40, 44));
    if (song.rec)                                   /* recording: a red frame */
        cv_rect(0, 28, 2, 212, TE_RED), cv_rect(238, 28, 2, 212, TE_RED);
}

/* once a drawn frame: what played since (the knobs), the step that plays (its ring), the hop, the hands */
UI_SMALL static void kd_update(void)
{
    uint32_t hit, i;
    fm1_irq_off();
    hit = vis_hit;
    vis_hit = 0;
    vis_kick_hit = 0;
    fm1_irq_on();
    for (i = 0; i < NTRK; i++) {
        int32_t ph = kd_playhead(&trk[i]);
        uint32_t n;
        if (kd.act[i])
            kd.act[i]--;
        if ((hit >> i) & 1u)
            kd.act[i] = 5;
        if (kd.cell_t[i])
            kd.cell_t[i]--;
        if (ph != kd.last_ph[i] && ph >= 0 && ph < 16) {
            if (kd_step_on(&trk[i], (uint32_t)ph, &n) && !kd_asleep(i)) {
                kd.cell_t[i] = 8;
                kd.cell_s[i] = (uint8_t)ph;
            }

        }
        kd.last_ph[i] = (int8_t)ph;
    }
    /* the music moves the robot, a part per friend: the piano its left hand, the star its right (higher for a higher
     * note), the bass its feet, the drums its knees (kick), its head (snare, clap) and its antenna (hats) */
    if (!kd_asleep(0) && (hit & 1u))
        kd.arm[0] = (int16_t)clamp(180 + ((int32_t)vis_note[0] - 48) * 8, 180, 480), kd.hand_t[0] = 6;
    if (!kd_asleep(2) && (hit & 4u))
        kd.arm[1] = (int16_t)clamp(180 + ((int32_t)vis_note[2] - 60) * 8, 180, 480), kd.hand_t[1] = 6;
    if (!kd_asleep(1) && (hit & 2u))
        kd.leg ^= 1u, kd.leg_t = 5;
    if (!kd_asleep(TRK_DRUM)) {
        if (pad_lit[0] >= 5u || pad_lit[1] >= 5u)
            kd.kick = 8;
        if (pad_lit[2] >= 5u || pad_lit[3] >= 5u || pad_lit[8] >= 5u)
            kd.nod = 5;
        if (pad_lit[4] >= 5u || pad_lit[5] >= 5u || pad_lit[6] >= 5u)
            kd.ant = (int8_t)(kd.ant > 0 ? -6 : 6), kd.hat_t = 3;
    }
    for (i = 0; i < 2u; i++)
        if (kd.hand_t[i])
            kd.hand_t[i]--;
    if (kd.kick)
        kd.kick = (uint8_t)(kd.kick * 2u / 3u);
    if (kd.nod)
        kd.nod--;
    if (kd.leg_t)
        kd.leg_t--;
    if (kd.hat_t)
        kd.hat_t--;
    kd.ant = (int8_t)(kd.ant * 3 / 4);
    kd.bar_seen |= (uint8_t)hit;
    if (song.playing) {                             /* a bar begins: the outside flashes; the whole band played the
                                                     * bar before: star eyes, hands up, a hop; else a wink */
        uint32_t b;
        kd_phase(&b);
        if (b / 4u != kd.last_bar) {
            kd.last_bar = b / 4u;
            kd.bar_t = 6;
            if ((kd.bar_seen & 15u) == 15u) {
                kd.star_t = 24;
                kd.arm[0] = kd.arm[1] = 512;
                if (!kd.hy)
                    kd.hv = 70;
            } else if (kd.bar_seen) {
                kd.wink_t = 6;
            }
            kd.bar_seen = 0;
        }
    } else {
        kd.last_bar = 0xFFFFFFFFu;
        kd.bar_seen = 0;
    }
    if (kd.bar_t)
        kd.bar_t--;
    if (kd.star_t)
        kd.star_t--;
    if (kd.love_t)
        kd.love_t--;
    if (kd.wink_t)
        kd.wink_t--;
    kd.mash = (uint8_t)(kd.mash * 13u / 16u);
    if (kd.fall) {
        if (--kd.fall == 18u) {                     /* up again, with a hop */
            kd.hv = 70;
            kd.surprise = 10;
        }
    }
    if (!kd.joy && kd.turn && kd.dance != 3u)       /* back to the front */
        kd.turn = (int8_t)(kd.turn > 0 ? kd.turn - 1 : kd.turn + 1);
    if (kd.key_t)
        kd.key_t--;
    if (kd.hy || kd.hv) {
        kd.hy = (int16_t)(kd.hy + kd.hv);
        kd.hv = (int16_t)(kd.hv - 10);
        if (kd.hy <= 0)
            kd.hy = 0, kd.hv = 0;
    }
    for (i = 0; i < 2u; i++)
        kd.arm[i] = (int16_t)(kd.arm[i] > 50 ? kd.arm[i] - 50 : 0);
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
    kd.sleep = !song.playing && fm1_ms - kd.idle_ms > 40000u;   /* alone for 40 s: asleep */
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
        cv_rect(0, 0, 240, 28, C_BLACK);
        kd_big(120, 4, "ROBO BEAT", 1, C_WHITE);
        cv_oy = 0;
        cv_blit(0, pass * 120u);
    }
    kd.joy = 0;
}
#endif /* FELUCCA_KIDS */
