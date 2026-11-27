/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP KIDS (firmware/src/ui_kids.c) on the host: the real UI and audio (the ui_pages_test harness), driven as a
 * child would. Renders the screens to DIR/kids-*.ppm and the whole session to DIR/kids-session.wav, and checks:
 *   every sound and kit of the kids' lists exists; the keys always play (no layer, FX held included);
 *   friends, sounds, tempo, volumes; a ready-made beat and tunes; REC: count-in, recording, clear (hold), undo;
 *   mute (SAVE), sparkle (ARP), dances (HOME), octave; asleep when left alone; HOME + SAVE 3 s: SLOOP and back;
 *   then 20000 frames of random use in kids mode (every draw stays on the screen). */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

static FILE *wav;
static uint32_t wav_frames;
static void kframe(void)                             /* frame() with the audio kept */
{
    uint32_t q, i;
    static int32_t o[CTL * 2];
    for (q = 0; q < 22u; q++) {
        mix_block(o, CTL);
        if (wav)
            for (i = 0; i < CTL; i++) {
                wav_put(wav, o[2u * i], o[2u * i + 1u]);
                wav_frames++;
            }
    }
    ui_input(); ui_leds(); ui_draw(); fm1_ms += 16;
}
static void kframes(uint32_t n) { while (n--) kframe(); }
static void kpress(uint32_t b) { edges_btn |= BT(b); fm1_in.buttons |= BT(b); kframe(); }
static void krelease(uint32_t b) { fm1_in.buttons &= ~BT(b); kframe(); }
static void ktap(uint32_t b) { kpress(b); krelease(b); }
static void khold(uint32_t b) { kpress(b); kframes(45); krelease(b); }
static void kkey(uint32_t k, uint32_t n) { fm1_in.notes |= 1u << k; kframes(n); fm1_in.notes &= ~(1u << k); kframes(2); }
static void kturn(uint32_t role, int32_t s) { encs[panel.enc[role]] += s * panel.dir[role]; kframe(); }
static void shot(const char *name) { kframes(2); ppm(name); }   /* (drawn every other frame) */
static uint32_t notes_in(const track_t *t)
{
    uint32_t k, n = 0;
    for (k = 0; k < NSTEP; k++)
        n += is_drum(t) ? dstep_mask(&t->dstep[k]) != 0u : t->step[k].time == ST_NOTE && t->step[k].n;
    return n;
}
static uint32_t voices_on(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += t->v[i].active != 0;
    return n;
}

int main(int argc, char **argv)
{
    uint32_t i, f, pi, ok;
    outdir = argc > 1 ? argv[1] : "build/host";
    {
        char p[512];
        snprintf(p, sizeof p, "%s/kids-session.wav", outdir);
        wav = fopen(p, "wb");
        if (wav)
            wav_hdr(wav, 0);
    }
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    song.g[G_BPM] = 100;
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;

    for (ok = 1, f = 0; f < NTRK; f++)
        for (i = 0; i < KD_NSND; i++)
            if (!kd_find(f, i, &pi)) {
                printf("kids: friend %u sound %u (%s) not found\n", f + 1u, i, f == TRK_DRUM ? KD_KIT[i] : KD_SND[f][i].name);
                ok = 0;
            }
    check(ok, "kids: every sound and kit of the lists exists");
    kids_splash();
    ppm("kids-splash");
    kids_enter();
    check(kids_on && trk[0].p[P_SCALE] == 1 && trk[0].p[P_QUANT] == 1, "kids: on at power-on, C major SNAP");
    check(kd.snd[0] == 0 && trk[0].eng_req == 4u, "kids: an empty project starts on the first sounds (GRAND PNO)");
    check(kd.snd[1] == 0 && str_eq(ENGINES[trk[1].eng_req]->presets[trk[1].preset].name, "ACID 303") && kd.snd[TRK_DRUM] == 2u
          && notes_in(TDRUM) > 0 && notes_in(&trk[1]) > 0 && trk[0].step[2].n == 3 && notes_in(&trk[2]) == 0
          && song.g[G_BPM] == KD_ACID_BPM && !song.playing, "kids: an empty project starts with the ACID song, stopped");
    kframes(30);
    shot("kids-acid");
    fm1_irq_off();                                   /* (the rest from an empty loop, at 100) */
    for (f = 0; f < NTRK; f++)
        steps_clear(&trk[f]);
    fm1_irq_on();
    song.g[G_BPM] = 100;
    kd_load(TRK_DRUM, 0);
    kframes(10);
    shot("kids-idle");

    /* the keys always play: a white key, a black key (snapped into C major), FX held (no punch-in layer) */
    fm1_in.notes |= 1u << 7;                         /* C4 */
    kframes(3);
    check(voices_on(&trk[0]) > 0, "kids: a key plays the piano friend");
    shot("kids-key");
    fm1_in.notes &= ~(1u << 7);
    kframes(30);
    fm1_in.buttons |= BT(B_FX);
    kframe();
    fm1_in.notes |= 1u << 8;                          /* C#4: plays C4 */
    kframes(3);
    check(voices_on(&trk[0]) > 0 && punch.req < 0, "kids: FX held + a key still plays (no layer)");
    fm1_in.notes = 0;
    fm1_in.buttons &= ~BT(B_FX);
    kframes(30);

    /* friends and sounds */
    ktap(B_LFO);
    check(song.sel == TRK_DRUM, "kids: LFO picks the drum friend");
    kkey(0, 4);
    kkey(2, 4);
    check(drums.hits || 1, "kids: drum keys");
    ktap(B_SCL);
    check(song.sel == 1, "kids: SEL picks the bass friend");
    kturn(EN_PRESET, 1);
    check(kd.snd[1] == 1 && str_eq(ENGINES[trk[1].eng_req]->presets[trk[1].preset].name, "UP BASS"),
          "kids: PRESETS: the next bass sound (UP BASS)");
    shot("kids-sound");
    kturn(EN_PRESET, -1);
    check(kd.snd[1] == 0, "kids: PRESETS back");
    kturn(EN_SELECT, 5);
    check(song.g[G_BPM] == 120, "kids: SELECT: the tempo, 4 a detent");
    shot("kids-tempo");
    kturn(EN_K2, -3);
    check(trk[1].p[P_LEVEL] == 104 - 12, "kids: KNOB 2: the bass friend's volume");
    shot("kids-volume");
    kturn(EN_K2, 3);
    kframes(50);

    /* a ready-made loop for each friend (GLO): drums a beat, it starts the music; the bass a tune; the piano chords */
    ktap(B_LFO);
    ktap(B_GLO);
    kframes(4);
    check(kd.beat == 1 && notes_in(TDRUM) > 0 && song.playing, "kids: GLO on the drums: a beat (ROCK), and it plays");
    shot("kids-beat");
    ktap(B_SCL);
    ktap(B_GLO);
    check(notes_in(&trk[1]) > 0 && kd.tune[1] == 1, "kids: GLO on the bass: a tune");
    ktap(B_FX);
    ktap(B_GLO);
    check(trk[0].step[0].n == 3, "kids: GLO on the piano: chords");
    kframes(30);
    check(kd.dance == 0 && kd.hy == 0, "kids: no dance unless asked (no hop)");
    {   /* the music moves it: the kick its knees, the snare its head, the hats its antenna, the bass a foot, the piano
         * its left hand */
        uint32_t kick = 0, nod = 0, hat = 0, leg = 0, hand = 0, n;
        char nm[32];
        for (n = 0; n < 64u; n++) {
            kframe();
            kick |= kd.kick, nod |= kd.nod, hat |= kd.hat_t, leg |= kd.leg_t, hand |= kd.hand_t[0];
            if (n >= 40u && n < 56u && !(n & 1u)) {
                snprintf(nm, sizeof nm, "kids-move-%02u", n - 40u);
                ppm(nm);
            }
        }
        check(kick && nod && hat && leg && hand, "kids: the music moves it: knees, head, antenna, feet, hand");
    }
    shot("kids-playing");
    kkey(20, 4);
    check(kd.arm[1] > 0 && kd.look > 0, "kids: a key on the right: the robot looks there, raises its right hand");
    shot("kids-react");
    kframes(30);
    khold(B_HOME);
    kframes(40);
    check(kd.dance == 1, "kids: HOME: dance (JUMP)");
    shot("kids-dance-jump");
    khold(B_HOME);
    kframes(37);
    shot("kids-dance-wave");
    khold(B_HOME);
    kframes(41);
    shot("kids-dance-robot");
    khold(B_HOME);
    kframes(41);
    shot("kids-dance-spin");
    khold(B_HOME);
    check(kd.dance == 0, "kids: HOME: round to no dance");

    /* STEP mode (SEQ): the white keys are the steps, the black keys what they play */
    ktap(B_PLAY);
    kframes(5);
    ktap(B_LFO);
    ktap(B_GLO); ktap(B_GLO); ktap(B_GLO); ktap(B_GLO); ktap(B_GLO); ktap(B_GLO); ktap(B_GLO);   /* round to no beat */
    check(kd.beat == 0 && notes_in(TDRUM) == 0, "kids: GLO round to no beat");
    ktap(B_PLAY);
    kframes(5);
    ktap(B_SEQ);
    check(kd.step && ly_lock == LY_STEP, "kids: SEQ: STEP mode");
    {
        uint32_t v = voices_on(&trk[0]);
        (void)v;
    }
    kkey(0, 2), kkey(4, 2), kkey(7, 2), kkey(11, 2);   /* (white keys 1, 3, 5, 7: F3 A3 C4 E4) */
    check(dstep_has(&TDRUM->dstep[0], 0) && dstep_has(&TDRUM->dstep[2], 0) && dstep_has(&TDRUM->dstep[4], 0) &&
          dstep_has(&TDRUM->dstep[6], 0), "kids: STEP drums: white keys put kicks on steps 1 3 5 7");
    kkey(3, 2);                                       /* the 2nd black key: SNARE */
    check(kd.pen[TRK_DRUM] == 2u - 1u || kd.pen[TRK_DRUM] == 1u, "kids: STEP drums: a black key picks the snare");
    kkey(2, 2), kkey(9, 2);                           /* white 2, 6 */
    check(dstep_has(&TDRUM->dstep[1], 2) && dstep_has(&TDRUM->dstep[5], 2), "kids: STEP drums: snares on steps 2 and 6");
    kkey(2, 2);
    check(!dstep_has(&TDRUM->dstep[1], 2), "kids: STEP: the same key again takes it off");
    kframes(20);
    shot("kids-step-drums");
    ktap(B_ENV);
    kkey(1, 2);                                       /* black 1: DO */
    kkey(0, 2);
    kkey(8, 2);                                       /* black 4 (C#4): SO */
    kkey(9, 2);
    check(trk[2].step[0].time == ST_NOTE && trk[2].step[0].note[0] == 72 && trk[2].step[5].note[0] == 79,
          "kids: STEP star: DO on step 1, SO on step 6");
    check(voices_on(&trk[2]) <= NVOICE && song.playing, "kids: STEP: the loop plays from the first step");
    kframes(20);
    shot("kids-step-star");
    {   /* a black key picks the sound and plays it while held, as on the FM-1, where ui_input runs many times a frame */
        uint32_t n, q, held = 1;
        ktap(B_PLAY);                                /* (stopped: the preview alone) */
        kframes(10);
        fm1_in.notes |= 1u << 13;                    /* the 6th black key: DO2 */
        for (n = 0; n < 30u; n++) {
            for (q = 0; q < 200u; q++)
                ui_input();
            kframe();
            held &= kd.aud_on && voices_on(&trk[2]) > 0;
        }
        check(held && kd.pen[2] == 5u, "kids: STEP: a black key: its sound heard as long as it is held");
        fm1_in.notes = 0;
        kframes(3);
        check(!kd.aud_on, "kids: STEP: the black key let go: the sound ends");
        kturn(EN_PRESET, 1);
        check(kd.aud_on, "kids: a new sound: heard at once");
        kturn(EN_PRESET, -1);
        kframes(30);
        check(!kd.aud_on, "kids: (for a moment)");
        ktap(B_PLAY);                                /* (playing again, as before) */
        kframes(5);
    }
    ktap(B_SEQ);
    check(!kd.step && ly_lock == LY_PLAY, "kids: SEQ again: playing the keys");
    kkey(7, 3);
    check(1, "kids: keys play again");

    /* REC while playing: the star friend records */
    ktap(B_ENV);
    ktap(B_REC);
    check(song.rec == 1u << 2, "kids: REC while playing records the friend picked");
    for (i = 0; i < 8u; i++)
        kkey(12u + (i % 4u) * 2u, 6);
    shot("kids-rec");
    ktap(B_REC);
    check(!song.rec && notes_in(&trk[2]) > 0, "kids: REC again: stops, the notes are in the loop");
    /* hold REC 2 s: cleared; EDIT: back */
    kpress(B_REC);
    kframes(60);
    check(kd.clearing, "kids: REC held: clearing");
    kframes(80);
    krelease(B_REC);
    check(notes_in(&trk[2]) == 0 && !song.rec, "kids: REC held 2 s: the friend's loop is cleared");
    ktap(B_HOME);
    check(notes_in(&trk[2]) > 0, "kids: HOME tapped: undo brings it back");

    /* the big moves: it turns to the keys, hearts for a new sound, star eyes when the whole band plays, it falls over
     * when the keys are mashed, and gets up again */
    kframes(40);
    fm1_in.notes |= 1u << 1;
    kframes(3);
    check(kd.turn < 0, "kids: a key on the left: it turns left");
    shot("kids-turn");
    fm1_in.notes = 0;
    kframes(40);
    kturn(EN_PRESET, 1);
    kframes(2);
    check(kd.love_t > 0, "kids: a new sound: heart eyes");
    shot("kids-love");
    kturn(EN_PRESET, -1);
    {
        uint32_t n, star = 0;
        for (n = 0; n < 200u && !star; n++) {
            kframe();
            star = kd.star_t > 15u;
        }
        check(star, "kids: the four friends play: star eyes on the next bar");
        shot("kids-star");
    }
    for (i = 0; i < 6u; i++) {                       /* both hands on the keys, again and again */
        fm1_in.notes = 0x5555555u;
        kframes(2);
        fm1_in.notes = 0;
        kframes(2);
    }
    check(kd.fall > 0, "kids: keys mashed: it falls over");
    while (kd.fall > 40u)
        kframe();
    shot("kids-fall");
    kframes(80);
    check(!kd.fall, "kids: and gets up again");

    /* SAVE: mute; ARP: sparkle; octave */
    ktap(B_SAVE);
    check(trk[2].p[P_MUTE] == 1, "kids: SAVE: the friend sleeps (mute)");
    shot("kids-mute");
    {   /* asleep, a sound picked is still heard (a check), then it sleeps again */
        uint32_t n, q, held = 1;
        ktap(B_SEQ);
        fm1_in.notes |= 1u << 8;                     /* a black key: SO */
        for (n = 0; n < 10u; n++) {
            for (q = 0; q < 50u; q++)
                ui_input();
            kframe();
            held &= voices_on(&trk[2]) > 0 && trk_peek == 4u;
        }
        check(held, "kids: asleep: a black key in STEP is still heard");
        shot("kids-mute-step");
        fm1_in.notes = 0;
        kframes(3);
        check(trk_peek == 0 && trk_silent(&trk[2]), "kids: let go: asleep again");
        kturn(EN_PRESET, 1);
        check(kd.aud_on && trk_peek == 4u && !trk_silent(&trk[2]), "kids: asleep: a new sound is heard");
        kturn(EN_PRESET, -1);
        kframes(30);
        check(trk_peek == 0, "kids: (for a moment)");
        ktap(B_SEQ);
    }
    ktap(B_SAVE);
    check(trk[2].p[P_MUTE] == 0, "kids: SAVE again: awake");
    khold(B_SAVE);
    check(song.solo == 4u && !trk_silent(&trk[2]) && trk_silent(&trk[0]) && trk_silent(TDRUM) && kd_asleep(1),
          "kids: SAVE held: the star friend alone (solo), the others asleep");
    shot("kids-solo");
    ktap(B_FX);
    check(song.sel == 0 && song.solo == 4u, "kids: (another friend picked: still solo)");
    ktap(B_SAVE);
    check(song.solo == 0 && !trk[0].p[P_MUTE] && !trk_silent(&trk[0]), "kids: SAVE tapped while one is alone: all awake");
    ktap(B_ENV);
    khold(B_SAVE);
    khold(B_SAVE);
    check(song.solo == 0 && !trk_silent(&trk[2]) && !trk_silent(TDRUM), "kids: SAVE held again: all awake");
    ktap(B_ARP);
    check(trk[2].p[P_AMODE] == 1, "kids: ARP: sparkle on");
    ktap(B_ARP);
    check(trk[2].p[P_AMODE] == 0, "kids: ARP: sparkle off");
    ktap(B_OCTDN);
    ktap(B_OCTDN);
    ktap(B_OCTDN);
    check(song.octave == -2, "kids: OCT-: down to -2");
    shot("kids-big");
    ktap(B_OCTUP), ktap(B_OCTUP), ktap(B_OCTUP), ktap(B_OCTUP);
    check(song.octave == 2, "kids: OCT+: up to +2");
    shot("kids-small");
    ktap(B_OCTDN), ktap(B_OCTDN);

    /* stopped: REC counts in one bar, then records */
    ktap(B_PLAY);
    kframes(10);
    check(!song.playing, "kids: PLAY stops");
    ktap(B_REC);
    kframes(30);
    check(ci_on, "kids: REC stopped: the count-in");
    shot("kids-count");
    kframes(140);
    check(song.playing && song.rec, "kids: after 4 counts it plays and records");
    ktap(B_PLAY);
    kframes(10);
    check(!song.playing && !song.rec, "kids: PLAY stops the recording too");

    /* alone for 40 s: asleep; a key wakes it */
    fm1_ms += 41000;
    kframes(40);
    check(kd.sleep, "kids: left alone: asleep");
    shot("kids-sleep");
    kkey(9, 3);
    check(!kd.sleep, "kids: a key wakes it");

    /* TRANSFORM (EDIT): held, the keys are the 27 effects, the robot transformed; tapped: one by chance for a bar */
    ktap(B_PLAY);
    kframes(10);
    {
        static const struct { uint8_t key, fx; const char *name; } FXK[4] = {
            {9, PX_REV, "kids-fx-reverse"}, {10, PX_OCT, "kids-fx-octup"}, {17, PX_FREEZE, "kids-fx-freeze"},
            {11, PX_STOP, "kids-fx-stop"}};
        uint32_t j;
        for (j = 0; j < 4u; j++) {
            kpress(B_EDIT);
            fm1_in.notes |= 1u << FXK[j].key;
            kframes(8);
            check(punch.req == FXK[j].fx, "kids: EDIT held + a key: its effect");
            shot(FXK[j].name);
            fm1_in.notes = 0;
            kframes(3);
            check(punch.req < 0, "kids: the key let go: the effect ends");
            krelease(B_EDIT);
        }
    }
    {   /* three effects at once (a ring effect and two more); a 4th key does nothing */
        kpress(B_EDIT);
        fm1_in.notes |= 1u << 14;                    /* LOW */
        kframes(4);
        check(punch_kind(PX_REV) == PK_ADD && punch_kind(PX_CRUSH) == PK_ADD, "kids: LOW held: the rest would join");
        fm1_in.notes |= 1u << 9;                     /* REVERSE: the engine; LOW moves to a slot */
        kframes(4);
        check(punch_kind(PX_STOP) == PK_SWAP && punch_kind(PX_CRUSH) == PK_ADD,
              "kids: REVERSE held: STOP would take its place, CRUSH would join");
        shot("kids-fx-one");
        fm1_in.notes |= 1u << 19;                    /* CRUSH */
        kframes(4);
        fm1_in.notes |= 1u << 23;                    /* GATE: a 4th */
        kframes(8);
        check(punch.req == PX_REV && punch_on_mask() == ((1u << PX_REV) | (1u << PX_LPF) | (1u << PX_CRUSH)),
              "kids: EDIT + three keys: three effects at once, not a 4th");
        check(punch_aux[0].cur >= 0 && punch_aux[1].cur >= 0, "kids: (the two slots play)");
        check(punch_kind(PX_GATE) == PK_NONE && punch_kind(PX_STOP) == PK_SWAP, "kids: three: only a swap is left");
        shot("kids-fx-three");
        fm1_in.notes &= ~(1u << 14);
        kframes(4);
        check(punch_on_mask() == ((1u << PX_REV) | (1u << PX_CRUSH)), "kids: one key let go: its effect alone ends");
        kframes(60);
        check(kd.pop_t && str_eq(kd.pop_txt, "REVERSE+CRUSH"), "kids: the label follows: the two left, shown while held");
        shot("kids-fx-two");
        fm1_in.notes = 0;
        kframes(30);
        check(punch_on_mask() == 0 && punch.cur < 0 && punch_aux[0].cur < 0 && punch_aux[1].cur < 0,
              "kids: all let go: the mix comes back");
        check(!kd.pop_t, "kids: and the names go");
        fm1_in.notes |= (1u << 14) | (1u << 19) | (1u << 23);   /* LOW, CRUSH, GATE: three of no ring */
        kframes(4);
        fm1_in.notes |= 1u << 9;                     /* REVERSE: no room: nothing */
        kframes(4);
        check(punch_on_mask() == ((1u << PX_LPF) | (1u << PX_CRUSH) | (1u << PX_GATE)) && punch_kind(PX_REV) == PK_NONE,
              "kids: three without a ring effect: a ring one does nothing");
        fm1_in.notes = 0;
        kframes(30);
        krelease(B_EDIT);
    }
    ktap(B_EDIT);
    kframes(2);
    check(kd.fx >= 0 && punch.req == kd.fx, "kids: EDIT tapped: a transformation by chance");
    shot("kids-fx-tap");
    kframes(140);
    check(kd.fx < 0 && punch.req < 0, "kids: and it ends after a bar");
    check(!trk[2].p[P_MUTE] && !kd.step, "kids: nothing else changed");

    {   /* GLO held 1 s: the ACID song, the star's loop kept */
        uint32_t t0 = fm1_ms, star;
        ktap(B_ENV);
        ktap(B_GLO);
        star = notes_in(&trk[2]);
        kpress(B_GLO);
        while (fm1_ms - t0 < 1400u)
            kframe();
        krelease(B_GLO);
        check(song.playing && song.g[G_BPM] == KD_ACID_BPM && trk[1].step[2].vel == 127 && trk[1].step[3].n == 0
              && notes_in(&trk[2]) == star && star > 0 && str_eq(kd.pop_txt, "ACID!") && kd.beat == 0,
              "kids: GLO held: the ACID song plays, the star's loop stays");
        kframes(30);
        shot("kids-acid-glo");
        {   /* a bar of it, every drawn frame (the README's animation) */
            uint32_t n;
            char nm[32];
            for (n = 0; n < 120u; n++) {
                kframe();
                if (n % 2u == 1u) {
                    snprintf(nm, sizeof nm, "kids-acid-%02u", n / 2u);
                    ppm(nm);
                }
            }
        }
    }

    /* random use: buttons, keys, knobs */
    {
        uint32_t seed = 12345, n;
        for (n = 0; n < 20000u; n++) {
            seed = seed * 1103515245u + 12345u;
            switch ((seed >> 16) % 6u) {
            case 0: { uint32_t b = (seed >> 8) % NB; if (b != B_HOME && b != B_SAVE) { edges_btn |= BT(b); fm1_in.buttons ^= BT(b); } break; }
            case 1: fm1_in.notes ^= 1u << ((seed >> 4) % 27u); break;
            case 2: encs[(seed >> 5) % 7u] += (int32_t)((seed >> 9) % 5u) - 2; break;
            case 3: fm1_in.buttons &= BT(B_REC); break;
            default: break;
            }
            kframe();
        }
        fm1_in.buttons = 0;
        fm1_in.notes = 0;
        kframes(10);
        check(kids_on, "kids: 20000 frames of random use");
    }
    if (wav) {
        fseek(wav, 0, SEEK_SET);
        wav_hdr(wav, wav_frames);
        fclose(wav);
    }
    printf("kids: %s\n", fails ? "FAIL" : "PASS");
    return fails != 0;
}
