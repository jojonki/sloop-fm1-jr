/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP KIDS (ROBO BEAT): the FM-1 as a groovebox a five-year-old can play.
 *
 * One button, one job: no pages, no layers, no menus, nothing held to reach something else. The same engine,
 * sequencer and sounds as SLOOP; only the panel and the screen change. A robot on the screen dances to the beat,
 * hops and waves at every key, lights its chest for every friend that plays, and falls asleep when left alone.
 *
 *   keys            play the friend picked (the drum friend: 16 drums on the white keys)
 *   FX SEL ENV LFO  pick a friend: 1 PIANO (blue), 2 BASS (green), 3 STAR (yellow), 4 DRUMS (orange)
 *   ALGORITHM       pick a friend too
 *   PRESETS         the friend's sound (a short list of sounds that are fun on their own)
 *   SELECT          tempo (slow 60 .. fast 180)
 *   KNOB 1..4       each friend's volume (the knob of its colour)
 *   PLAY            play / stop
 *   REC             record into the loop (stopped: 4 counts, then it records); hold: clear the friend's loop
 *   EDIT            undo (again: redo)
 *   GLO             a ready-made beat (each press the next one, then none)
 *   SEQ             a ready-made tune for the friend picked (drums: a beat)
 *   ARP             sparkle: the friend's arpeggiator on / off
 *   SAVE            the friend goes to sleep (mute) / wakes up
 *   HOME            the next dance
 *   OCT- / OCT+     lower / higher (both: back to the middle); the robot grows / shrinks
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
static const char *const KD_DANCE_NAME[4] = {"JUMP!", "WAVE!", "ROBOT!", "SPIN!"};

/* ---------------------------------------------------------------- state --- */
#define KD_NP 14u                                   /* flying notes and stars */
enum { KP_NONE, KP_TEXT, KP_VOL, KP_COUNT };
static struct {
    uint8_t dance, swallow, hs_both, rec_on, clearing, sleep;
    uint8_t snd[NTRK], beat, tune[NPART];
    uint8_t s_tempo, s_count, s_qoff;               /* the REC screen's settings, given back on leaving */
    int16_t s_click;
    uint32_t combo_t0, rec_t0, idle_ms;
    uint8_t rec_prev, wait_prev;
    int16_t hy, hv;                                 /* the hop: height and speed (1/16 px) */
    int16_t squash, arm[2], joy, surprise, flash;
    uint16_t flash_col;
    int8_t look;
    uint8_t act[NTRK], floor[NTRK], lvl;
    uint8_t pop, pop_t, pop_arg;
    uint16_t pop_col;
    char pop_txt[16];
    struct { int16_t x, y, vx, vy; uint8_t life, kind, col; } p[KD_NP];
    uint32_t rnd;
} kd;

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
    } else {
        kd_say("NO TUNE", TE_COL_DEF[f % NPART]);
    }
}

/* ------------------------------------------------------- enter / leave --- */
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
    kd.idle_ms = fm1_ms;
    kd.rnd ^= fm1_ms;
    lcd_fill(0, 0, 240, 240, C_BLACK);
}
UI_SMALL static void kids_leave(void)
{
    kids_on = 0;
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

/* --------------------------------------------------------------- input --- */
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
    if (notes) {                                     /* the robot looks at the keys, hops, waves */
        for (k = 0; k < 27u; k++)
            if ((notes >> k) & 1u) {
                kd.look = (int8_t)(((int32_t)k - 13) / 2);
                kd.arm[k >= 13u] = 512;
            }
        if (kd.hy == 0)
            kd.hv = 60;
        kd.joy = 12;
    }
    /* HOME and SAVE act on release, unless both were down (the way to SLOOP) */
    if ((fm1_in.buttons & (hb | sb)) == (hb | sb))
        kd.hs_both = 1;
    {
        static uint32_t prev;
        uint32_t up = prev & ~fm1_in.buttons & (hb | sb);
        prev = fm1_in.buttons;
        if (up && !kd.hs_both) {
            if (up & hb) {
                kd.dance = (uint8_t)((kd.dance + 1u) & 3u);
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
        case B_GLO:
            kd.beat = (uint8_t)((kd.beat + 1u) % (KD_NBEAT + 1u));
            kd_beat(kd.beat);
            if (kd.beat && !song.playing)
                transport_req = 1;
            break;
        case B_SEQ:
            if (song.sel == TRK_DRUM) {
                kd.beat = (uint8_t)((kd.beat + 1u) % (KD_NBEAT + 1u));
                kd_beat(kd.beat);
            } else {
                kd.tune[song.sel] = (uint8_t)((kd.tune[song.sel] + 1u) % (KD_NTUNE + 1u));
                kd_tune(song.sel, kd.tune[song.sel]);
            }
            if (!song.playing && (kd.tune[song.sel % NPART] || kd.beat))
                transport_req = 1;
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
UI_SMALL static void kids_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, dl[FM1_NCOL] = {0};
    static const uint8_t FB[4] = {B_FX, B_SCL, B_ENV, B_LFO};
    uint32_t k, c, keys, blink = (fm1_ms / 125u) & 1u;
    const track_t *t = TSEL;
    for (k = 0; k < 4u; k++)
        led_put(k == song.sel ? nl : dl, panel.btn[FB[k]], 1);
    led_put(nl, panel.btn[B_PLAY], play_led() || (ci_on && ci_u % BEAT_U < BEAT_U / 4u));
    led_put(nl, panel.btn[B_REC], song.rec != 0u || ((rec_wait || ci_on) && blink) || (kd.clearing && ((fm1_ms / 50u) & 1u)));
    led_put(t->p[P_MUTE] ? nl : dl, panel.btn[B_SAVE], 1);
    led_put(!is_drum(t) && t->p[P_AMODE] ? nl : dl, panel.btn[B_ARP], 1);
    led_put(dl, panel.btn[B_GLO], 1);
    led_put(dl, panel.btn[B_SEQ], 1);
    led_put(dl, panel.btn[B_EDIT], 1);
    led_put(dl, panel.btn[B_HOME], 1);
    led_put(song.octave < 0 ? nl : dl, panel.btn[B_OCTDN], 1);
    led_put(song.octave > 0 ? nl : dl, panel.btn[B_OCTUP], 1);
    keys = fm1_in.notes | keys_sounding(t);
    for (k = 0; k < 27u; k++)
        led_put(nl, 14u + k, (int)((keys >> k) & 1u));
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

UI_SMALL static void kd_robot(uint32_t beat, uint32_t ph)
{
    uint16_t col = TE_COL_DEF[song.sel % NTRK], lt = kd_light(col), dk = kd_dark(col);
    uint16_t face = RGB(16, 24, 44), eye = RGB(150, 250, 255), grey = RGB(150, 156, 170);
    int32_t S = 218 - song.octave * 22, lift = kd.hy / 16, dip = 0, sway = 0, back = 0, i;
    int32_t arm[2] = {48, 48}, h = (int32_t)(4u * ph * (256u - ph) / 256u);   /* h: 0 on the beat .. 256 between */
    int32_t sx = S;
    const track_t *t = TSEL;
    if (song.playing && !t->p[P_MUTE]) {
        switch (kd.dance) {
        case 0:                                     /* JUMP: up between the beats, down on them */
            lift += h * 16 / 256;
            arm[0] = arm[1] = 140 + h;
            if (ph < 40u)
                dip = (40 - (int32_t)ph) / 5;
            break;
        case 1:                                     /* WAVE: side to side over two beats, one arm up, then the other */
            sway = (SINE[((beat & 1u) * 512u + ph * 2u) & 1023u] * 14) >> 15;
            arm[beat & 1u] = 380 + (h >> 1);
            arm[!(beat & 1u)] = 90;
            lift += h * 4 / 256;
            break;
        case 2: {                                   /* ROBOT: a pose a beat, no in-between */
            static const int16_t POSE[4][2] = {{256, 20}, {20, 256}, {512, 140}, {140, 512}};
            arm[0] = POSE[beat & 3u][0];
            arm[1] = POSE[beat & 3u][1];
            kd.look = (int8_t)((beat & 1u) ? -5 : 5);
            if (ph < 48u)
                dip = 3;
            break;
        }
        default: {                                  /* SPIN: a turn every two beats (the robot thins out and turns its back) */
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
    } else {                                        /* idle: breathing */
        dip = (SINE[(fm1_ms / 4u) & 1023u] + 32768) >> 15;
        if (kd.sleep)
            dip += 5, arm[0] = arm[1] = 10;
    }
    for (i = 0; i < 2; i++)
        if (kd.arm[i] > arm[i])
            arm[i] = kd.arm[i];
    dip += kd.squash / 40;
    kd_sy = S;
    kd_sx = sx;
    kd_cx = 120 + sway;
    kd_by = 192;
    /* the shadow on the floor, smaller as it jumps */
    kd_ell(kd_cx, 193, (44 - lift) * S / 256, 4, RGB(30, 10, 50));
    kd_by = 192 - lift * S / 256;
    /* legs and feet */
    kr_rrect(-24, -9, -6, 0, 3, dk);
    kr_rrect(6, -9, 24, 0, 3, dk);
    kr_rect(-19, -36 + dip, -11, -9, grey);
    kr_rect(11, -36 + dip, 19, -9, grey);
    kd_by += dip * S / 256;                         /* everything above the knees dips */
    /* arms (behind the body on the far side does not matter: both in front) */
    for (i = 0; i < 2; i++) {
        int32_t side = i ? 1 : -1, a = arm[i], L = 30;
        int32_t x0 = KX(side * 32), y0 = KY(-74);
        int32_t x1 = x0 + side * ((SINE[a & 1023] * L) >> 15) * kd_sx / 256;
        int32_t y1 = y0 + ((SINE[(a + 256) & 1023] * L) >> 15) * kd_sy / 256;
        kd_thick(x0, y0, x1, y1, 5 * kd_sy / 256, grey);
        kd_ell(x1, y1, 8 * kd_sx / 256, 8 * kd_sy / 256, lt);
    }
    /* body and its chest: a light for each friend that plays */
    kr_rrect(-32, -84, 32, -34, 9, col);
    kr_rrect(-22, -70, 22, -44, 4, back ? dk : face);
    if (!back)
        for (i = 0; i < 4; i++)
            kr_ell(-15 + i * 10, -57, 4, kd.act[i] ? TE_COL_DEF[i] : RGB(40, 44, 60));
    /* neck, head, ears */
    kr_rrect(-8, -90, 8, -82, 1, grey);
    kr_rrect(-46, -122, -36, -100, 3, dk);
    kr_rrect(36, -122, 46, -100, 3, dk);
    kr_rrect(-38, -140, 38, -88, 11, col);
    /* antenna: its bulb flashes with every note */
    kd_thick(KX(0), KY(-140), KX(0), KY(-154), 2, grey);
    kr_ell(0, -159, 7, kd.flash ? kd.flash_col : lt);
    if (kd.flash > 4)
        kd_star(KX(0), KY(-159), 14, fm1_ms, C_WHITE);
    if (back) {
        kr_rrect(-12, -124, 12, -104, 3, dk);       /* its back: a hatch */
        return;
    }
    /* the face: a screen with eyes and a mouth */
    kr_rrect(-30, -132, 30, -96, 7, face);
    {
        int32_t lk = kd.look, ey = -118, e;
        int sleepy = kd.sleep || t->p[P_MUTE];
        int blink = (fm1_ms + 1700u) % 3300u < 130u;
        for (e = -1; e <= 1; e += 2) {
            int32_t ex = e * 13 + lk;
            if (kd.surprise) {
                kr_ell(ex, ey, 9, eye);
                kr_ell(ex, ey, 4, face);
            } else if (sleepy || blink) {
                kr_rect(ex - 7, ey, ex + 7, ey + 2, eye);
            } else if (kd.joy) {                    /* happy: ^ ^ */
                kd_thick(KX(ex - 7), KY(ey + 3), KX(ex), KY(ey - 5), 2, eye);
                kd_thick(KX(ex), KY(ey - 5), KX(ex + 7), KY(ey + 3), 2, eye);
            } else {
                kr_ell(ex, ey, 6, eye);
                kr_ell(ex + 2, ey - 2, 2, C_WHITE);
            }
        }
        /* the mouth: open as loud as the music, else a smile */
        if (kd.lvl > 40 && !sleepy)
            kr_ell(lk / 2, -104, 3 + kd.lvl / 40, eye);
        else
            for (e = -9; e <= 9; e++)
                cv_rect(KX(e + lk / 2), KY(-101 - e * e / 14), 2, 2, eye);
        kr_ell(-24, -106, 3, RGB(255, 120, 150));   /* cheeks */
        kr_ell(24, -106, 3, RGB(255, 120, 150));
    }
}

UI_SMALL static void kd_scene(void)
{
    uint32_t beat = 0, ph = song.playing ? kd_phase(&beat) : 0u, i, k;
    int32_t y;
    /* the sky: a gradient, stars that twinkle */
    for (y = 0; y < 190; y += 2) {
        uint32_t q = (uint32_t)y * 32u / 190u;
        cv_rect(0, y, 240, 2, RGB(10 + q * 2, 8 + q, 40 + q * 2));
    }
    for (i = 0; i < 14u; i++) {
        uint32_t sx = (i * 97u + 13u) % 236u, sy = 36u + (i * 53u) % 120u, tw = (fm1_ms / 200u + i * 7u) % 9u;
        cv_rect((int32_t)sx, (int32_t)sy, tw < 3u ? 3 : 2, tw < 3u ? 3 : 2, tw < 3u ? C_WHITE : RGB(120, 120, 170));
    }
    /* the light behind the robot, pulsing on the beat */
    {
        int32_t r = 66 + (song.playing ? (int32_t)((255u - ph) * 10u / 255u) : 0);
        te_disc(120, 112, r, rgb565_scale(TE_COL_DEF[song.sel % NTRK], 1u, 4u));
    }
    /* the dance floor: tiles that light with the beat and the drums */
    for (k = 0; k < 16u; k++) {
        uint32_t cx = k % 8u, cy = k / 8u, c = (cx + cy + beat) % 4u;
        int lit = song.playing && ((cx + cy * 3u + beat) % 3u == 0u);
        uint16_t tc = TE_COL_DEF[c];
        if (kd.floor[c])
            lit = 1;
        cv_rect((int32_t)cx * 30, 194 + (int32_t)cy * 23, 29, 22, lit ? tc : rgb565_scale(tc, 1u, 4u));
    }
    cv_rect(0, 190, 240, 4, RGB(60, 40, 90));
    kd_robot(beat, ph);
    /* notes and stars flying */
    for (i = 0; i < KD_NP; i++)
        if (kd.p[i].life) {
            uint16_t c = TE_COL_DEF[kd.p[i].col & 3u];
            if (kd.p[i].kind == 2u)
                kd_big(kd.p[i].x, kd.p[i].y, "Z", 2, C_WHITE);
            else if (kd.p[i].kind)
                kd_star(kd.p[i].x, kd.p[i].y, 7, kd.p[i].life * 20u, c);
            else
                kd_note(kd.p[i].x, kd.p[i].y, kd.p[i].col == 1u, c);
        }
    /* the top: the four friends, the speed, REC */
    cv_rect(0, 0, 240, 32, RGB(8, 6, 24));
    for (k = 0; k < 4u; k++) {
        int32_t bx = 4 + (int32_t)k * 38;
        uint16_t c = TE_COL_DEF[k], bg = k == song.sel ? c : rgb565_scale(c, 1u, 3u);
        if (k == song.sel)
            kd_rrect(bx - 2, 0, bx + 35, 31, 6, C_WHITE);
        kd_rrect(bx, 2, bx + 33, 29, 5, bg);
        kd_icon(k, bx + 17, 16, bg, bg);
        if (trk[k].p[P_MUTE])
            cv_text(bx + 23, 0, &FONT_S, "z", C_WHITE);
    }
    {
        uint32_t n = ((uint32_t)song.g[G_BPM] - 60u) / 25u + 1u;
        for (k = 0; k < 5u; k++)
            cv_rect(162 + (int32_t)k * 7, 26 - (int32_t)k * 4, 5, 4 + (int32_t)k * 4,
                    k < n ? RGB(80 + k * 40, 230 - k * 30, 60) : RGB(40, 40, 60));
    }
    if (song.rec || ((rec_wait || ci_on) && ((fm1_ms / 250u) & 1u)))
        te_disc(222, 16, 10, TE_RED);
    else
        te_disc(222, 16, 10, RGB(60, 20, 30));
    if (song.rec) {                                 /* recording: a red frame */
        cv_rect(0, 32, 4, 208, TE_RED), cv_rect(236, 32, 4, 208, TE_RED), cv_rect(0, 236, 240, 4, TE_RED);
    }
    /* the count-in, huge; else a word in a bubble */
    if (ci_on) {
        char d[2] = {(char)('4' - (ci_beat & 3u)), 0};
        kd_big(122, 54, d, 6, RGB(60, 0, 0));
        kd_big(120, 50, d, 6, TE_RED);
    } else if (kd.pop_t) {
        uint16_t c = kd.pop == KP_VOL ? TE_COL_DEF[kd.pop_arg & 3u] : kd.pop_col;
        kd_rrect(14, 192, 225, 239, 12, C_WHITE);       /* (over the floor: the robot's face stays seen) */
        kd_rrect(18, 196, 221, 235, 9, RGB(20, 16, 40));
        if (kd.pop == KP_VOL) {
            int32_t v = kd.pop_arg == TRK_DRUM ? song.g[G_DRLVL] : trk[kd.pop_arg & 3u].p[P_LEVEL];
            kd_icon(kd.pop_arg & 3u, 40, 215, c, RGB(20, 16, 40));
            cv_rect(62, 207, 148, 16, RGB(50, 50, 70));
            cv_rect(62, 207, v * 148 / 127, 16, c);
        } else {
            kd_big(120, 199, kd.pop_txt, 2, c);
        }
    }
}

/* once a drawn frame: what played since, the hop, the arms, the particles */
UI_SMALL static void kd_update(void)
{
    uint32_t hit, i, kick;
    int32_t pk = 0;
    uint8_t note[NTRK];
    fm1_irq_off();
    hit = vis_hit;
    vis_hit = 0;
    kick = vis_kick_hit;
    vis_kick_hit = 0;
    for (i = 0; i < NTRK; i++)
        note[i] = vis_note[i];
    for (i = 0; i < NPART; i++) {
        if (trk[i].peak > pk)
            pk = trk[i].peak;
        trk[i].peak = 0;
    }
    if (drums.peak > pk)
        pk = drums.peak;
    drums.peak = 0;
    fm1_irq_on();
    pk >>= 6;
    kd.lvl = (uint8_t)(pk > 255 ? 255 : pk);
    for (i = 0; i < NTRK; i++) {
        if (kd.act[i])
            kd.act[i]--;
        if (kd.floor[i])
            kd.floor[i]--;
        if (!((hit >> i) & 1u))
            continue;
        kd.act[i] = 6;
        kd.flash = 8;
        kd.flash_col = TE_COL_DEF[i];
        if (i == TRK_DRUM) {
            uint32_t lane = lane_of_note(note[i]);
            if (lane == 2u || lane == 3u || lane == 8u)        /* snare, clap: hands up */
                kd.arm[kd_rand() & 1u] = 420;
            kd.floor[kd_rand() & 3u] = 3;
        }
        {   /* a note (a synth friend) or a star (the drums) flies off */
            uint32_t j;
            for (j = 0; j < KD_NP && kd.p[j].life; j++)
                ;
            if (j < KD_NP && (i != TRK_DRUM || (kd_rand() & 3u) == 0u)) {
                kd.p[j].life = 40;
                kd.p[j].kind = i == TRK_DRUM;
                kd.p[j].col = (uint8_t)i;
                kd.p[j].x = (int16_t)(i == TRK_DRUM ? 20 + kd_rand() % 200u : 120 + ((int32_t)note[i] - 66) * 3);
                kd.p[j].y = (int16_t)(i == TRK_DRUM ? 190 : 60);
                kd.p[j].vx = (int16_t)((int32_t)(kd_rand() % 7u) - 3);
                kd.p[j].vy = (int16_t)(-2 - (int32_t)(kd_rand() % 3u));
            }
        }
    }
    if (kick) {
        kd.squash = 160;
        kd.floor[0] = kd.floor[2] = 3;
    }
    /* the hop */
    if (kd.hy || kd.hv) {
        kd.hy = (int16_t)(kd.hy + kd.hv);
        kd.hv = (int16_t)(kd.hv - 10);
        if (kd.hy <= 0)
            kd.hy = 0, kd.hv = 0;
    }
    kd.squash = (int16_t)(kd.squash * 3 / 4);
    for (i = 0; i < 2u; i++)
        kd.arm[i] = (int16_t)(kd.arm[i] > 30 ? kd.arm[i] - 30 : 0);
    if (kd.joy)
        kd.joy--;
    if (kd.surprise)
        kd.surprise--;
    if (kd.flash)
        kd.flash--;
    if (kd.pop_t)
        kd.pop_t--;
    if (!kd.pop_t)
        kd.pop = KP_NONE;
    if (!song.playing && kd.look)                    /* the eyes come back to the middle */
        kd.look = (int8_t)(kd.look > 0 ? kd.look - ((fm1_ms & 7u) == 0u) : kd.look + ((fm1_ms & 7u) == 0u));
    /* alone for 40 s: asleep, Zs float up */
    kd.sleep = !song.playing && fm1_ms - kd.idle_ms > 40000u;
    if (kd.sleep && (fm1_ms / 33u) % 45u == 0u) {
        for (i = 0; i < KD_NP && kd.p[i].life; i++)
            ;
        if (i < KD_NP) {
            kd.p[i].life = 50, kd.p[i].kind = 2, kd.p[i].col = 0;
            kd.p[i].x = 150, kd.p[i].y = 60, kd.p[i].vx = 1, kd.p[i].vy = -1;
        }
    }
    for (i = 0; i < KD_NP; i++)
        if (kd.p[i].life) {
            kd.p[i].life--;
            kd.p[i].x = (int16_t)(kd.p[i].x + kd.p[i].vx);
            kd.p[i].y = (int16_t)(kd.p[i].y + kd.p[i].vy);
            if (kd.p[i].y < 30)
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
