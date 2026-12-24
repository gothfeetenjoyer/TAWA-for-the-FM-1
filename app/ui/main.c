/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the controls (knobs, keys, buttons), the lights, the foot and the frame. (Part of app.c's unity:
 * included there in order.) */

/* LOAF BREAKER: KICK FX: the FX page on the kick's slots (4, 5); (TEST) EDIT KICK's FX 1, FX 2 parts */
#define IS_KFX() (ui.page == PG_FX && ui.fx_focus >= BRK_FX_SLOTS)
static void page_say(void);
/* LOAF BREAKER (0.9.93, FLEXOR): REC MODE BLACK KEYS: REC as SEL, held (rm_hold) or locked (REC x2, rm_lock: pressed
 * again, free); a black key or a knob with it: its REC function (app.c recb_fn, reck_fn); REC alone nothing */
static uint8_t rm_hold, rm_lock, rm_combo, rm_free, rm_clicks;
static uint32_t rm_t, rm_click_t;
static uint32_t rec_mod(void) { return rec_bk() && (rm_hold || rm_lock); }
static const uint8_t OP_ORD[8] = {0u, 1u, 2u, 7u, 8u, 3u, 5u, 6u};   /* (ARP's tabs in order: REC BLK and REC ASN
                                          * after SEL BLK, shown in REC MODE BLACK KEYS only) */
static uint32_t op_n(void) { return rec_bk() ? 8u : 6u; }
static uint32_t op_at(uint32_t i) { return rec_bk() ? OP_ORD[i % 8u] : i % 6u + (i % 6u > 3u); }   /* (the i-th tab's page;
                                          * TAWA: no 4, HOME K4's: K4 is DRUM FLT) */
static void home_back(void)              /* (LOAF BREAKER, 0.9.2, FLEXOR: a page's button again, where SELECT and
                                          * ALGORITHM move in it: back to HOME, the main page) */
{
    ui.page = PG_HOME;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    page_say();
}
/* LOAF BREAKER (0.9.26, FLEXOR): SEL + ARP in the KICK LAB and on the drums: copy, then on another one paste (as SEL +
 * SEQ the pattern). The kick: all of it from its memory (sound, SYNTH, knobs, FX section, KICK LAB), the volume kept;
 * a drum: its sound and extras, onto another memory of the same drum */
static int8_t clip_kick = -1;
static int8_t clip_pv = -1, clip_ps;
static perc_voice_t clip_pvoice;
static uint8_t clip_px[PX_N];
static void kick_clip(void)
{
    char t[16] = "KICK ";
    uint32_t cur = set.kslot % KICK_MEMS;
    if (clip_kick < 0 || (uint32_t)clip_kick == cur) {
        clip_kick = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    kick_copy_from((uint32_t)clip_kick);
    int_text(clip_kick + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_kick = -1;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int8_t clip_drop = -1;            /* (0.9.58: SEL + ARP on SONG › DROPS: the drop copied, -1 none) */
static void drop_clip(void)
{
    char t[16] = "DROP ";
    uint32_t cur = drop_sel();
    if (clip_drop < 0 || (uint32_t)clip_drop == cur) {
        clip_drop = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    memcpy(steps.dm[cur], steps.dm[clip_drop % NDROPS], DM_N);   /* (the copied one's memory is its own: not selected) */
    dm_get(steps.dm[cur]);
    int_text(clip_drop + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_drop = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void perc_clip(void)
{
    uint32_t v = ui.pvoice % PERC_VOICES, s = *perc_slot(v) % PERC_MEMS;
    char t[20];
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[v]);
    text_cat(t, " ");
    if (clip_pv != (int8_t)v || (uint32_t)clip_ps == s) {   /* (nothing copied, the same, or another drum: copy) */
        clip_pv = (int8_t)v;
        clip_ps = (int8_t)s;
        clip_pvoice = *perc_voice(v);
        memcpy(clip_px, perc_x(v), PX_N);
        int_text((int32_t)s + 1, t + text_n(t));
        app_say("COPIED", t);
        return;
    }
    *perc_voice(v) = clip_pvoice;
    memcpy(perc_x(v), clip_px, PX_N);
    int_text(clip_ps + 1, t + text_n(t));
    text_cat(t, " > ");
    int_text((int32_t)s + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_pv = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t blk_draws;               /* (0.9.86: the page's strip drawn: the simulator's checks) */
static int sel_bt_page(void)             /* (0.9.26, FLEXOR: the pages where SEL + ALGORITHM is BREAK TIME) */
{
    return HOME_PG(ui.page) || ui.page == PG_MIX || (ui.page == PG_OVL && ui.opage) ||
           (ui.page == PG_TRACK && ui.tpage);
}
static void kfx_open(int on)             /* to KICK FX (on), or the FX page back on the chain */
{
    if (on && ui.fx_focus < BRK_FX_SLOTS) {
        ui.fx_main = ui.fx_focus;
        ui.fx_focus = (uint8_t)(BRK_FX_SLOTS + (ui.kfx_last % BRK_KFX_SLOTS));
        ui.fx_page = 0u;
    } else if (!on && ui.fx_focus >= BRK_FX_SLOTS) {
        ui.kfx_last = (uint8_t)(ui.fx_focus - BRK_FX_SLOTS);
        ui.fx_focus = (uint8_t)(ui.fx_main % BRK_FX_SLOTS);
        ui.fx_page = 0u;
    }
}
static uint32_t ed_live_t;              /* (LOAF BREAKER 0.9.43: the editor's LIVE view last asked: the scope kept on) */
static uint8_t lvl_fast;                /* LOAF BREAKER: LFO + K1-K4: the levels by 5 % a detent (the MIXER's own
                                          * page: 2 %) */
static float lvl_step(int32_t d) { (void)d; return lvl_fast ? 0.05f : 0.02f; }
static void knob_turn(int k, int32_t d)
{
    brk_fx_t *f = &set.fx;
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page back on ARP) */
        ovl_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {   /* LOAF BREAKER: ENV's TRACKS, PLAY, DROP, BUILD; GLO's RESET */
        track_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_knob_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_PERC) {
        perc_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_KEQ) {             /* LOAF BREAKER: HOME's KICK EQ */
        keq_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_MIX) {             /* LEVELS: break, kick, the drums; SENDS: FX, the drums' route (LOAF BREAKER 0.201) */
        char t[16];
        if (ui.mpage == 4u) {            /* FILTERS (0.9.97, FLEXOR): K1 the break filter's kind, K2 the drums', K3 RESO,
                                          * K4 KICK SWITCH (K2 and K4 SYSTEM › SCREEN FX's until 0.9.96) */
            if (k == EN_K1) {
                set2.bft = (uint8_t)clamp((int32_t)(set2.bft % BRK_DFTS) + (d > 0 ? 1 : -1), 0, BRK_DFTS - 1);
                app_say("SYNTH FILTER", set2.bft == BRK_DFT_SOFT ? "SOFT (6 DB)" : DFT_NAME[set2.bft]);
            } else if (k == EN_K2) {
                set.click_gone = (uint8_t)(0x60u | (uint32_t)clamp((int32_t)dft_kind() + (d > 0 ? 1 : -1), 0, BRK_DFTS - 1));
                app_say("DRUM FILTER", dft_kind() == BRK_DFT_SOFT ? "SOFT (6 DB)" : DFT_NAME[dft_kind()]);
            } else if (k == EN_K3) {
                set2.freso = (uint8_t)clamp((int32_t)set2.freso + d * 2, 0, 100);
                say_int("RESO", set2.freso, "%");
            } else {
                ksw_put((uint32_t)clamp((int32_t)ksw_mode() + (d > 0 ? 1 : -1), 0, KSW_N - 1));
                app_say("KICK SWITCH", ksw_mode() == KSW_SMART ? "SMART: FILTER SET DURING KIL STAYS"
                        : ksw_mode() == KSW_OFF ? "FILTER OFF AT KICKS BACK" : "FILTER ALWAYS KEPT");
            }
            set_dirty = 1u;
        } else if (ui.mpage == 3u) {     /* DYNAMICS: COMP's attack and release, DUCK's release, what it ducks */
            if (k == EN_K1 || k == EN_K2)
                selk_turn(2u, k == EN_K1 ? 2 : 3, d);
            else
                selk_turn(0u, k == EN_K3 ? 2 : 3, d);
        } else if (ui.mpage == 2u) {     /* MASTER: COMP, its RATIO, DUCK, MAX OUT */
            if (k == EN_K1 || k == EN_K2)
                selk_turn(2u, k - EN_K1, d);
            else if (k == EN_K3)
                selk_turn(0u, 0, d);
            else {
                set.max_out = (uint8_t)(clamp((int32_t)max_out_db() - (d > 0 ? 1 : -1), 0, 12) + 1);
                mix_value(2u, 3, t);
                app_say("MAX OUT", t);
            }
        } else if (ui.mpage) {           /* LOAF BREAKER: SENDS: K1 FX (the chain against the dry), K2 the drums' route
                                          * (SWING: PATTERN's GROOVE) */
            if (k == EN_K1) {
                f->wet = knob_f(f->wet, d, lvl_step(d), 0.0f, 1.0f);
                say_int("FX", (int32_t)(f->wet * 100.0f + 0.5f), "%");
            } else if (k == EN_K2) {
                set.drums_chain = d > 0 ? 0u : 1u;   /* right: around the chain, left: through it */
                app_say("DRUMS", set.drums_chain ? "THRU FX" : "AROUND FX");
            } else if (k == EN_K3)
                selk_turn(0u, 3, d);     /* (0.9.64, FLEXOR: DUCKS, BREAK / PERC / BOTH, as DYNAMICS' K4; nothing in
                                          * 0.9.51-0.9.63) */
            else
                roll_thru_turn(d);       /* (0.9.40, FLEXOR: K4 the three rolls' THRU, their K2 the break's filter) */
        } else if (k == EN_K1) {
            set.brk_level = (uint8_t)clamp((int32_t)set.brk_level + d * (int32_t)(lvl_step(d) * 100.0f + 0.5f), 0, 100);
            say_int("SYNTH", set.brk_level, "%");
        } else if (k == EN_K2) {
            set.kick.volume = knob_f(set.kick.volume, d, lvl_step(d), 0.0f, 1.0f);
            pct_text(set.kick.volume, t);
            app_say("KICK", t);
        } else if (k == EN_K3) {         /* PERC: the snare and the hat */
            set.perc.volume = knob_f(set.perc.volume, d, lvl_step(d), 0.0f, 1.0f);
            say_int("PERC", (int32_t)(set.perc.volume * 100.0f + 0.5f), "%");
        }
#if !LB_BIG
        else {                           /* (0.9.98, a player's ask: K4 SPEAKER, ON / USB OFF / OFF; the MELODY's fader
                                          * 0.200-0.208, the ARP's route 0.9.29-0.9.30, nothing since) */
            set2.spk = (uint8_t)clamp((int32_t)(set2.spk % SPK_MODES) + (d > 0 ? 1 : -1), 0, SPK_MODES - 1);
            app_say("SPEAKER", set2.spk == 1u ? "OFF ON USB" : set2.spk ? "OFF" : "ON");
            set_dirty = 1u;
            spk_poll();
        }
#endif
        ui.redraw |= RG_BLOCKS;
    } else if (ui.page == PG_HOME) {     /* TEUF: K1 ENERGY, K2 ACID (ui/teuf.c); K3 the filter on the bass and the
                                          * acid (the break's DJ filter, their channel), K4 the drums' */
        if (k == EN_K1 || k == EN_K2) {
            tf_home_turn(k - EN_K1, d);
            return;
        } else if (k == EN_K3)
            brk_flt_turn(d);             /* (LOAF BREAKER: a low-pass alone, pads.c) */
        else
            kick_flt_turn(d);            /* (LOAF BREAKER: SEQ's K2 the same) */
    } else if (ui.page == PG_HSET) {     /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        hset_turn(k - EN_K1, d);
        return;
    } else if (ui.page == PG_GEN) {      /* TEUF: MUTATION, BASS, KEY, KICK VAR (the break's generator's place) */
        tf_gen_turn(k - EN_K1, d);
        return;
    } else if (ui.page == PG_SYN) {      /* TAWA: SYNTH's part, its four */
        syn_turn(k - EN_K1, d);
        return;
    } else if (ui.page == PG_VO) {       /* TAWA: VOICE's, the chosen voice's four */
        vo_turn(k - EN_K1, d);
        return;
    } else {                             /* FX: the focused slot's three settings and its mix */
        fx_knob_turn(ui.fx_focus, k - EN_K1, d);
        return;
    }
    changed();
}

/* EDIT: the drum ui.einst's sound (the kick's page, or the snare's or the hat's) */
static void edit_open(void)
{
    ui.page = ui.einst ? PG_PERC : PG_KICK;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    if (ui.einst)
        ui.pvoice = (uint8_t)(ui.einst - 1u);
    page_say();
}

/* a break change (ALGORITHM): its name at once, the break itself at the next bar. Playing, break_poll waits for
 * the bar's last 16th, mutes the break (it runs on, the clock and the drums too), decodes the new one over pcm_a
 * once the fade is done, and the render swaps it in on the next step: the bar's first. Stopped: at once */
static void break_ask(uint32_t i);
/* a white key pressed with a split playing: its half latched, the loop rounding that bar alone from the next bar line;
 * SEL + a key, both halves again; a key pressed while one of the other half is held layers and keeps the latch */
static void break_ask(uint32_t i)
{
    if (i != set.brk)                    /* (0.9.71: another break, its own split or none: no half latched) */
        brk_half(-1);
    set.brk = (uint8_t)i;                /* turning on fast just moves the target */
    wk_follow();                         /* (0.9.71, FLEXOR: the white keys, the break's own) */
    brk_next = (int32_t)i;
    set_dirty = 1u;
    app_say(playing_now() ? "NEXT SYNTH" : "SYNTH", break_name(i));
    ui.redraw |= RG_HEAD;
}

/* GLOBAL's RESET ALL: every setting and pattern to the start, saved (the Bluetooth pairings stay: OBJ_BLE) */
static void reset_all(void)
{
    uint8_t ble_was_off = set.ble_off;
    settings_defaults();
    wk_fill();                           /* (0.9.71: every break's white keys as they start) */
    memset(kx2.sp, 0, sizeof kx2.sp);   /* (0.9.71: no split on any break) */
    memset(kx2.chaos, 0, sizeof kx2.chaos);   /* (0.9.75: CHAOS off) */
    kx2.ch_sw = CH_SW;                   /* (0.9.76: the CHS key's switch on) */
    kx2.ch_tag = CH_TAG;
    chaos_push();
    kx2.sp_tag = SP_TAG2;
    brk_half(-1);
    drops_init();                        /* (0.9.58: DROP 1-8 all as the defaults, DROP 1 selected) */
    mo_defaults();                       /* (0.9.85: no motion) */
    set2_defaults();                     /* (0.9.95: set2's, CHAOS+ too) */
    vo_scan();                           /* (TAWA: the voices stay, their settings the bank's) */
    klab_defaults();                     /* (LOAF BREAKER: the KICK LAB off on every kick) */
    kx2_defaults();                      /* (0.9.45: TOK and the TAIL GATE off on every kick) */
    selk_clear();                        /* (0.9.49: no SEL layer) */
    kx2.rsv[KB_RSV] = kx2.rsv[KB_RSV + 1u] = 0u;   /* (0.9.58: KILL BREAK as it starts) */
    kx2.rsv[RK_RSV] = kx2.rsv[RK_RSV + 1u] = 0u;   /* (0.9.58: REC records, its key's function KILL BREAK) */
    memset(&kx2.rsv[RL_RSV], 0, 16u);    /* (0.9.93: REC MODE CLASSIC, no REC layer) */
    kbrk_hold = 0u;
    kfx_all();                           /* (0.9.26: every kick's FX section as the defaults left it) */
    kmem_extras();                       /* (0.9.33: KICK 7 TERROR, KICK 8 SPINE, whole) */
    kx_all();                            /* (every kick's knobs as they start) */
    tf_kick_start();                     /* (TEUF: KICK 2 playing) */
    pat_defaults();
    if (ble_was_off)
        plat_ble_enable(1);              /* (Bluetooth MIDI on again, as at the start) */
    break_ask(set.brk);
    settings_apply();
    pat_apply();
    tf_defaults();                       /* (TEUF: the generator as it starts, the seed's music) */
    tf_gen(1);
    pat_next = -1;
    {                                    /* (LOAF BREAKER: the four groups of patterns empty, P1-16 in) */
        uint32_t g;
        park.on = 0u;                    /* (0.9.99: a parked group forgotten: cleared with the rest) */
        grp_unsaved = 0u;
        for (g = NGRP; g-- > 0u;) {
            set.pgrp = (uint8_t)g;
            (void)grp_save();
        }
    }
    (void)store_all();
    set_dirty = 0u;
    app_say("ALL CLEARED", "");
    ui.lobo_t = plat_ms() | 1u;          /* the lobotomy screen (app_frame) */
    draw_lobotomy();
}
static void break_poll(void)
{
    static uint32_t mark;
    static uint8_t muting;
    if (brk_next < 0)
        return;
    if (!muting) {
        brk_status_t st;
        brk_status(&st);
        if (st.playing && st.bar16 >= 0 && st.bar16 != 15)
            return;                      /* playing: not before the bar's last 16th */
        brk_mute(1);
        mark = brk_renders();
        muting = 1u;
        return;
    }
    if (brk_renders() - mark < 2u)       /* the fade out done */
        return;
    brk_swap_break(break_load((uint32_t)brk_next));
    brk_next = -1;
    muting = 0u;
    ui.redraw |= RG_ALL;
}

/* white keys held into a page where they don't play slices: let the engine's loops go */
static void slices_let_go(uint32_t keys)
{
    uint32_t i;
    if (!slices_page())
        return;
    for (i = 0; i < 16u; i++)
        if (keys >> WK[i] & 1u)
            brk_key((int)i, 0);
}

static uint32_t seq_t;                   /* LOAF BREAKER: SEQ pressed: when, and waiting (1, 3: and the next lane)
                                          * for its release */
static uint8_t seq_wait;
static uint32_t fxl_t;                   /* LOAF BREAKER: FX pressed: when (held 0.7 s: the FX fader) */
static uint32_t clr_t;                   /* LOAF BREAKER: SEQ held: the clear asked, waiting for SEQ again (3 s) */
static uint8_t clr_arm;
static uint32_t rec_t;                   /* LOAF BREAKER: REC pressed on SEQ: when, and waiting for its release */
static uint8_t rec_wait;
static void rec_toggle(void)
{
    ui.rec ^= 1u;
    rec_step = 0u;                       /* (stopped: step by step from step 1) */
    app_say("REC", ui.rec ? (playing_now() ? "ON" : "ON  STEP 1") : "OFF");
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

static int drum_hear_key(uint32_t i)    /* (white key i plays a drum to hear it: the KICK menu, the drums' pages, stopped) */
{
    return i < NDRUMS && (ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX() || ui.page == PG_PERC) && !playing_now();
}
static int bk_knobs_held(void)           /* (0.9.57, FLEXOR: a black key held whose effect has knobs: they win over
                                          * SEL + K1-K4, on the foot and on the knobs) */
{
    return ui.pad_focus >= 0 || ui.x2_focus || ui.kil_focus;
}
/* ------------------------------------------------ CONTROLLER (0.9.79, FLEXOR; app.c ctl_on says the protocol) --- */
#define CTL_KEEP 3000u                   /* ms without a word from the VST: the FM-1 again */
#define CTL_NKEY 27u                     /* the keys F3 .. G5 (REC's key is a button here) */
static struct {
    uint32_t seen, keys, btn, n, last;   /* the VST's last word; the keys and buttons sent; messages sent, the last one */
    uint32_t lit_b, mid_b, dim_b, lit_k, mid_k, dim_k;   /* the LEDs as the VST lights them */
    uint16_t msent;                      /* MASTER as sent (0xFFFF: not yet) */
    uint8_t drawn, dirty;
} ctl;
static void ctl_send(uint32_t st, uint32_t a, uint32_t v)
{
    uint32_t pkt = (st >> 4) | st << 8 | (a & 0x7Fu) << 16 | (v & 0x7Fu) << 24;
    plat_midi_send(pkt, TO_USB);
    ctl.n++;
    ctl.last = pkt >> 8;
}
static void ctl_enter(void)
{
    brk_status_t st;
    uint32_t i;
    brk_status(&st);
    if (st.playing)                      /* (stopped: the render will compute nothing) */
        brk_play(0);
    for (i = 0; i < 16u; i++)            /* nothing left held */
        brk_key((int)i, 0);
    for (i = 0; i < BRK_NPADS; i++)
        brk_pad((int)i, 0);
    memset(&ctl, 0, sizeof ctl);
    ctl.msent = 0xFFFFu;                 /* (MASTER sent at once) */
    ctl.seen = plat_ms();
    ctl.dirty = 1u;
    ui.home_hold = ui.fx_hold = ui.tap_pend = ui.env_hold = ui.lfo_hold = 0u;
    ctl_on = 1u;
}
static void ctl_leave(void)
{
    int k;
    ctl_on = 0u;
    ui.keys = plat_keys();               /* (what is held now does nothing until let go) */
    ui.btn = plat_buttons();
    ui.sel_raw = (uint8_t)(ui.btn >> B_SEL & 1u);
    for (k = 0; k < NE; k++)
        (void)plat_enc(k);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_redraw();
}
static void ctl_leds(void);
static void ctl_midi(uint32_t pkt)       /* (app_loop: all MIDI in while on; CC 127 on channel 16 while off) */
{
    uint32_t st = pkt >> 8 & 0xFFu, a = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu, bit, lv;
    if ((st & 0x0Fu) != 0x0Fu)           /* (another channel: nothing while on) */
        return;
    if (st == 0xBFu && a == 127u) {
        if (!v) {
            if (ctl_on)
                ctl_leave();
            return;
        }
        if (!ctl_on)
            ctl_enter();
        ctl.seen = plat_ms();
        ctl_send(0xBFu, 127u, 1u);       /* (here, and on) */
        return;
    }
    if (!ctl_on || (st != 0x9Fu && st != 0x8Fu))
        return;
    ctl.seen = plat_ms();
    lv = st == 0x8Fu ? 0u : v & 3u;
    if (a <= (uint32_t)NB) {             /* a button, or (NB) PLAY's green */
        bit = a == (uint32_t)NB ? LED_PLAY_GREEN : 1u << a;
        ctl.lit_b = lv == 3u ? ctl.lit_b | bit : ctl.lit_b & ~bit;
        ctl.mid_b = lv == 2u ? ctl.mid_b | bit : ctl.mid_b & ~bit;
        ctl.dim_b = lv == 1u ? ctl.dim_b | bit : ctl.dim_b & ~bit;
    } else if (a >= 16u && a < 16u + CTL_NKEY) {
        bit = 1u << (a - 16u);
        ctl.lit_k = lv == 3u ? ctl.lit_k | bit : ctl.lit_k & ~bit;
        ctl.mid_k = lv == 2u ? ctl.mid_k | bit : ctl.mid_k & ~bit;
        ctl.dim_k = lv == 1u ? ctl.dim_k | bit : ctl.dim_k & ~bit;
    } else
        return;
    ctl.dirty = 1u;
    ctl_leds();                          /* (0.9.80, FLEXOR: "la latence très minimale": lit as it comes, not at the
                                          * next frame) */
}
static void ctl_input(void)              /* (input(), each pass of the main loop: sent as soon as read) */
{
    uint32_t keys = plat_keys() & ((1u << CTL_NKEY) - 1u), btn = plat_buttons() & ((1u << NB) - 1u), d, i, m;
    int k;
    if (plat_ms() - ctl.seen > CTL_KEEP) {
        ctl_leave();
        return;
    }
    for (d = btn ^ ctl.btn, i = 0; d && i < (uint32_t)NB; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)   /* (the rest at the next pass) */
                return;
            ctl_send(btn >> i & 1u ? 0x9Fu : 0x8Fu, i, btn >> i & 1u ? 127u : 0u);
            ctl.btn ^= 1u << i;
        }
    for (d = keys ^ ctl.keys, i = 0; d && i < CTL_NKEY; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)
                return;
            ctl_send(keys >> i & 1u ? 0x9Fu : 0x8Fu, 16u + i, keys >> i & 1u ? 127u : 0u);
            ctl.keys ^= 1u << i;
        }
    if (plat_midi_out_room(TO_USB) < 2u * (uint32_t)NE + 2u)
        return;
    for (k = 0; k < NE; k++) {
        int32_t e = plat_enc(k);
        while (e) {
            int32_t s = e > 63 ? 63 : e < -63 ? -63 : e;
            ctl_send(0xBFu, 16u + (uint32_t)k, (uint32_t)(64 + s));
            e -= s;
        }
    }
    m = plat_master() >> 2;
    m = m > 1023u ? 1023u : m;
    if (ctl.msent == 0xFFFFu || m + 2u <= ctl.msent || m >= ctl.msent + 2u || (m != ctl.msent && (m == 0u || m == 1023u))) {
        ctl_send(0xBFu, 25u, m & 7u);
        ctl_send(0xBFu, 24u, m >> 3);
        ctl.msent = (uint16_t)m;
    }
}
static void ctl_leds(void)
{
    if (!ctl.dirty)
        return;
    ctl.dirty = 0u;
    plat_lights(ctl.lit_b, ctl.lit_k, ctl.dim_b, ctl.dim_k, ctl.dim_b | ctl.dim_k ? 2 : 0);
    plat_lights_mid(ctl.mid_b, ctl.mid_k);
}
static void ctl_draw(void)               /* (once: the screen stays still) */
{
    static const char *const L[] = {"THE VST PLAYS, THIS FM-1", "IS ITS KEYS, KNOBS,", "BUTTONS AND MASTER", "",
                                    "UNPLUG OR CLOSE THE VST", "TO COME BACK"};
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "CONTROLLER")) / 2, 62, &FONT_B, "CONTROLLER", C_HI);
        cv_rect(40, 92, 160, 2, C_HI);
        for (i = 0; i < 6u; i++)
            cv_text((240 - text_w(&FONT_XS, L[i])) / 2, 112 + 12 * (int32_t)i, &FONT_XS, L[i], i < 3u ? C_WHITE : C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

#if LB_BIG
static uint8_t lb_hw_sel;               /* (0.9.79: the VST's core: SELECT turned on the FM-1 itself, as its CONTROLLER:
                                          * lbcore's lb_turn_hw) */
#endif
static void enc_one(int k, int32_t d, uint32_t btn)   /* an encoder turned d (input's: SELECT, ALGORITHM, PRESETS a
                                          * detent at a time, 0.9.83) */
{
    ui.touched = 1u;
    if (btn & 1u << B_SEL)
        ui.tap_combo = 1u;           /* (SEL + a knob is no tap) */
    if (ui.fx_hold)
        ui.fx_turned = 1u;           /* (FX + a knob: not the next part) */
    if (!(btn & 1u << B_SEL))
        ui.help = 0u;                /* (a knob closes the card) */
    if (k == EN_SELECT && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + SELECT, on any page: the drums' filter
                                      * (DRUM FLT, HOME's K3; was the kick's memories, now PRESETS on the KICK menu) */
        kick_flt_turn(d);
        return;
    }
    if (k >= EN_K1 && k <= EN_K4 && btn & 1u << B_LFO) {   /* LOAF BREAKER: LFO + K1 the break's level, K2 the
                                      * kick's, K3 the drums', K4 (0.9.50, FLEXOR) the FX fader, on any page (the MIXER's LEVELS: the page
                                      * stays), 5 % a detent */
        uint8_t pg = ui.page, mp = ui.mpage;
        ui.page = PG_MIX;
        ui.mpage = k == EN_K4 ? 1u : 0u;   /* (0.9.50, FLEXOR: K4 the FX fader, SENDS' K1) */
        lvl_fast = 1u;
        knob_turn(k == EN_K4 ? EN_K1 : k, d);
        lvl_fast = 0u;
        ui.page = pg;
        ui.mpage = mp;
        ui.lfo_hold = 2u;
        ui.redraw |= RG_FOOT | RG_BLOCKS | RG_HEAD;
        return;
    }
    if (k == EN_K1 && ui.page == PG_SEQ && btn & 1u << B_SEQ) {   /* LOAF BREAKER: SEQ held + K1: the lane a
                                      * step later or earlier, round */
        seq_rotate(d);
        seq_wait = 0u;
        clr_arm = 0u;
        return;
    }
    if (k >= EN_K1 && k <= EN_K4 && rec_mod() && !(btn & 1u << B_SEL) && !bk_knobs_held()) {
        rm_combo = 1u;                   /* (0.9.93: REC + K1-K4, REC held or locked: its REC function; none, the knob
                                          * as without REC) */
        if (reck_fn((uint32_t)(k - EN_K1))) {
            selk_turn(reck_fn((uint32_t)(k - EN_K1)) - 1u, 0, d);
            ui.redraw |= RG_FOOT;
            return;
        }
    }
    if (k >= EN_K1 && k <= EN_K4 && btn & 1u << B_SEL && !bk_knobs_held()) {   /* LOAF BREAKER: SEL + K1 DUCK, K2 TERROR 2, K3 COMP
                                      * (was LIMIT), K4 TERROR, on any page: its amount (its settings: ENV's KNOB) */
        selk_turn(selk_fn((uint32_t)(k - EN_K1)), 0, d);
        mo_rec((uint32_t)(k - EN_K1));   /* (0.9.85: MOTION's REC on, playing: written into the pattern's motion) */
        ui.redraw |= RG_FOOT;        /* (the foot shows them: SEL held or locked) */
        return;
    }
    if (k == EN_SELECT && !set.novice && (ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX())) {
        kick_sect_turn(d);           /* LOAF BREAKER (0.264, FLEXOR): EXPERT's KICK menu, SELECT the tabs at the top
                                      * (its sections), ALGORITHM those at the bottom (its parts); the drums: SEL +
                                      * EDIT */
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && (ui.page == PG_KICK || ui.page == PG_PERC) &&
        (set.novice || (ui.page == PG_KICK && !ui.kclassic) || (ui.page == PG_PERC && ui.pbig))) {   /* (BEGINNER:
                                      * either view, 0.230) */
        if (!set.novice && ui.page == PG_PERC)   /* (0.264, FLEXOR: EXPERT's drums, SELECT their tabs at the top,
                                      * SNARE, HAT, CLAP round; the KICK: SEL + EDIT) */
            ui.einst = (uint8_t)(1u + (ui.einst + (d > 0 ? 0u : 1u)) % (NDRUMS - 1u));
        else
        ui.einst = (uint8_t)((ui.einst + (d > 0 ? 1u : NDRUMS - 1u)) % NDRUMS);   /* LOAF BREAKER: the big view:
                                      * SELECT goes from drum to drum (the KICK, SNARE, HAT, CLAP), each in
                                      * it (not the tempo here) */
        if (ui.einst) {
            ui.pbig = (uint8_t)!ui.kclassic;   /* (0.231: the view the kick has) */
            edit_open();
        } else
            kick_open();
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && ui.page == PG_FX && !IS_KFX()) {   /* LOAF BREAKER (0.9.2, FLEXOR): EFFECTS, SELECT the
                                      * slots (the tabs at the top), ALGORITHM their parts (MAIN, MORE, MOD) */
        fx_algo(d, 0u);
        return;
    }
    if (k == EN_SELECT && ui.page == PG_TRACK) {   /* (0.9.2, FLEXOR: SONG, SELECT its tabs; the tempo: HOME) */
        track_tab_turn(d);
        return;
    }
    if (k == EN_SELECT && ui.page == PG_SEQ) {   /* (0.9.31, FLEXOR: PATTERN, SELECT its views: FULL, DRUMS,
                                      * SETTINGS; ALGORITHM the lanes) */
        seq_view_turn(d);
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && ui.page == PG_GLOBAL && ui.gpage == GP_FILL) {   /* (SETTINGS: on round to FULL, back to
                                      * DRUMS) */
        ui.page = PG_SEQ;
        seq_view_set(d > 0 ? 0u : 1u);
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && ui.page == PG_MIX) {   /* (0.9.2, FLEXOR: MIX, SELECT its tabs: LEVELS, SENDS, MASTER,
                                      * DYNAMICS; BEGINNER the first two) */
        uint32_t n = set.novice ? 2u : 5u;   /* (0.9.97: FILTERS, the fifth) */
        ui.mpage = (uint8_t)((ui.mpage % n + (d > 0 ? 1u : n - 1u)) % n);
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
    if (k == EN_SELECT && ((ui.page == PG_GLOBAL && ui.gpage != GP_FILL) ||
                           ui.page == PG_HSET)) {   /* (0.9.2,
                                      * FLEXOR: SYSTEM, SELECT its parts: MIDI, SETUP, EFFECTS, FX SET, RESET) */
        global_part(glo_next(d));
        return;
    }
    if (k == EN_SELECT && ui.page == PG_OVL && !set.novice) {   /* (0.9.2, FLEXOR: OVERLAY, SELECT its tabs) */
        uint32_t n = op_n(), o;
        for (o = 0; o < n && op_at(o) != ui.opage; o++)
            ;
        ui.opage = (uint8_t)op_at((o + (d > 0 ? 1u : n - 1u)) % n);   /* (0.9.93: REC BLK and REC ASN after SEL BLK, REC MODE
                                          * BLACK KEYS only) */   /* (0.9.86: M SET, the seventh) */   /* (0.9.85: ASSIGN, then MOTION; 0.9.86 HOME K4 between) */   /* (0.9.52, FLEXOR: both ways; 0.9.71 SEL WHITE
                                      * and KITS gone: ARP, BLACK, SEL BLACK) */
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
#if LB_BIG
    if (k == EN_SELECT && lb_hw_sel)   /* (0.9.79, FLEXOR: "SELECT change le tempo en mode contrôleur": the FM-1's
                                      * own SELECT, the VST played from it: as on the FM-1, the tempo; let go by input's
                                      * loop once all its detents are in, 0.9.83) */
        ;
    else {
    if (k == EN_SELECT && HOME_PG(ui.page)) {   /* (the VST, 24 Nov 2026, FLEXOR: "certaines commandes ... montent
                                      * le BPM": its tabs and arrows turn SELECT; HOME's tabs then, never the tempo,
                                      * which has its own control in the VST's header: lb_tempo) */
        ui.page = home_next(ui.page);   /* (TAWA: and SYNTH; TEUF: PERFORM and GENERATOR; SPLIT, CHAOS, the
                                          * break's, gone) */
        ui.chpg = 0u;
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
    if (k == EN_SELECT)              /* (anywhere else: nothing; the tempo is the header's) */
        return;
    }
#endif
    if (k == EN_SELECT && ext_active()) {
        app_say("TEMPO", "EXT CLOCK");   /* the outside clock has the tempo */
    } else if (k == EN_SELECT) {     /* tempo: 1 BPM a detent (SEL held: the kick, above) */
        set.tempo_x10 = (uint16_t)clamp((int32_t)set.tempo_x10 + d * 10, 400, 3000);
        changed();
        {
            char t[16];
            tenths_text(set.tempo_x10, t);
            app_say("BPM", t);
        }
    } else if (k == EN_ALGO) {       /* what the page edits; on HOME, ARP, MIXER (and SEL held: anywhere) the break */
        if (ui.page == PG_FX && btn & 1u << B_FX)
            fx_algo(d, 1u);          /* FX held: the slot moves along the chain */
        else if (btn & 1u << B_SEL && HOME_PG(ui.page))
            tf_asnd_turn(d);         /* (TEUF: SEL + ALGORITHM on HOME, the acid's sound) */
        else if (btn & 1u << B_SEL && sel_bt_page())
            hset_turn(3, d);         /* (0.9.26, FLEXOR: where ALGORITHM alone is the break, SEL + ALGORITHM
                                      * BREAK TIME, right HALF, left NORMAL) */
        else if (ui.page == PG_OVL && !ui.opage)
            ovl_step(d);             /* (0.9.52, FLEXOR: ARP, ALGORITHM the 16 effects in order; SEL + ALGORITHM
                                      * the break there) */
        else if (ui.page == PG_OVL && ui.opage == 6u)
            ;                        /* (0.9.86: M SET, nothing) */
        else if (ui.page == PG_OVL && ui.opage == 5u)
            mo_turn(2, d);
        else if (ui.page == PG_OVL && (ui.opage == 3u || ui.opage == 8u)) {
            as_rec = ui.opage == 8u;     /* (0.9.93: REC ASN alike) */
            as_fam_turn(d);
        }          /* (0.9.86: ASSIGN, ALGORITHM the knob touched last a family on) */           /* (0.9.85: MOTION, ALGORITHM the lane, as K3) */
        else if (ui.page == PG_OVL && ui.opage >= 1u)
            bk_turn(1, d);           /* (0.9.26, FLEXOR: ARP › BLACK KEYS, ALGORITHM the key, as K2) */
        else if (ui.page == PG_TRACK && ui.tpage == 0u)
            track_turn(-1, d);       /* LOAF BREAKER: ENV's TRACKS: the item (the break: SEL + ALGORITHM; K1 the
                                      * item's kick) */
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_FILL) {   /* PATTERN's GROOVE: back to SEQ's lanes (left:
                                      * the last) */
            ui.page = PG_SEQ;
            ui.seq_manual = 1u;
            ui.seq_lane = (uint8_t)(d > 0 ? SL_BREAK1 : seq_last_lane());
            ui.seq_brk = 0u;
            if (!lane_ok(ui.seq_lane))
                seq_lane_step(1);
            page_say();
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_GLOBAL || ui.page == PG_HSET)   /* GLOBAL: its part (LOAF BREAKER: SYSTEM's;
                                      * 0.9.56 its SETTINGS) */
            global_part(glo_next(d));
        else if (ui.page == PG_KICK) {    /* LOAF BREAKER: the KICK menu: the next part of its section */
            kick_sect_step(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_SEQ) {   /* SEQ: the lane its keys edit */
            ui.seq_manual = 1u;      /* (LOAF BREAKER: picked: not following the bar playing, until stopped) */
            seq_lane_step(d);        /* (0.9.31, FLEXOR: every lane, top to bottom, round) */
            page_say();
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_KEQ) {   /* (the KICK menu's EQ: MORE's next part; FX1, FX2: their own parts, as the
                                      * FX page's, below; 0.9.29, FLEXOR) */
            kick_sect_step(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_PERC) {   /* the snare or the hat: SOUND or SHAPE (LOAF BREAKER: MORE; BEGINNER:
                                      * its one page) */
            ui.ppage = (uint8_t)((ui.ppage + (d > 0 ? 1u : 2u)) % 3u);
            page_say();
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_FX)
            fx_part_turn(d);         /* (0.9.2: the slot's parts; SELECT the slots) */
        else if (ui.page == PG_GEN)
            tf_bsnd_turn(d);         /* (TEUF: GENERATOR's ALGORITHM, the bass's sound) */
        else if (ui.page == PG_SYN) {
            syn_tab_turn(d);         /* (TAWA: SYNTH's ALGORITHM, its parts) */
            page_say();
        }
        else if (HOME_PG(ui.page))
            tf_style_turn(d);        /* (TEUF: HOME's ALGORITHM, the bass's groove) */
    } else if (k == EN_PRESET && (ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX())) {
        if (IS_KFX() && !(btn & 1u << B_SEL))   /* (0.9.29, FLEXOR: FX1, FX2, PRESETS the effects alone; SEL +
                                      * PRESETS the kick there) */
            fx_type_turn(d);
        else if (IS_KFX() || (ui.page == PG_KEQ && btn & 1u << B_SEL))
            tf_kick_turn(d);
        else if (ui.page == PG_KEQ)
            ;                        /* (0.9.29, FLEXOR: EQ B, EQ S, PRESETS nothing, SEL + PRESETS the kick) */
        else if (ui.page == PG_KICK && (ui.kpage == KP_KNOBS || ui.kpage == KP_STYLE || ui.kpage == KP_KSET)) {
            if (btn & 1u << B_SEL)   /* (0.9.66, FLEXOR: "dans KNOBS, PRESETS sert à défiler les presets de knobs":
                                      * KNOBS and ASSIGN, PRESETS the knobs' styles and PRESET 1-4, K1-K4 SET that
                                      * knob's function; SEL + PRESETS the kick there, as FX1 and FX2) */
                tf_kick_turn(d);
            else if (ui.kpage == KP_KSET)
                selk_assign_k(ui.kks, d);
            else
                kstyle_turn(d);
        } else if (!(btn & 1u << B_SEL))   /* (LOAF BREAKER, 0.9.26, FLEXOR: in the KICK menu, PRESETS the kick on every
                                      * other page) */
            tf_kick_turn(d);
        else
            pattern_pick(d);
        ui.redraw |= RG_FOOT;
    } else if (k == EN_PRESET && btn & 1u << B_SEL &&
               (HOME_PG(ui.page) || ui.page == PG_HSET || ui.page == PG_SEQ || ui.page == PG_MIX ||
                ui.page == PG_OVL || (ui.page == PG_GLOBAL && ui.gpage != 2u && ui.gpage != 3u))) {
        tf_kick_turn(d);            /* (LOAF BREAKER, 0.9.26, FLEXOR: on HOME, SEL + PRESETS the kick, KICK 1-20;
                                      * PRESETS alone the pattern) */
        ui.redraw |= RG_FOOT;
    } else if (k == EN_PRESET && btn & 1u << B_SEL)
        pattern_pick(d);             /* SEL held: the pattern, on any page (HOME: the kick, above) */
    else if (k == EN_PRESET && ui.page == PG_FX)
        fx_type_turn(d);   /* the focused slot's effect (LOAF
                                      * BREAKER: BEGINNER, a whole scene) */
    else if (k == EN_PRESET && ui.page == PG_OVL && ui.opage == 3u) {
        kstyle_turn(d);              /* (0.9.85: ARP › ASSIGN, PRESETS the styles and PRESET 1-4, as KICK › MORE › ASSIGN) */
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    else if (k == EN_PRESET && ui.page == PG_PERC)   /* LOAF BREAKER: the snare's, hat's or clap's memories */
        perc_mem_turn(ui.pvoice, d);
    else if (k == EN_PRESET && ui.page == PG_KICK) {   /* LOAF BREAKER: the kick memories; on KNOBS' K1 SET ..
                                      * K4 SET: that knob's function (as ENV KNOB's PRESETS) */
        if (ui.kpage == KP_KSET)
            selk_assign_k(ui.kks, d);
        else if (ui.kpage == KP_STYLE)
            kstyle_turn(d);          /* (KNOBS' STYLE: a style, the four knobs at once) */
        else
            tf_kick_turn(d);
    } else if (k == EN_PRESET && ui.page == PG_TRACK && ui.tpage == 2u) {   /* LOAF BREAKER: DROP's
                                      * BUILD KICK (BEGINNER too, 0.9.22) */
        char t[12];
        set.drop_kick = (uint8_t)clamp((int32_t)set.drop_kick + (d > 0 ? 1 : -1), 0, (int32_t)KICK_MEMS);
        t[0] = 0;
        drop_kick_text(t);
        set_dirty = 1u;
        app_say("BUILD KICK", t);
        ui.redraw |= RG_BLOCKS;
    } else if (k == EN_PRESET && ui.page == PG_TRACK && ui.tpage < 2u)
        track_pick(d);               /* LOAF BREAKER: ENV: the track */
    else if (k == EN_PRESET && ui.page == PG_TRACK && ui.tpage == 4u) {   /* LOAF BREAKER TEST:
                                      * BUILD's TEMPO RISE */
        char t[8];
        set.drop_accel = (uint8_t)clamp((int32_t)set.drop_accel + (d > 0 ? 2 : -2), 0, 30);
        changed();
        t[0] = 0;
        if (!set.drop_accel)
            text_cat(t, "OFF");
        else {
            t[0] = '+';
            int_text(set.drop_accel, t + 1);
            text_cat(t, "%");
        }
        app_say("TEMPO RISE", t);
        ui.redraw |= RG_BLOCKS;
    }
    else if (k == EN_PRESET && ui.page == PG_HSET)
        strip_turn(d);               /* (0.9.70, FLEXOR: SYSTEM › DISPLAY, the strip's style) */
    else if (k == EN_PRESET && ui.page == PG_GLOBAL && ui.gpage == 2u)
        global_turn(0, d);           /* (SETUP: PRESETS the skin, as K1; 0.9.70 SEL WHITE's, gone in 0.9.71) */
    else if (k == EN_PRESET && ui.page == PG_GLOBAL && ui.gpage == 0u && !ui.rst_ask)
        notes_in_turn(d);            /* (0.9.64, FLEXOR: SYSTEM › MIDI, NOTES IN) */           /* (SETUP: PRESETS the skin, as K1; 0.9.26, FLEXOR: WAVE ZOOM before) */
    else if (k == EN_PRESET)
        pattern_pick(d);             /* elsewhere: the pattern */
    else if (ui.x2_focus && k == EN_K1) {   /* (0.9.48: X2 held, K1: its LATCH, right on, left off; 0.9.55 X4, TRI) */
        uint8_t lb = (uint8_t)(8u << ((ui.x2_focus - 1u) % 3u));
        set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off & ~lb : set.half_mt_off | lb);
        if (d > 0)
            kick_x2 = (uint8_t)(kick_x2 | 1u << ((ui.x2_focus - 1u) % 3u));
        set_dirty = 1u;
        app_say(ui.x2_focus == 1u ? "X2 LATCH" : ui.x2_focus == 2u ? "X4 LATCH" : "TRI LATCH", d > 0 ? "ON" : "OFF");
        ui.redraw |= RG_FOOT;
    } else if (ui.kil_focus && k == EN_K1) {   /* LOAF BREAKER: KIL held, K1: its LATCH, right on (held now: it
                                      * stays quiet), left off */
        set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off | 4u : set.half_mt_off & ~4u);
        if (d > 0)
            kick_hold = 1u;
        set_dirty = 1u;
        app_say("KIL LATCH", d > 0 ? "ON" : "OFF");
        ui.redraw |= RG_FOOT;
    } else if (ui.kil_focus && k == EN_K2) {   /* (0.9.85: KIL held, K2: what it quiets, KICKS / DRUMS / ALL) */
        kil_what_turn(d);
    } else if (ui.pad_focus >= 0)    /* a pad held: K1-K4 tune it (LOAF BREAKER, 0.232: BEGINNER too) */
        pad_knob_turn(ui.pad_focus, k - EN_K1, d);
    else
        knob_turn(k, d);
}
static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms(), i, sel_now = btn >> B_SEL & 1u;
    uint32_t raw;                        /* (0.9.50: the keys as pressed; keys without SEL WHITE's held) */
    uint32_t kdn, kup, bdn;
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the keys go to the VST) */
        ctl_input();
        return;
    }
    if (ui.sel_lock) {                   /* LOAF BREAKER: SEL locked (SEL x2): it counts as held, lit, until
                                          * pressed again (that press no click) */
        if (sel_now && !ui.sel_raw) {
            ui.sel_lock = 0u;
            ui.tap_pend = 0u;            /* (LOAF BREAKER, 0.258: locking looked like a press: freed, no click, no
                                          * card) */
            app_say("SEL", "FREE");
        } else
            btn |= 1u << B_SEL;
    }
    {                                    /* (0.9.58, FLEXOR: REC as a black key: its bit among the keys, no REC press;
                                          * 0.9.70, FLEXOR: when it has a function on BLACK, or a SEL function and SEL is
                                          * held or locked as it goes down, or on ARP's BLACK tabs to pick it; else it
                                          * records; decided as it goes down, kept until it is let go) */
        static uint8_t rk_held, rk_key, rk_mod;
        if (btn >> B_REC & 1u) {
            if (!rk_held) {
                rk_held = 1u;
                rk_key = 0u;             /* (0.9.93, FLEXOR: no REC key among the black keys any more) */
                rk_mod = (uint8_t)(!rk_key && rec_bk() && !sel_now);   /* (0.9.94: SEL locked, not held: REC still as
                                          * SEL, so REC x2 there locks REC and frees SEL) */   /* (0.9.93: REC MODE BLACK KEYS, REC
                                          * as SEL; SEL + REC as ever: the clear, an effect back to its start) */
                if (rk_mod && rm_lock) {
                    rm_lock = 0u;
                    rm_free = 1u;        /* (that press frees it, no click) */
                    app_say("REC", "FREE");
                } else if (rk_mod) {
                    rm_free = rm_combo = 0u;
                    rm_t = now;
                    if (ui.sel_lock) {   /* (0.9.94, FLEXOR: "les deux ne peuvent pas se croiser": REC pressed frees
                                          * a locked SEL, and is REC from there) */
                        ui.sel_lock = 0u;
                        ui.tap_pend = 0u;
                        btn &= ~(1u << B_SEL);
                        app_say("SEL", "FREE");
                    }
                }
                rm_hold = rk_mod;
            }
            if (rk_key) {
                keys |= REC_KEY;
                btn &= ~(1u << B_REC);
            } else if (rk_mod)
                btn &= ~(1u << B_REC);   /* (it records no more: REC alone nothing, FLEXOR) */
        } else {
            if (rk_mod && !rm_free && !rm_combo && now - rm_t < 400u) {   /* (up alone, a click: two within 400 ms,
                                          * locked) */
                rm_clicks = (uint8_t)(now - rm_click_t < 400u && rm_clicks ? rm_clicks + 1u : 1u);
                rm_click_t = now;
                if (rm_clicks >= 2u) {
                    rm_clicks = 0u;
                    rm_lock = 1u;
                    ui.sel_lock = 0u;    /* (0.9.94: SEL freed, one locked at a time) */
                    app_say("REC", "LOCKED: PRESS TO FREE");
                }
            }
            rk_held = rk_key = rk_mod = rm_hold = 0u;
        }
        if (!rec_bk())
            rm_lock = 0u;
        else if (sel_now && !ui.sel_raw && (rm_lock || rm_hold)) {   /* (0.9.94, FLEXOR: SEL pressed frees REC,
                                          * locked or held: SEL from there; REC still held does nothing, no click) */
            rm_lock = rm_hold = 0u;
            rm_free = 1u;
            app_say("REC", "FREE");
        }
    }
    if (sel_now && !ui.sel_raw)
        ui.sel_t = now;                  /* (LOAF BREAKER: SEL down: held a moment, the foot shows its knobs) */
    ui.sel_raw = (uint8_t)sel_now;
    kdn = keys & ~ui.keys;
    kup = ui.keys & ~keys;
    bdn = btn & ~ui.btn;
    int k;
    if (keys != ui.keys || btn != ui.btn)
        ui.touched = 1u;                 /* (read here too between frames: app_input_only) */
    if (ui.lobo_t) {                     /* RESET ALL's screen up: a press only ends it (app_frame) */
        for (i = 0; i < 16u; i++)        /* (but what is let go is let go: no key loop or pad left on) */
            if (kup >> WK[i] & 1u)
                brk_key((int)i, 0);
        for (i = 0; i < BRK_NPADS; i++)
            if ((kup & PAD_BIT(i)))
                brk_pad((int)i, 0);
        if (tg.held)
            tf_keys_let_go();            /* (TEUF: no tweak left held) */
        vo_keys = vo_down = vo_roll = 0u;   /* (TAWA: nor a voice) */
        for (k = 0; k < NE; k++)
            if (plat_enc(k))
                ui.touched = 1u;
        ui.home_hold = ui.fx_hold = ui.tap_pend = ui.env_hold = ui.lfo_hold = 0u;
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    raw = keys;
    for (i = 0; i < 16u; i++)            /* (0.9.56, FLEXOR: SEL + a white key: the key as without SEL, and SEL let go
                                          * after it no click, no card; SEL WHITE's shortcuts gone in 0.9.71, FLEXOR) */
        if (kdn & 1u << WK[i] && btn & 1u << B_SEL && !drum_hear_key(i))
            ui.tap_combo = 1u;
    ovl_keys(keys, kdn);                 /* the OVERLAY page's white keys (and the latched ones, any page) */
    for (i = 0; i < 16u; i++) {          /* white keys: slices, or a page's own */
        if (i < TV_N && vo_keys >> i & 1u) {   /* (TAWA: a voice's key let go, whatever the page now) */
            if (kup >> WK[i] & 1u) {
                vo_keys &= (uint8_t)~(1u << i);
                vo_key(i, 0);
            }
            continue;
        }
        if (kup >> WK[i] & 1u && (tg.held >> i & 1u || ui.page == PG_GEN))
            tf_key(i, 0);                /* (TEUF: a tweak held let go, whatever the page now; GENERATOR's saved
                                          * tracks on the key let go) */
        if (ui.page == PG_OVL)
            continue;
        if (i < TV_N && kdn >> WK[i] & 1u && (ui.page == PG_VO || (btn >> B_SEL & 1u && vo_has >> i & 1u))) {
            vo_keys |= (uint8_t)(1u << i);   /* (TAWA: VOICE's keys 1-8, SEL + 1-8 on the other pages: the voices) */
            vo_key(i, 1);
            continue;
        }
        if (drum_hear_key(i)) {          /* LOAF BREAKER: the KICK menu (big or classic, its EQ and FX parts too) and the
                                          * drums' pages (big or classic), stopped: keys 1-5 play the KICK, SNARE, HAT,
                                          * CLAP once each (to hear them); playing, they play slices as ever */
            if (kdn >> WK[i] & 1u) {
                midi_drum(i);
                if (!(ui.page == PG_KICK && ui.kclassic))   /* (where no card lights: its name on the strip) */
                    app_say("PLAY", DRUM_NAME[i]);
                ui.aud_t = now;
                ui.aud_d = (uint8_t)i;
                ui.redraw |= RG_BLOCKS;
            }
            continue;
        }
        if (ui.page == PG_GLOBAL && !ui.gpage) {   /* (0.9.81, FLEXOR: SYSTEM › MIDI: any white key a tap) */
            if (kdn >> WK[i] & 1u)
                tap_tempo();
            continue;
        }
        if (ui.page == PG_GLOBAL && ui.gpage == 3u) {   /* LOAF BREAKER: GLO EFFECTS: keys 1-8 each an effect on or off */
            if (i < SFX_N - 1u && kdn >> WK[i] & 1u)
                sfx_toggle(i + 1u, -1);
            continue;
        }
        if (ui.page == PG_SEQ && !SEQ_BRK && LB_SEQ_KEYS) {   /* the SEQ page: a break step to edit, or a drum lane's steps (LOAF
                                          * BREAKER, 0.234: on its BREAK entry, the slices) */
            if (btn & 1u << B_SEQ) {     /* LOAF BREAKER: SEQ held + white key 1..4: the bar shown copied there */
                if (kdn >> WK[i] & 1u) {
                    if (i < 4u)
                        seq_copy_bar(i);
                    seq_wait = 0u;       /* (no next lane at SEQ's release, no CLEAR armed) */
                    clr_arm = 0u;
                }
                continue;
            }
            if (ui.rec && sl_notes(ui.seq_lane) && playing_now()) {   /* LOAF BREAKER: REC, playing, a drum lane:
                                          * any white key plays its drum and writes it at the nearest 16th */
                if (kdn >> WK[i] & 1u)
                    midi_drum(sl_drum(ui.seq_lane));
                continue;
            }
            if (sl_notes(ui.seq_lane)) { /* LOAF BREAKER: a drum lane's key acts as it comes up, unless a knob
                                          * turned meanwhile (then that step's own: NOTE, HITS, CHANCE, NUDGE; the foot
                                          * names them while it is held) */
                if (kdn >> WK[i] & 1u) {
                    ui.note_key = (uint8_t)(i + 1u);
                    ui.note_turned = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kup >> WK[i] & 1u && ui.note_key == i + 1u) {
                    if (!ui.note_turned)
                        seq_key(i);
                    ui.note_key = 0u;
                    ui.redraw |= RG_FOOT;
                }
                continue;
            }
            if (kdn >> WK[i] & 1u)
                seq_key(i);
            continue;
        }
        if (kdn >> WK[i] & 1u)           /* TEUF: the one-button tweaks (ui/teuf.c), the slices' place */
            tf_key(i, 1);
    }
    if (ui.page == PG_OVL && ((ui.opage >= 1u && ui.opage <= 2u) || ui.opage == 7u)) {   /* (0.9.93: REC BLK too) LOAF BREAKER: ARP › BLACK KEYS (0.9.49: and SEL KEYS): a black key
                                          * picks itself (what was held lets go as ever; nothing new starts) */
        for (i = 0; i < 11u; i++)
            if (kdn >> BK[i] & 1u)
                bk_pick(i);
        if (kdn & REC_KEY)               /* (0.9.58: the REC key, the last) */
            bk_pick(11u);
        for (i = 0; i < 11u; i++)
            kdn &= ~(1u << BK[i]);
        kdn &= ~REC_KEY;
    }
    for (i = 0; i < 11u; i++)            /* (0.9.49, FLEXOR: a black key pressed with SEL held or locked: its SEL KEYS
                                          * function until it is let go, when it has one) */
        if (kdn >> BK[i] & 1u) {
            if (btn & 1u << B_SEL)
                ui.tap_combo = 1u;       /* (no SEL click; 0.9.56, FLEXOR: nothing assigned, the key as without SEL) */
            if (btn & 1u << B_SEL && selb_fn(i))
                bk_sel_dn |= (uint16_t)(1u << i);
            else
                bk_sel_dn &= (uint16_t)~(1u << i);
            if (rec_mod())               /* (0.9.93: REC held or locked: its REC function, when it has one) */
                rm_combo = 1u;
            if (rec_mod() && !(bk_sel_dn >> i & 1u) && recb_fn(i))
                bk_rec_dn |= (uint16_t)(1u << i);
            else
                bk_rec_dn &= (uint16_t)~(1u << i);
        }
    if (kdn & REC_KEY) {                 /* (0.9.70, FLEXOR: the REC key's SEL function, as the black keys') */
        if (btn & 1u << B_SEL)
            ui.tap_combo = 1u;
        if (btn & 1u << B_SEL && selb_fn(11u))
            bk_sel_dn |= (uint16_t)(1u << 11);
        else
            bk_sel_dn &= (uint16_t)~(1u << 11);
    }
    for (i = 0; i < BRK_NPADS; i++) {    /* black keys: the pads, held; the last one pressed has the screen (LOAF
                                          * BREAKER: on the keys the layout gives them, app.c bk_fn) */
        if (i <= PAD_ROLL32) {           /* LOAF BREAKER: the rolls, through their THRU (the break, the kick, both) */
            if ((kdn & PAD_BIT(i)) && ui.page == PG_VO && vo_has >> vo_sel & 1u) {   /* (TAWA: VOICE's: its chosen voice
                                          * again and again, app.c vo_repeat; the kick, the knobs left as they are) */
                vo_rv = vo_sel;
                vo_roll = (uint8_t)(i + 1u);
                app_say("REPEAT", BRK_ROLL_DIV_NAME[set.pads.roll_div[i] % BRK_ROLL_DIVS]);
                foot_dirty = 1u;
                continue;
            }
            if (vo_roll == i + 1u && !(keys & PAD_BIT(i))) {
                vo_roll = 0u;
                foot_dirty = 1u;
            }
            if ((kdn & PAD_BIT(i))) {
                roll_key(i, 1, 0);       /* (0.9.56, FLEXOR: SEL + a roll with nothing assigned: the roll as without SEL;
                                          * the kick alone with SEL until 0.9.55) */
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
            }
            if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)))
                roll_key(i, 0, 0);
            continue;
        }
        if (lat_bit(i) >= 0 && bk_lat() >> lat_bit(i) & 1u) {   /* (0.9.26, FLEXOR: REVERSE, FREEZE, GATE, RANDOM's
                                          * K4 LATCH: a press on, a press off) */
            if ((kdn & PAD_BIT(i))) {
                pad_latched ^= (uint16_t)(1u << i);
                brk_pad((int)i, pad_latched >> i & 1u);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say(PAD_TITLE[i], pad_latched >> i & 1u ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (pad_latched >> i & 1u && !(keys & PAD_BIT(i))) {   /* (its LATCH turned off, let go: off) */
            pad_latched &= (uint16_t)~(1u << i);
            brk_pad((int)i, 0);
            continue;
        }
        if (i == PAD_HALF && set.half_mt_off & 2u) {   /* LOAF BREAKER: HALF SPEED's LATCH: a press on, a press
                                          * off (its knobs while held, as ever) */
            if ((kdn & PAD_BIT(i))) {
                half_lat ^= 1u;
                brk_pad((int)i, half_lat);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say("HALF SPEED", half_lat ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (i == PAD_HALF && half_lat && !((keys & PAD_BIT(i)))) {   /* (LATCH turned off, let go: off) */
            half_lat = 0u;
            brk_pad((int)i, 0);
            continue;
        }
        if ((kdn & PAD_BIT(i))) {
            brk_pad((int)i, 1);
            ui.pad_focus = (int8_t)i;
            ui.pad_since = now;
        }
        if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)) && !(i == PAD_HALF && half_lat))
            brk_pad((int)i, 0);
    }
    for (i = 0; i < 11u; i++) {          /* GLOUPI BREAKS: the ARP key, an OVERLAY effect (ovl.c); 0.9.45, FLEXOR:
                                          * each ARP key its own, several at once */
        uint32_t kb = 1u << BK[i];
        if (bk_fn(i) != BKF_ARP)
            continue;
        if (kdn & kb) {
            ovl_pad_key(i, 1);
            ui.pad_focus = (int8_t)BKF_ARP;
            ui.pad_since = now;
        } else if ((kup & kb) && !(keys & kb))
            ovl_pad_key(i, 0);
    }
    if (kdn & PAD_BIT(BKF_SUB)) {        /* LOAF BREAKER (0.9.43, FLEXOR): SUB, a switch: the kick's SUB FX (the SUB
                                          * layer's effect, whichever EDIT set) used or not, its settings never touched
                                          * (as DST, DRV; GLOUPI BREAKS to 0.9.43: SUB DRIVE itself on and off) */
        set.selk_hi ^= 64u;
        app_say("SUB FX", subfx_off ? "OFF" : set.kick.l[KL_SUB].fx != KFX_OFF ? "ON" : "ON (NONE SET)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SDR)) {        /* LOAF BREAKER (0.9.57, FLEXOR: "refaire venir le sub drive on / off"): SDR,
                                          * as GLOUPI BREAKS' SUB to 0.9.42: the SUB layer's effect DRIVE (its mix up
                                          * from nothing, the SUB FX switch on so it is heard), the next press OFF */
        kick_layer_t *l = &set.kick.l[KL_SUB];
        if (l->fx == KFX_DRIVE && !subfx_off)
            l->fx = KFX_OFF;
        else {
            l->fx = KFX_DRIVE;
            if (l->wet < 0.05f)
                l->wet = 1.0f;
            set.selk_hi &= (uint8_t)~64u;
        }
        app_say("SUB DRIVE", l->fx == KFX_DRIVE ? "ON" : "OFF");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_CHS)) {        /* LOAF BREAKER (0.9.76, FLEXOR: "une nouvelle assignation de touche noire avec
                                          * un on / off pour le chaos"): CHS, a switch: HOME › CHAOS heard or not, its
                                          * settings kept; on with nothing set, CHAOS 40 to hear it */
        int heard = !chaos_off && kx2.ch_tag == CH_TAG && (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]);
        if (kx2.ch_tag != CH_TAG) {
            kx2.ch_tag = CH_TAG;
            memset(kx2.chaos, 0, sizeof kx2.chaos);
        }
        if (set2.ch[4] & 1u)             /* (0.9.95, FLEXOR: its K1 LATCH OFF: CHAOS while held, a fill by hand) */
            heard = 0;
        kx2.ch_sw = (uint8_t)(CH_SW | (heard ? 1u : 0u));
        if (!heard && !kx2.chaos[0] && !kx2.chaos[1] && !kx2.chaos[2])
            kx2.chaos[0] = 40u;
        chaos_push();
        set_dirty = 1u;
        app_say("CHAOS", set2.ch[4] & 1u ? "WHILE HELD" : heard ? "OFF" : "ON");
        ui.pad_focus = (int8_t)BKF_CHS;  /* (0.9.95: held, K1 LATCH, K2 SEED) */
        ui.pad_since = now;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (set2.ch[4] & 1u && kup & PAD_BIT(BKF_CHS) && !(keys & PAD_BIT(BKF_CHS)) && !chaos_off) {
        kx2.ch_sw = (uint8_t)(CH_SW | 1u);   /* (LATCH OFF: let go, CHAOS off) */
        chaos_push();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_MOT)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire motion on off"): MOT, a switch:
                                          * the motions played or not (M SET's bit 2), what they hold kept, REC as ever */
        mo_set_put(mo_set() ^ 4u);
        app_say("MOTION", mo_off() ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_PEQ)) {        /* LOAF BREAKER (0.9.93, FLEXOR: "un setting touche noire on / off pour la totalité
                                          * des eq pré disto (qui ne modifie rien à l'allumage comme ... xsub)"): PEQ, a
                                          * switch: the kick's PRE EQ (PRE L, PRE M, PRE H) flat or back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff ^= 2u;
        changed_kick();
        set_dirty = 1u;
        app_say("PRE EQ", x->xoff & 2u ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_KDR)) {        /* LOAF BREAKER (0.9.96, FLEXOR: "une touche noire pour kill all drum, kill snare,
                                          * kill clap, kill hh pour pouvoir les activer ou désactiver"): KDR, a switch: the
                                          * snare, the hat and the clap off (any on: all off), the next press all back */
        drum_mute = drum_mute == KDR_ALL ? 0u : KDR_ALL;
        app_say("DRUMS", drum_mute ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* (0.9.96: KSN KHH KCP, a drum each, a press off, the next back) */
        static const char *const KN[3] = {"SNARE", "HAT", "CLAP"};
        uint32_t d;
        for (d = 0; d < 3u; d++)
            if (kdn & PAD_BIT(BKF_KSN + d)) {
                drum_mute ^= KDR_BIT[d];
                app_say(KN[d], drum_mute & KDR_BIT[d] ? "OFF" : "ON");
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_XSB)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire assignable pour le ON/OFF xsub
                                          * freq afin de jouer en live"): XSB, a switch: the kick's SUB SPLIT muted (its X FREQ
                                          * kept) or on again */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff ^= 1u;                   /* (FLEXOR: "un on off qui ne remet pas le sub split à 100hz, juste activation
                                          * désactivation, comme un mute": X FREQ never touched) */
        changed_kick();
        set_dirty = 1u;
        app_say("SUB SPLIT", x->xoff & 1u ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SPL)) {        /* LOAF BREAKER (0.9.78, FLEXOR: "rajoute une touche noire split on / off"): SPL,
                                          * a switch: the break playing's SPLIT (HOME › SPLIT K1) on or off, its B and
                                          * bars kept; the break again at the next bar, as SPLIT's K1 */
        if (set.brk >= WK_NB)
            app_say("SPLIT", "NOT ON THIS BREAK");
        else {
            uint32_t v = sp_get(set.brk);
            if (!(v & SP_BMASK))          /* (B as HOME › SPLIT shows it: the break after A, until one is picked) */
                v |= split_b_of(set.brk) + 1u;
            v ^= SP_ON;
            sp_put(set.brk, v);
            if (!(v & SP_ON))
                brk_half(-1);
            break_ask(set.brk);
            set_dirty = 1u;
            app_say("SPLIT", v & SP_ON ? "ON" : "OFF");
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        }
    }
    {                                    /* LOAF BREAKER (0.9.81, FLEXOR, from a player's request: "map them to the
                                          * Kick, Snare, Hi-Hat, and Clap ... to finger-drum and live-record"): KCK SNR
                                          * HAT CLP, each press its drum hit now, written into its lane with REC playing
                                          * (midi_drum, as MIDI notes 36 38 42 39); any page, SEL BLACK and REC too */
        uint32_t d;
        for (d = 0; d < NDRUMS; d++)
            if (kdn & PAD_BIT(BKF_KCK + d)) {
                midi_drum(d);
                app_say(DRUM_NAME[d], ui.rec && playing_now() ? "REC" : "");
                ui.aud_t = now;
                ui.aud_d = (uint8_t)d;
                ui.redraw |= RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_KBR)) {        /* LOAF BREAKER (0.9.58, FLEXOR): KILL BREAK: the break out (FADE, CUT, or at the
                                          * bar's end into the reverb), back when let go; LATCH: a press out, the next back */
        kbrk_mode = (uint8_t)kb_mode();
        kbrk_t16 = KB_T16[kb_time()];
        kbrk_rev = (uint8_t)kb_rev();
        kbrk_echo = (uint8_t)(kb_mode() == KB_BAR ? kb_echo() : 0u);
        kbrk_hold = kb_latch() ? (uint8_t)!kbrk_hold : 1u;
        ui.pad_focus = (int8_t)BKF_KBR;
        ui.pad_since = plat_ms();
        app_say("KILL SYNTH", kbrk_hold ? (kb_mode() == KB_BAR ? "AT THE BAR'S END" : kb_mode() == KB_ENDF ? "AT THE LOOP'S END" : "OUT") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KBR)) && kbrk_hold && !kb_latch()) {
        kbrk_hold = 0u;                  /* (let go, no LATCH: back) */
        app_say("KILL SYNTH", "BACK");
        ui.redraw |= RG_FOOT;
    }
    if (kdn & PAD_BIT(BKF_DST)) {        /* LOAF BREAKER: DST, a switch: the kick's DISTO used or not, its amount never
                                          * touched (0.265, FLEXOR: no more 50 % from nothing) */
        set.selk_hi ^= 16u;
        app_say("DISTO", terror_off ? "OFF" : KICK_TERROR(&set.kick) ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_DRV)) {        /* LOAF BREAKER (0.9.43, FLEXOR): DRV, a switch: the kick's DRIVE (INTENSITY)
                                          * used or not, its amount never touched (as DST) */
        set.selk_hi ^= 32u;
        app_say("DRIVE", drive_off ? "OFF" : set.kick.intensity > 0.005f ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.9.48, FLEXOR): X2, the kicks doubled (a kick on every odd step
                                          * of a bar with kicks); 0.9.55, FLEXOR: X4 (every step) and TRI (8th-note
                                          * triplets, the pattern's kicks out meanwhile). Each its LATCH (K1 while held, on
                                          * at first: half_mt_off bit 3, 4, 5 clear) a press on, the next off; without it,
                                          * while held */
        static const uint8_t F[3] = {BKF_X2, BKF_X4, BKF_TRI}, LB[3] = {8u, 16u, 32u};
        static const char *const N[3] = {"KICKS X2", "KICKS X4", "KICK TRIPLETS"};
        uint32_t q;
        for (q = 0; q < 3u; q++) {
            uint8_t b = (uint8_t)(1u << q);
            if (kdn & PAD_BIT(F[q])) {       /* (0.9.67, FLEXOR: TRI as X2 and X4 in every way: on or off whatever KIL
                                          * does, quiet while KIL holds the kicks; 0.9.57-0.9.66 KIL turned it off and
                                          * refused it) */
                ui.x2_focus = (uint8_t)(q + 1u);
                kick_x2 = set.half_mt_off & LB[q] ? (uint8_t)(kick_x2 | b) : (uint8_t)(kick_x2 ^ b);
                app_say(N[q], kick_x2 & b ? (set.half_mt_off & LB[q] ? "ON (HELD)" : "ON (LATCHED)") : "OFF");
                ui.redraw |= RG_FOOT;
            } else if (!(keys & PAD_BIT(F[q]))) {
                if (ui.x2_focus == q + 1u) {
                    ui.x2_focus = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kick_x2 & b && set.half_mt_off & LB[q]) {   /* (let go, no LATCH: off) */
                    kick_x2 = (uint8_t)(kick_x2 & ~b);
                    app_say(N[q], "OFF");
                    ui.redraw |= RG_FOOT;
                }
            }
        }
    }
    if (kdn & PAD_BIT(BKF_KIL)) {        /* LOAF BREAKER: KIL held: the sequencer's kicks quiet; let go: back. Its
                                          * LATCH (K1 while held): a press quiet, the next back */
        ui.kil_focus = 1u;
        kick_hold = set.half_mt_off & 4u ? (uint8_t)!kick_hold : 1u;
        if (!kick_hold)
            kil_back_flt();
        app_say(KIL_NAME[kil_what()], kick_hold ? (set.half_mt_off & 4u ? "QUIET (KIL LATCHED)" : "QUIET (KIL)") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KIL))) {
        if (ui.kil_focus) {
            ui.kil_focus = 0u;
            ui.redraw |= RG_FOOT;
        }
        if (kick_hold && !(set.half_mt_off & 4u) && !(tg.held >> TW_BREAK & 1u)) {   /* (let go, no LATCH: back;
                                          * TEUF: not while its BREAKDOWN key holds the kicks quiet) */
            kick_hold = 0u;
            kil_back_flt();
            app_say(KIL_NAME[kil_what()], "BACK");
            ui.redraw |= RG_FOOT;
        }
    }
    if (ui.pad_focus >= 0 && !((keys & PAD_BIT(ui.pad_focus)))) {   /* let go: another pad still held, or none */
        ui.pad_focus = -1;
        for (i = 0; i <= BKF_ARP; i++)
            if ((keys & PAD_BIT(i)))
                ui.pad_focus = (int8_t)i;
    }
    for (i = 0; i < 11u; i++)            /* (0.9.49: let go: its own function again; 0.9.93 the REC layer's too) */
        if (!(keys >> BK[i] & 1u)) {
            bk_sel_dn &= (uint16_t)~(1u << i);
            bk_rec_dn &= (uint16_t)~(1u << i);
        }
    if (!(keys & REC_KEY))               /* (0.9.70: the REC key too) */
        bk_sel_dn &= (uint16_t)~(1u << 11);
    if (bdn & 1u << B_PLAY) {
        brk_status_t st;
        brk_status(&st);
        if (btn & 1u << B_HOME) {        /* HOME + PLAY: back to bar 1 */
            transport(st.playing, 1);
            app_say("RESET", "");
            ui.home_combo = 1u;          /* (not HOME's next part) */
        } else if (ui.page == PG_TRACK && ui.tpage == 0u && btn & 1u << B_SEL) {
            track_from_here();           /* LOAF BREAKER: TRACKS, SEL + PLAY: PLAY starts the track there */
            ui.tap_combo = 1u;           /* (no SEL click) */
        } else if (ui.page == PG_TRACK && ui.tpage <= 1u && !st.playing && trk_pat_from(trk_now(), 0u, 0) >= 0)
            track_play(ui.tpage == 1u);  /* LOAF BREAKER: ENV's TRACKS or PLAY, stopped: the track from its first item
                                          * (PLAY: then HOME; TRACKS: it stays); none written, or playing: PLAY as anywhere */
        else
            transport(!st.playing, 0);
        muted = 0u;
    }
    if (bdn & 1u << B_HOME)
        ui.home_t = now;                 /* (LOAF BREAKER: held 0.35 s on PERFORM / GENERATOR: the CDJ view) */
    if (bdn & 1u << B_HOME) {            /* HOME: PERFORM; again (let go alone), GENERATOR, and back */
        if (HOME_PG(ui.page)) {          /* (TEST: HOME is PERFORM and GENERATOR; SETTINGS 0.9.2-0.9.55,
                                          * SYSTEM's since; SPLIT, EXPERT, 0.9.71) */
            ui.home_hold = 1u;
            ui.home_combo = 0u;
        } else {
            ui.page = PG_HOME;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (ui.home_hold && !(btn & 1u << B_HOME)) {
        ui.home_hold = 0u;
        if (!ui.home_combo && HOME_PG(ui.page)) {
            ui.chpg = 0u;
            ui.page = home_next(ui.page);   /* (TAWA: then SYNTH; TEUF: PERFORM and GENERATOR; the break's SPLIT and
                                          * CHAOS out. 0.9.75:
                                          * CHAOS last; not while the TUTORIAL runs, its steps say PERFORM again) */   /* (0.9.56,
                                          * FLEXOR: two tabs, SETTINGS in SYSTEM; 0.9.71, EXPERT: SPLIT third) */
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (bdn & 1u << B_GLO && rst_confirm())
        ;                                /* (LOAF BREAKER, 0.239: RESET's five clicks done: GLO resets) */
    else if (bdn & 1u << B_GLO && ((ui.page == PG_GLOBAL && ui.gpage != GP_FILL) ||
                                   ui.page == PG_HSET))
        home_back();                     /* (LOAF BREAKER, 0.9.2, FLEXOR: SYSTEM, GLO again: HOME; SELECT its parts) */
    else if (bdn & 1u << B_GLO)          /* GLOBAL: MIDI clock and Bluetooth; again, the pitch; again, BT audio */
        global_part(glo_next(1));        /* (LOAF BREAKER: SYSTEM's parts: MIDI, SETUP, EFFECTS, FX SET, RESET) */
    if (bdn & 1u << B_EDIT) {            /* LOAF BREAKER: EDIT: SOUNDS, the KICK menu; again, its next section (SOUND
                                          * ...). SEL + EDIT: the next source: KICK, DRUMS, BREAK (0.201; the MELODY
                                          * out in 0.209) */
        int kickp = ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX();
        if (btn & 1u << B_SEL) {
            ui.pbig = (uint8_t)!ui.kclassic;   /* (the drums in the view the kick has) */
            if (kickp) {
                ui.einst = DR_SNARE;
                edit_open();
            } else if (ui.page == PG_PERC) {   /* (TEUF: DRUMS, then the KICK: the BREAK's page gone) */
                ui.einst = 0u;
                kick_open();
            } else {
                ui.einst = (uint8_t)(ui.einst >= DR_SNARE && ui.einst < NDRUMS ? ui.einst : DR_SNARE);
                edit_open();
            }
        } else if (kickp || ui.page == PG_PERC) {
            ui.edit_hold = 1u;           /* (at its release: the next section, the next drum; held: the other view) */
            ui.edit_t = now;
        } else if (ui.page == PG_SEQ && ui.seq_lane >= SL_KICK && sl_drum(ui.seq_lane)) {   /* (LOAF BREAKER, 0.252: the TUTORIAL's
                                          * "PRESS EDIT: THE KICK", from SEQ's snare lane: the kick) */
            ui.einst = (uint8_t)sl_drum(ui.seq_lane);   /* (from SEQ, the drum of the lane shown) */
            edit_open();
        } else {
            ui.einst = 0u;
            kick_open();
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS | RG_WAVE;
    }
    if (ui.edit_hold && btn & 1u << B_EDIT && now - ui.edit_t >= 450u && ui.edit_hold == 1u) {   /* LOAF BREAKER: EDIT
                                          * held on the KICK menu: the view as it was (the drums' shapes), or back */
        ui.edit_hold = 2u;
        if (((ui.page == PG_KICK && !ui.kclassic) || (ui.page == PG_PERC && ui.pbig)) && ui.kview == 0u) {   /* (LOAF
                                          * BREAKER: the views in turn, the KICK's and the drums' together (0.231,
                                          * FLEXOR): RGB (REKORDBOX's or SERATO's colours: GLO EFFECTS K3), WAVE,
                                          * CLASSIC) */
            ui.kview = 1u;
            kv_sig = 0u;
            pw_sig = 1u;
        } else {
            ui.kclassic ^= 1u;           /* (LOAF BREAKER: on the drums' pages too: one view for them all) */
            if (ui.page == PG_PERC)
                ui.kclassic = ui.pbig;
            ui.pbig = (uint8_t)!ui.kclassic;
            if (!ui.kclassic) {
                ui.kview = 0u;
                kv_sig = 0u;
                pw_sig = 1u;
            }
        }
        app_say(ui.page == PG_PERC ? PERC_VOICE_NAME[ui.pvoice % PERC_VOICES] : "KICK",
                ui.kclassic ? "CLASSIC VIEW" : ui.kview ? "WAVE VIEW" :
                ws_style() == WS_SERATO ? "RGB VIEW (SERATO)" : ws_style() == WS_3BAND ? "RGB VIEW (3 BAND)" :
                ws_style() == WS_BLUE ? "RGB VIEW (BLUE)" : "RGB VIEW (RGB)");
        ui.redraw |= RG_BLOCKS | RG_WAVE | RG_FOOT;
        if (!ui.kclassic)
            lcd_fill(0, 44, 240, 44, C_BLACK);
    }
    if (ui.edit_hold && !(btn & 1u << B_EDIT)) {
        if (ui.edit_hold == 1u && !set.novice && ui.einst >= DR_CLAP && ui.page == PG_PERC)
            kick_open();                 /* (LOAF BREAKER, 0.266, FLEXOR: EXPERT, EDIT goes round the sounds, KICK SNARE
                                          * HAT CLAP; SELECT the KICK's sections. After the CLAP, the KICK) */
        else if (ui.edit_hold == 1u && (ui.page == PG_PERC || !set.novice)) {   /* (a drum: the next one; EXPERT's
                                          * KICK: the SNARE; BEGINNER, SNARE HAT CLAP round, FLEXOR 0.227) */
            ui.einst = (uint8_t)(ui.page != PG_PERC ? DR_SNARE : ui.einst >= DR_CLAP ? DR_SNARE : ui.einst + 1u);
            ui.pbig = (uint8_t)!ui.kclassic;   /* (in the view the kick has) */
            edit_open();
        } else if (ui.edit_hold == 1u)
            kick_sect_next();            /* (BEGINNER's KICK: KICK, SHAPE, MIX) */
        ui.edit_hold = 0u;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (bdn & 1u << B_LFO)               /* LOAF BREAKER: LFO acts as it comes up, unless K1-K4 turned meanwhile (LFO +
                                          * K1-K4: the four levels, on any page) */
        ui.lfo_hold = 1u;
    if (ui.lfo_hold && !(btn & 1u << B_LFO)) {   /* LFO: the MIXER (the break, the kick, FX main, FX overlay); again,
                                          * groove */
        if (ui.lfo_hold == 1u && ui.page == PG_MIX)
            home_back();                 /* (0.9.2, FLEXOR: MIX, LFO again: HOME; SELECT its tabs) */
        else if (ui.lfo_hold == 1u) {
            ui.mpage = 0u;               /* (LEVELS, SENDS, MASTER, DYNAMICS; BEGINNER LEVELS and SENDS alone) */
            ui.page = PG_MIX;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
        ui.lfo_hold = 0u;
    }
    if (bdn & 1u << B_ENV && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + ENV: the drop (its build from the next
                                          * beat; was SEL x3); the page stays */
        build_click(1);
        ui.tap_combo = 1u;               /* (no SEL click) */
    } else if (bdn & 1u << B_ENV) {      /* LOAF BREAKER: ENV: TRACKS; again, PLAY, DROP (TAP TEMPO gone). On TRACKS:
                                          * at its release; held 0.45 s, a gap after the item edited */
        if (ui.page == PG_TRACK && ui.tpage == 0u) {
            ui.env_hold = 1u;
            ui.env_t = now;
        } else if (ui.page == PG_TRACK)
            home_back();                 /* (0.9.2, FLEXOR: SONG, ENV again: HOME; SELECT its tabs) */
        else {
            slices_let_go(keys);
            track_open();
        }
    }
    if (ui.env_hold == 1u && btn & 1u << B_ENV && now - ui.env_t >= 450u) {
        ui.env_hold = 2u;
        track_gap();
    }
    if (ui.env_hold && !(btn & 1u << B_ENV)) {
        if (ui.env_hold == 1u)
            home_back();                 /* (0.9.2: TRACKS, ENV again (not held for a gap): HOME) */
        ui.env_hold = 0u;
    }
    if (clr_arm && (now - clr_t >= 3000u || bdn & ~(1u << B_SEQ) || kdn)) {   /* LOAF BREAKER: not confirmed */
        clr_arm = 0u;
        app_say("CLEAR", "CANCELLED");
    }
    if (bdn & 1u << B_SEQ && clr_arm) {  /* LOAF BREAKER: SEQ again: the clear confirmed (SEL + SAVE takes it back) */
        clr_arm = 0u;
        seq_clear(0);
    } else if (bdn & 1u << B_SEQ && btn & 1u << B_SEL)   /* LOAF BREAKER: SEL + SEQ: copy the pattern; on another:
                                          * paste */
        pat_copy_paste();
    else if (bdn & 1u << B_SEQ) {        /* SEQ: the pattern's steps and lanes; again, the next lane (LOAF BREAKER:
                                          * at its release; held 0.7 s, anywhere: the whole pattern cleared) */
        seq_t = now;
        seq_wait = (uint8_t)(ui.page == PG_SEQ ? 3u : 1u);
        if (ui.page != PG_SEQ) {
            slices_let_go(keys);
            ui.seq_lane = SL_KICK;       /* LOAF BREAKER: back on SEQ from another page, always K1 */
            ui.seq_brk = 0u;
            ui.page = PG_SEQ;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (seq_wait) {
        if (!(btn & 1u << B_SEQ)) {      /* let go: on SEQ already, HOME (0.9.2, FLEXOR: SELECT the lanes) */
            if (seq_wait & 2u)
                home_back();
            seq_wait = 0u;
        } else if (now - seq_t >= 700u) {   /* held: the pattern playing, all of it, once SEQ is pressed again */
            char t[12] = "CLEAR P";
            seq_wait = 0u;
            clr_arm = 1u;
            clr_t = now;
            int_text((int32_t)pat_cur() + 1, t + 7);
            text_cat(t, "?");
            app_say(t, "SEQ AGAIN");
        }
    }
    if (bdn & 1u << B_REC && btn & 1u << B_SEQ && ui.page == PG_SEQ) {   /* LOAF BREAKER: SEQ held + REC: every drum
                                          * lane cleared, the break kept */
        seq_clear_drums();
        seq_wait = 0u;
        clr_arm = 0u;
    } else if (bdn & 1u << B_REC && btn & 1u << B_SEL && ui.page == PG_FX)
        fx_reset();                      /* LOAF BREAKER: SEL + REC on FX: the slot's effect reset (again: undone; was
                                          * SEL x2) */
    else if (bdn & 1u << B_REC && btn & 1u << B_SEL && ui.page == PG_KICK && ui.kpage == KP_FX)
        kfx_reset();                     /* (EDIT KICK's FX: the layer's effect) */
    else if (bdn & 1u << B_REC && btn & 1u << B_SEL) {   /* SEL + REC: on SEQ the lane shown cleared; elsewhere
                                          * nothing (0.9.94, FLEXOR: "sur le séquenceur, pas sur le reste": it wiped the
                                          * pattern from any page) */
        if (ui.page == PG_SEQ)
            seq_clear(1);
        else if (ui.page == PG_VO)
            vo_wipe();                   /* (TAWA: VOICE: the chosen voice's steps) */
    } else if (bdn & 1u << B_REC) {      /* REC: record the keys and MIDI notes into the pattern while playing */
        rec_t = now;                     /* (LOAF BREAKER: on SEQ, at its release: held, it clears the break) */
        rec_wait = ui.page == PG_SEQ;
        if (!rec_wait)
            rec_toggle();
    }
    if (rec_wait) {                      /* LOAF BREAKER: REC on SEQ: let go, REC on or off; held, the break's steps
                                          * cleared (both halves; SEL + SAVE takes it back) */
        if (!(btn & 1u << B_REC)) {
            rec_wait = 0u;
            rec_toggle();
        } else if (now - rec_t >= 700u) {
            rec_wait = 0u;
            seq_clear(2);
        }
    }
    if (bdn & 1u << B_ARP && btn & 1u << B_SEL && (ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX()))
        kick_clip();                     /* (LOAF BREAKER, 0.9.26, FLEXOR: in the KICK LAB, SEL + ARP copies the kick, on
                                          * another kick pastes it) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && ui.page == PG_TRACK && ui.tpage == 7u)
        drop_clip();                     /* (0.9.58: DROPS: copy the drop selected, then pick another: paste) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && ui.page == PG_PERC)
        perc_clip();                     /* (the drums: the drum's sound, onto another memory of it) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + ARP: PATTERN's GROOVE (its SWING) */
        global_part(GP_FILL);
    } else if (bdn & 1u << B_ARP) {      /* ARP: the OVERLAY page (LOAF BREAKER, 0.244, FLEXOR: back, FILL gone); on it
                                          * again, EXPERT: its next tab (ARP EFFECTS, BLACK KEYS, MORE) */
        if (ui.page == PG_OVL)
            home_back();                 /* (0.9.2, FLEXOR: OVERLAY, ARP again: HOME; SELECT its tabs) */
        else {
            slices_let_go(keys);
            ui.opage = 0u;
            ui.page = PG_OVL;
            ui.redraw |= RG_HEAD;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (bdn & 1u << B_FX && ui.pad_focus == BKF_ARP) {   /* LOAF BREAKER: FX with the ARP key held: its knobs, MAIN
                                          * <-> MORE */
        ui.pad_more ^= 1u;
        app_say("ARP KEY", ui.pad_more ? "MORE" : "MAIN");
        ui.redraw |= RG_BLOCKS;
        foot_dirty = 1u;
    } else if (bdn & 1u << B_FX && btn & 1u << B_SEL && ui.page == PG_FX) {   /* SEL + FX: the slot bypassed */
        brk_fxslot_t *sl = fx_sl(fx_foc());
        if (sl->type == FXT_EMPTY)
            app_say("EMPTY", "PRESETS");
        else {
            sl->on ^= 1u;
            app_say(BRK_FXT_NAME[sl->type], sl->on ? "ON" : "BYPASS");
            changed();
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    } else if (bdn & 1u << B_FX) {       /* FX: the chain's page; again (let go alone): the slot's next part (LOAF BREAKER:
                                          * both at its release; held 0.7 s, the MIXER's FX fader 0 % or 100 %) */
        ui.fx_hold = 1u;
        ui.fx_turned = 0u;
        ui.fx_open = (uint8_t)(ui.page != PG_FX);   /* (KICK FX too: FX again, its next part) */
        fxl_t = now;
    }
    if (ui.fx_hold && !ui.fx_turned && btn & 1u << B_FX && now - fxl_t >= 700u) {   /* LOAF BREAKER: FX held: the
                                          * effects' fader all off, or all on */
        set.fx.wet = set.fx.wet > 0.001f ? 0.0f : 1.0f;
        changed();
        app_say("FX FADER", set.fx.wet > 0.0f ? "100%" : "0%");
        ui.fx_turned = 1u;               /* (no slot, no page at its release) */
        ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
    }
    if (ui.fx_hold && !(btn & 1u << B_FX)) {   /* FX let go: alone, the page or the slot's next part; with ALGORITHM turned, a
                                          * move */
        ui.fx_hold = 0u;
        if (!ui.fx_turned) {
            if (ui.fx_open) {
                kfx_open(0);
                ui.page = PG_FX;
                page_say();
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            } else if (ui.page == PG_FX && IS_KFX())
                fx_next_part();          /* (KICK FX: the slot's next part, round: MAIN, MORE, MOD) */
            else if (ui.page == PG_FX)
                home_back();             /* (0.9.2, FLEXOR: EFFECTS, FX again: HOME; SELECT and ALGORITHM move in it) */
        }
    }
    if (bdn & 1u << B_SEL) {      /* a press, if it comes up alone (below) */
        ui.tap_pend = 1u;
        ui.tap_t = now;
        ui.tap_combo = (uint8_t)((btn & ~(1u << B_SEL)) != 0u);   /* (another button already held: a combination) */
    }
    if (ui.tap_pend && (btn & 1u << B_SEL) && (bdn & ~(1u << B_SEL)))
        ui.tap_combo = 1u;               /* another button with SEL held */
    if (ui.help && ((bdn & ~(1u << B_SEL)) || kdn))
        ui.help = 0u;                    /* the card open: any other button or key closes it */
    if (ui.tap_pend && !(btn & 1u << B_SEL)) {   /* SEL up alone: counted (LOAF BREAKER: three or more, nothing;
                                          * the drop is SEL + ENV) */
        ui.tap_pend = 0u;
        if (!ui.tap_combo) {
            ui.sel_clicks = (uint8_t)(now - ui.sel_click_t < 400u && ui.sel_clicks < 9u ? ui.sel_clicks + 1u : 1u);
            ui.sel_click_t = now;
            if (ui.sel_clicks == 2u) {   /* LOAF BREAKER: SEL x2: locked down, lit, until pressed again */
                ui.sel_clicks = 0u;
                ui.sel_lock = 1u;
                rm_lock = 0u;            /* (0.9.94, FLEXOR: one locked at a time, SEL or REC: the other freed) */
                app_say("SEL", "LOCKED: PRESS TO FREE");
            }
        } else
            ui.sel_clicks = 0u;
    }
    if (ui.sel_clicks && now - ui.sel_click_t >= 400u) {   /* one click alone: the combinations card, open or
                                          * closed */
        if (ui.sel_clicks == 1u) {
            ui.help ^= 1u;
            ui.help_t = now;
            if (ui.help)
                app_say("SEL", "COMBINATIONS");
        }                                /* (LOAF BREAKER: two: SEL locked, above) */
        ui.sel_clicks = 0u;
    }
    if (bdn & 1u << B_SAVE && btn & 1u << B_SEL)   /* SEL + SAVE: undo (again: redo) */
        undo_swap();
    else if (bdn & 1u << B_SAVE) {
        int pre = kpre_store();          /* (LOAF BREAKER: on STYLE, PRESET n picked: the knobs into it first) */
        int ok = store_all();
        if (ok)
            ab_take();                   /* (TOOLS' A/B: B is the kick as now saved) */
        app_say(pre ? KPRE_NAME[kstyle_at - KSTYLES] : "SAVE", ok ? (pre ? "STORED, SAVED" : "DONE")
                : wiped ? "OFF: MEMORY WIPED" : "FAILED");   /* (0.263: wiped, nothing saved until a restart) */
        set_dirty = 0u;
        ui.redraw |= RG_BLOCKS;
    }
    /* OCT- / OCT+: pitch in semitones, repeating faster while held; both: back to 0. LOAF BREAKER: REC stopped (step by
     * step), OCT+ a REST (the step kept, the next one), OCT- a step back */
    if (ui.rec && !playing_now()) {
        if (bdn & 1u << B_OCTUP)
            rec_move(1);
        if (bdn & 1u << B_OCTDN)
            rec_move(-1);
    } else if ((btn & (1u << B_OCTDN | 1u << B_OCTUP)) == (1u << B_OCTDN | 1u << B_OCTUP)) {
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP) && set.pitch) {
            set.pitch = 0;
            changed();
            app_say("PITCH", "0");
        }
    } else if (btn & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int32_t dir = btn & 1u << B_OCTUP ? 1 : -1;
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP)) {
            ui.oct_t = now + 400u;
            ui.oct_rep = 0u;
        } else if (now >= ui.oct_t) {
            ui.oct_rep++;
            ui.oct_t = now + (ui.oct_rep < 4u ? 150u : 50u);
        } else
            dir = 0;
        if (dir) {
            set.pitch = (int8_t)clamp(set.pitch + dir, -24, 24);
            changed();
            say_int("PITCH", set.pitch, " ST");
        }
    }
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc(k);
        if (!d)
            continue;
        {                                /* (0.9.83, FLEXOR: "tous les inputs des potards ne sont pas pris": the tabs,
                                          * parts and every list moved by the turn's sign alone, so the detents come in
                                          * while a page drew were one; now each detent its own step (the FM-1's counts
                                          * are raw detents, no speed in them: an amount turned the same in the end) */
            int32_t s = d > 0 ? 1 : -1, n = d > 0 ? d : -d;
            for (n = n > 16 ? 16 : n; n > 0; n--)
                enc_one(k, s, btn);
        }
#if LB_BIG
        if (k == EN_SELECT)
            lb_hw_sel = 0;               /* (the FM-1's SELECT: every detent the tempo, then the VST's own again) */
#endif
    }
    ui.keys = raw;                       /* (0.9.50: as pressed: SEL WHITE's keys not pressed again next pass) */
    ui.btn = btn;
    apply_flush();                       /* (TEST: the pass's changes, applied once) */
}

void app_input_only(void) { input(); }

static void leds(void)
{
    static uint8_t after_intro;
    brk_status_t st;
    uint32_t b = 0u, k = 0u, i;
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the VST's lights) */
        ctl_leds();
        return;
    }
    if (intro_leds(plat_ms())) {         /* the start screen's own (screen.c) */
        after_intro = 1u;
        return;
    }
    if (after_intro) {                   /* (its mid-lit tail let go) */
        after_intro = 0u;
        plat_lights_mid(0u, 0u);
    }
    brk_status(&st);
    if (ui.sel_lock && (plat_ms() / 250u) & 1u)   /* (LOAF BREAKER: SEL locked (SEL x2): blinking, 0.9.46, FLEXOR) */
        b |= 1u << B_SEL;
    if (st.playing && plat_ms() - ui.kick_t >= 70u)   /* (LOAF BREAKER TEST: PLAY blinks off on each kick) */
        b |= 1u << B_PLAY;
    static const uint8_t PAGE_BTN[NPAGES] = {B_HOME, B_HOME, B_FX, B_GLO, B_EDIT, B_LFO, B_SEQ, B_EDIT, B_ENV, B_ARP,
                                             B_EDIT, B_GLO, B_HOME, B_HOME};   /* (TEST: KICK EQ under EDIT; 0.9.56 SETTINGS under GLO) */
    b |= 1u << (IS_KFX() ? B_EDIT : ui.page == PG_GLOBAL &&
                ui.gpage == GP_FILL ? B_SEQ : PAGE_BTN[ui.page]);   /* (LOAF BREAKER: SOUNDS' BREAK, PATTERN's GROOVE) */
    if (rec_bk() ? (rm_lock ? (plat_ms() / 250u) & 1u : rm_hold) != 0u   /* (0.9.93: REC as SEL: lit held, blinking
                                          * locked) */
        : rec_key_on() ? bkf_lit(rec_fn(), &st) != 0 : ui.rec != 0u)   /* (0.9.58: the REC key lit as its function) */
        b |= 1u << B_REC;
    if (set_dirty)
        b |= 1u << B_SAVE;
    uint32_t wk = 0u, bkm = 0u, mb = 0u, mk = 0u, sel = ui.sel_raw || ui.sel_lock, glow = led_cfg(0u);
    for (i = 0; i < 16u; i++)
        wk |= 1u << WK[i];
    for (i = 0; i < 11u; i++)
        bkm |= 1u << BK[i];
    if (!slices_page()) {                /* a lane's page: its steps lit, the step playing at the middle level (0.9.57;
                                          * it was turned over) */
        uint32_t m = keys_lit(&st);
        for (i = 0; i < 16u; i++)
            if (m >> i & 1u)
                k |= 1u << WK[i];
        if (lit_head >= 0) {
            k &= ~(1u << WK[lit_head]);
            mk |= 1u << WK[lit_head];
        }
    } else {                             /* (TEUF: the tweaks switched on, those held) */
        uint32_t m = tf_keys_lit();
        for (i = 0; i < 16u; i++)
            if (m >> i & 1u)
                k |= 1u << WK[i];
        if (ui.page == PG_VO || (sel && vo_has))   /* (TAWA: the voices: those there mid, the one speaking lit) */
            for (i = 0; i < TV_N; i++) {
                k &= ~(1u << WK[i]);
                if ((tv_playing() & 255u) == i + 1u)
                    k |= 1u << WK[i];
                else if (vo_has >> i & 1u)
                    mk |= 1u << WK[i];
            }
    }
    for (i = 0; i < 11u; i++) {          /* (LOAF BREAKER: each key lit as its function is on; 0.9.45 an ARP key as its
                                          * own effect; 0.9.49 SEL held or locked: its SEL KEYS function's) */
        uint32_t f = bk_fn_shown(i);
        if (f == BKF_ARP ? arpk_on(i) : bkf_lit(f, &st))
            k |= 1u << BK[i];
        if ((sel && selb_fn(i)) || (rec_mod() && recb_fn(i)))   /* (0.9.57: SEL held or locked: the keys with a SEL
                                          * function, mid; 0.9.93 REC's alike) */
            mk |= 1u << BK[i];
    }
    if (sel) {                           /* (0.9.57: the buttons with a SEL combination, mid) */
        mb |= 1u << B_EDIT | 1u << B_SEQ | 1u << B_ENV | 1u << B_ARP | 1u << B_REC | 1u << B_SAVE;
    }
    if (st.playing && led_cfg(1u) != LP_OFF && build_p < 0.0f && !ui.drop_t) {   /* (0.9.57, FLEXOR: the PULSE, on the
                                          * tempo: the lights it takes raised, the lit ones staying lit) */
        static const uint8_t PER[LP_N] = {0u, 0u, 2u, 4u, 8u, 16u};   /* (its period in 16ths) */
        static uint32_t kick_seen, kick_n;
        uint32_t rate = led_cfg(1u), on = led_cfg(2u), sty = led_cfg(3u), idx, lvl = 0u, tb = 0u, tk = 0u;
        float ph;
        if (ui.kick_t != kick_seen) {    /* (a kick: KICK's pulse, its count CHASE's) */
            kick_seen = ui.kick_t;
            kick_n++;
        }
        if (rate == LP_KICK) {
            uint32_t dt = plat_ms() - ui.kick_t;
            ph = dt >= 400u ? 0.99f : (float)dt * (1.0f / 400.0f);
            idx = kick_n;
        } else {
            float p = (float)(st.bar64 < 0 ? 0 : st.bar64) + st.phase, per = (float)PER[rate];
            idx = (uint32_t)(p / per);
            ph = (p - (float)idx * per) / per;
        }
        if (on == LO_BUTTONS || on == LO_ALL)
            tb = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if (on == LO_WHITE || on == LO_KEYS || on == LO_ALL)
            tk |= wk;
        if (on == LO_BLACK || on == LO_KEYS || on == LO_ALL)
            tk |= bkm;
        if (sty == LS_CHASE) {           /* (one light running along them, a step a pulse, the one before mid) */
            uint8_t ord[NB + 27u];
            uint32_t n = 0u, a, z;
            if (tb)
                for (i = 0; i < NB; i++)
                    if (PATH[i] != B_PLAY)
                        ord[n++] = (uint8_t)PATH[i];
            if (tk & wk)
                for (i = 0; i < 16u; i++)
                    ord[n++] = (uint8_t)(NB + WK[i]);
            if (tk & bkm)
                for (i = 0; i < 11u; i++)
                    ord[n++] = (uint8_t)(NB + BK[i]);
            if (n) {
                a = ord[idx % n];
                z = ord[(idx + n - 1u) % n];
                if (a < NB)
                    b |= 1u << a;
                else
                    k |= 1u << (a - NB);
                if (z < NB)
                    mb |= 1u << z;
                else
                    mk |= 1u << (z - NB);
            }
        } else {
            if (sty == LS_FLASH)         /* (lit a moment) */
                lvl = ph < 0.18f ? 2u : 0u;
            else if (sty == LS_FADE)     /* (lit, then mid, then at rest) */
                lvl = ph < 0.2f ? 2u : ph < 0.55f ? 1u : 0u;
            else if (sty == LS_BREATHE) { /* (up and down: rest, mid, lit, mid) */
                float t = ph < 0.5f ? ph * 2.0f : (1.0f - ph) * 2.0f;
                lvl = t > 0.7f ? 2u : t > 0.3f ? 1u : 0u;
            } else                       /* BLINK: lit half the time */
                lvl = ph < 0.5f ? 2u : 0u;
            if (lvl == 2u) {
                b |= tb;
                k |= tk;
            } else if (lvl == 1u) {
                mb |= tb;
                mk |= tk;
            }
        }
    }
    if (build_p >= 0.0f) {               /* LOAF BREAKER: the build: the white keys fill up left to right (TEST: the next
                                          * one blinking, faster as it builds) */
        uint32_t n = 1u + (uint32_t)(build_p * 15.0f), per = 220u - (uint32_t)(build_p * 180.0f);
        for (i = 0; i < 16u; i++)
            k = i < n ? k | 1u << WK[i] : k & ~(1u << WK[i]);
        if (n < 16u && (plat_ms() / per) & 1u)
            k |= 1u << WK[n];
        mk &= ~wk;
    } else if (ui.drop_t) {
        if ((plat_ms() / 60u) & 1u) {    /* the drop: every light strobing */
            b = 0x3FFFu;
            k = 0x7FFFFFFu;
        } else
            b = k = 0u;
        mb = mk = 0u;
    }
    {                                    /* (0.9.57, FLEXOR: four levels: lit, mid, the GLOW (SYSTEM › LIGHTS K1, any
                                          * strength: plat_dim_ns), off; every button and key glows at rest. PLAY: its
                                          * green LED, as plat_leds lit it) */
        static const uint16_t GLOW_NS[LED_GLOWS] = {0u, 500u, 900u, 1300u, 1800u, 2400u, 3200u, 4000u};
        static uint32_t ns_was = 0xFFFFu;
        uint32_t play = 1u << B_PLAY, all = (1u << NB) - 1u, db, dk, bb;
        if (GLOW_NS[glow % LED_GLOWS] != ns_was) {
            ns_was = GLOW_NS[glow % LED_GLOWS];
            plat_dim_ns(ns_was);
        }
        db = glow ? all & ~b : 0u;
        dk = glow ? (wk | bkm) & ~k : 0u;
        mb &= all & ~b & ~play;
        mk &= ~k;
        bb = (b & ~play) | (b & play ? LED_PLAY_GREEN : 0u);
        plat_lights(bb, k, (db & ~play) | (db & play ? LED_PLAY_GREEN : 0u), dk, glow ? 2 : 0);
        plat_lights_mid(mb, mk);
        lt_lb = b & all, lt_lk = k, lt_mb = mb, lt_mk = mk, lt_db = db & ~mb, lt_dk = dk & ~mk;
    }
}

/* ------------------------------------------------------------ slicer view --- */
static void knob_value(int i, char *t)  /* the page's knob i (0..3), as shown under its name */
{
    t[0] = 0;
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page) */
        ovl_value(i, t);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {
        track_value(i, t);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_value(i, t);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_value(i, t);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_value(i, t);
        return;
    }
    if (ui.page == PG_PERC) {
        perc_value(i, t);
        return;
    }
    if (ui.page == PG_MIX) {
        mix_value(ui.mpage, i, t);
        return;
    }
    if (ui.page == PG_HOME) {            /* (TEUF: ENERGY, ACID, the filter on the bass and acid, the drums') */
        if (i < 2)
            tf_value(0, i, t);
        else if (i == 3)
            kick_flt_text(t);
        else
            brk_flt_text(t);
    } else if (ui.page == PG_KEQ)
        keq_value(i, t);
    else if (ui.page == PG_HSET)
        hset_value(i, t);
    else if (ui.page == PG_GEN)
        tf_value(1, i, t);               /* (TEUF) */
    else if (ui.page == PG_SYN)
        syn_value(i, t);                 /* (TAWA) */
    else if (ui.page == PG_VO)
        vo_value(i, t);
    else
        fx_value(ui.fx_focus, i, t);
}

/* the tab bar under the header: the button's name, then the page's parts as tabs (the one you are on lit: the
 * button again, or ALGORITHM, goes to the next); EDIT and FX also name the part edited, "< SUB FX >" */
static int8_t build_stut = -1;          /* (a build's break roll: the roll pad it holds, -1 none) */
static const char *const OPAGE_NAME[9] = {"ARP", "BLK", "SEL BLK", "ASSIGN", "", "MOTION", "M SET", "REC", "REC K"};   /* (0.9.93: REC BLK, REC ASN: their headers REC BLACK, REC KNOB ASSIGN) */   /* (0.9.86, FLEXOR:
                                          * "raccourcir le nom de certains trucs dans arp pour avoir + d'onglets": BLK, SEL
                                          * BLK, K4 (the header says HOME K4), M SET (MOTION SETTINGS)) */   /* (0.9.85: MOTION, a TEST) */   /* (0.9.53, FLEXOR: BLACK, there is room) */   /* (SETTINGS 0.9.50-0.9.51) */   /* (LOAF BREAKER: ARP's tabs) */
#if LB_BIG
/* (LOAF BREAKER's VST, 24 Nov 2026, FLEXOR: "des contrôles contextuels qui affichent ce qu'ils modifient": the tabs and
 * the part as the screen draws them, noted for the VST's own interface: lbcore.c) */
static void lb_cap_tab(const char *s, int on);
static void lb_cap_part(const char *label, const char *part);
#endif
static int32_t tab_pad(int32_t x, const char *s, int on, int32_t pad, int32_t gap)
{
#if LB_BIG
    lb_cap_tab(s, on);
#endif
    int32_t w = text_w(&FONT_T, s) + 2 * pad;
    if (on) {                            /* (TAWA: the one you are on a bile pill, the others bare on the ground) */
        cv_rect(x, 0, w, 13, C_HI);
        cv_rect(x, 0, 1, 1, C_BLACK);
        cv_rect(x + w - 1, 0, 1, 1, C_BLACK);
        cv_rect(x, 12, 1, 1, C_BLACK);
        cv_rect(x + w - 1, 12, 1, 1, C_BLACK);
    }
    cv_text(x + pad, 1, &FONT_T, s, on ? ART_PAL[A_BLOOD1] : C_GRAY);
    return x + w + gap;
}
static int32_t tab(int32_t x, const char *s, int on) { return tab_pad(x, s, on, 4, 3); }
/* the pages' buttons as printed, GLOBAL's parts, SEQ's lanes: for the tabs and the header (page_say) */
static const char *const BTN[NPAGES] = {"HOME", "HOME", "FX", "GLO", "EDIT", "LFO", "SEQ", "EDIT", "ENV", "ARP",
                                        "EDIT", "GLO", "HOME", "HOME"};   /* (0.9.56: SETTINGS, SYSTEM's) */
static const char *const GPART[NGPART] = {"MIDI", "PITCH", "SETUP", "SCREEN FX", "SCREEN SET", "RESET",
                                                   "GROOVE", "LIGHTS"};   /* (6: GP_FILL; 7 GP_LIGHTS, 0.9.57) */
static int32_t tab_glo(int32_t x, uint32_t g, int on)   /* (0.9.57: SYSTEM's seven, narrower so they fit; 0.9.68,
                                          * FLEXOR's names: SCREEN FX, SCREEN SET, DISPLAY, a pixel each side) */
{
    return tab_pad(x, g == GLO_HSET ? "DISPLAY" : GPART[g % NGPART], on, 1, 1);
}
/* LOAF BREAKER (0.201): each button a domain, its name on the screen (the button keeps its print): LIVE (HOME), SOUNDS
 * (EDIT: the kick, the drums, the melody, the break), PATTERN (SEQ), SONG (ENV), MIX (LFO), EFFECTS (FX), SYSTEM (GLO) */
static const char *const DOM[NPAGES] = {"LIVE", "LIVE", "EFFECTS", "SYSTEM", "SOUNDS", "MIX", "PATTERN", "SOUNDS", "SONG",
                                        "ARP", "SOUNDS", "SYSTEM", "LIVE", "LIVE"};
static const char *dom_name(void)
{
    if (IS_KFX())
        return "SOUNDS";
    if (ui.page == PG_GLOBAL && ui.gpage == GP_FILL)
        return "PATTERN";
    return DOM[ui.page % NPAGES];
}
static const char *const SEQL[NSEQL] = {"1-16", "17-32", "K1", "K2", "K3", "K4", "S1", "S2", "S3", "S4", "H1", "H2", "H3", "H4", "C1", "C2", "C3", "C4",
};
static void draw_tabs(void)
{
    uint32_t i;
    int32_t x;
    char part[20];
    int sel_hint = 0;                    /* (LOAF BREAKER, 0.230: BEGINNER, "SELECT: ..." at the right) */
    part[0] = 0;
    cv_begin(240, 14, C_BLACK);
    {                                    /* (LOAF BREAKER: the domain; SOUNDS: the source, KICK, DRUMS, BREAK) */
        const char *lab = ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX() ? "KICK" : ui.page == PG_PERC
                          ? "DRUMS" : dom_name();
        x = 2;                           /* (TAWA: the domain in the header's word; LOAF BREAKER's label here) */
        (void)lab;
    }
    if (HOME_PG(ui.page)) {              /* HOME: PERFORM, GENERATOR (0.9.56, FLEXOR: SETTINGS in SYSTEM); SPLIT (0.9.71,
                                          * EXPERT) */
        int32_t hp = set.novice ? 4 : 2, hg = set.novice ? 3 : 2;   /* (0.9.95: five tabs in EXPERT, narrower) */
        x = tab_pad(x, "PERFORM", ui.page == PG_HOME, hp, hg);
        x = tab_pad(x, "GENERATOR", ui.page == PG_GEN, hp, hg);   /* (TEUF: no SPLIT, no CHAOS: the break's) */
        x = tab_pad(x, ui.page == PG_SYN ? SYN_TAB[ui.stab % 3u] : "SYNTH", ui.page == PG_SYN, hp, hg);   /* (TAWA) */
        tab_pad(x, "VOICE", ui.page == PG_VO, hp, hg);
    }
    else if (ui.page == PG_HSET)         /* (0.9.56: SYSTEM's tabs, SETTINGS lit) */
        for (i = 0; i < NGLO; i++)
            x = tab_glo(x, GLO_ORD[i], GLO_ORD[i] == GLO_HSET);
    else if (ui.page == PG_OVL) {        /* (LOAF BREAKER: EXPERT, its three tabs; BEGINNER, ARP EFFECTS alone: no tab) */
        if (!set.novice)
            for (i = 0; i < op_n(); i++)   /* (0.259, FLEXOR: MORE gone for now; 0.9.49 SEL KEYS; SEL WHITE and KITS
                                          * 0.9.50-0.9.70; 0.9.93 REC BLK, REC ASN) */
                x = tab_pad(x, OPAGE_NAME[op_at(i)], op_at(i) == ui.opage, op_n() > 7u ? 1 : 4, op_n() > 7u ? 1 : 3);
    }
    else if (ui.page == PG_TRACK)        /* LOAF BREAKER: ENV: TRACKS, PLAY, DROP */
        for (i = 0; i < NTORD; i++)   /* (TRACKS, PLAY, DROP, BUILD: no "ENV" before them, for the room; 0.9.69:
                                          * narrower, BUILD BRK and DROP BANK in full) */
            x = tab_pad(x, TPART[TORDER[i]], TORDER[i] == ui.tpage, 3, 2);
    else if (ui.page == PG_GLOBAL && ui.gpage != GP_FILL)   /* (SEQ's SETTINGS: SEQ's tabs, below) */
        for (i = 0; i < NGLO; i++)
            x = tab_glo(x, GLO_ORD[i], GLO_ORD[i] == ui.gpage);
    else if (ui.page == PG_MIX) {
        int32_t p = set.novice ? 4 : 2, g = set.novice ? 3 : 2;   /* (0.9.97: five in EXPERT, narrower) */
        x = tab_pad(x, "LEVELS", !ui.mpage, p, g);
        x = tab_pad(x, "ROUTING", ui.mpage == 1u, p, g);
        if (!set.novice) {
            x = tab_pad(x, "MASTER", ui.mpage == 2u, p, g);
            x = tab_pad(x, "DYNAMICS", ui.mpage == 3u, p, g);   /* (LOAF BREAKER: COMP's and DUCK's timing, what DUCK ducks) */
            tab_pad(x, "FILTERS", ui.mpage == 4u, p, g);   /* (0.9.97, FLEXOR) */
        }
    } else if (ui.page == PG_SEQ || (ui.page == PG_GLOBAL && ui.gpage == GP_FILL)) {
        char pn[6] = "P";                /* LOAF BREAKER: the pattern, then SELECT's views (0.9.31, FLEXOR: FULL, DRUMS,
                                          * SETTINGS); the lane the keys edit in the header */
        uint32_t v = ui.page == PG_GLOBAL ? 2u : brk_view() ? 0u : 1u;
        int_text((int32_t)pat_cur() + 1, pn + 1);
        if (pat_next >= 0)
            text_cat(pn, ">");
        x = tab(x, pn, 0);
        x = tab(x, "DRUMS", v == 1u);
        tab(x, "GROOVE", v == 2u);
    } else if (ui.page == PG_FX && !IS_KFX()) {
        for (i = 0; i < fx_nslots(); i++)   /* (LOAF BREAKER: BEGINNER's two) */
            x = tab(x, SLOT_NUM[i], i == fx_foc());
        {                                /* (0.9.50, FLEXOR: the FX fader, MIX › SENDS K1 / LFO + K4, beside the slots) */
            char m[16] = "FX MIX ";
            pct_text(set.fx.wet, m + 7);
            x = cv_text(x + 2, 1, &FONT_T, m, set.fx.wet > 0.005f ? C_WHITE : C_AMB) + 6;
        }
        text_cat(part, fx_name(fx_foc()));
        if (ui.fx_page) {                /* "< MB COMP X-OVER >", "< FILTER MOD >" */
            text_cat(part, " ");
            text_cat(part, fx_part_name());
        }
        if (x + text_w(&FONT_T, part) + 16 > 236)
            part[0] = 0;
    } else if (ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX()) {   /* LOAF BREAKER: the KICK menu: its sections,
                                          * the part (if it fits) */
        if (kick_easy()) {               /* (LOAF BREAKER: BEGINNER's KICK: the sounds, SELECT going round them; its
                                          * pages are the foot's tabs, 0.230, FLEXOR) */
            for (i = 0; i < NDRUMS; i++)
                x = tab(x, DRUM_TAG[i], i == 0u);
            sel_hint = 1;
        } else {
            for (i = 0; i < KSECTS; i++)
                x = tab(x, KSECT_NAME[i], i == ui.ksect % KSECTS);
            kick_part_name(kick_part(), part);
        }
        if (x + text_w(&FONT_T, part) + 16 > 236)
            part[0] = 0;
    } else {                             /* SOUNDS: the drum, and its part */
        for (i = set.novice ? 0u : 1u; i < NDRUMS; i++)
            x = tab(x, DRUM_TAG[i], i == ui.einst);   /* (SN HH CP; BEGINNER: KICK first, SELECT round them) */
        if (set.novice)
            sel_hint = 1;
        else
            text_cat(part, PPAGE_NAME[perc_pg()]);
    }
#if LB_BIG
    lb_cap_part(ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX() ? "KICK" : ui.page == PG_PERC ? "DRUMS"
                : dom_name(), part);
#endif
    if (sel_hint)                        /* (LOAF BREAKER, 0.230: BEGINNER's sounds, SELECT goes round them) */
        cv_text(236 - text_w(&FONT_T, "SELECT: KICK SN HH CP"), 1, &FONT_T, "SELECT: KICK SN HH CP", C_DIM);
    if (part[0]) {                       /* "< PART >": ALGORITHM turns it */
        char t[24] = "< ";
        text_cat(t, part);
        text_cat(t, " >");
        cv_text(236 - text_w(&FONT_T, t), 1, &FONT_T, t, C_HI);
    }
    cv_blit(0, 30);                      /* (right under the header, on every page) */
}

/* the header, when a page opens or turns to another part: the button as printed and the part as its tab shows it
 * ("GLO PITCH", "EDIT KICK SUB FX", "FX SLOT 2 TREMOLO", "SEQ HAT", "ENV TAP TEMPO") */
static void page_name(char *t)           /* (TAWA: the page and its part, as the header names it; 48 bytes) */
{
    t[0] = 0;
    switch (ui.page) {
    case PG_HOME: text_cat(t, "PERFORM"); break;
    case PG_GEN: text_cat(t, "GENERATOR"); break;
    case PG_SYN: text_cat(t, "SYNTH "); text_cat(t, SYN_TAB[ui.stab % 3u]); break;
    case PG_VO: text_cat(t, "VOICE"); break;
    case PG_HSET: text_cat(t, "DISPLAY"); break;
    case PG_KEQ: text_cat(t, ui.keq_part ? "KICK EQ SHAPE" : "KICK EQ BANDS"); break;
    case PG_GLOBAL: text_cat(t, ui.gpage == GP_FILL ? "GROOVE" : GPART[ui.gpage % NGPART]); break;
    case PG_MIX: text_cat(t, ui.mpage == 4u ? "FILTERS" : ui.mpage == 3u ? "DYNAMICS" : ui.mpage == 2u ? "MASTER" : ui.mpage ? "ROUTING" : "LEVELS"); break;
    case PG_SEQ: text_cat(t, SEQ_BRK ? "SYNTH" : SEQ_LANE_NAME[ui.seq_lane % NSEQL]); break;
    case PG_TRACK: text_cat(t, TPART[ui.tpage % NTPART]); break;
    case PG_OVL: text_cat(t, ui.opage == 8u ? "REC KNOB ASSIGN" : ui.opage == 7u ? "REC BLACK" : ui.opage == 6u ? "MOTION SETTINGS" : ui.opage == 3u ? "KNOB ASSIGN" : ui.opage == 2u ? "SEL BLACK" : ui.opage == 1u ? "BLACK" : ui.opage % 9u ? OPAGE_NAME[ui.opage % 9u] : "EFFECTS"); break;   /* (LOAF BREAKER: its tabs;
                                          * 0.9.69: its first EFFECTS, not "ARP ARP") */
    case PG_FX:
        text_cat(t, IS_KFX() ? "KICK FX " : "SLOT ");
        int_text((int32_t)(fx_foc() % BRK_FX_SLOTS) + 1, t + (IS_KFX() ? 8 : 5));
        text_cat(t, " ");
        text_cat(t, fx_name(fx_foc()));
        if (ui.fx_page) {
            text_cat(t, " ");
            text_cat(t, fx_part_name());
        }
        break;
    case PG_KICK:
        text_cat(t, "KICK ");
        text_cat(t, KSECT_NAME[ui.ksect % KSECTS]);
        text_cat(t, " ");
        kick_part_name(kick_part(), t);
        break;
    default:
        text_cat(t, PERC_VOICE_NAME[ui.pvoice % PERC_VOICES]);
        text_cat(t, " ");
        text_cat(t, PPAGE_NAME[perc_pg()]);
        break;
    }
}
static void page_say(void)
{
    char t[48];                          /* (0.9.78: "KICK FX 1 MAGIC MBC X-OVER" is 26: 24 overflowed; app_say keeps 23) */
    page_name(t);
    app_say(dom_name(), t);
}

/* SEL held alone: its combinations, on the strip (FX page: its own two) */
static void draw_help(void)
{
    /* LOAF BREAKER TEST: above, SEL's combinations on any page; below, this page's own ("+": with SEL; on HOME and the
     * pages with no shortcuts of their own: SEL + K1..K4, the functions EDIT KICK's KNOBS gave them) */
    static const char *const G[8][2] = {{"+EDIT", "NEXT SOURCE"}, {"+SEQ", "COPY / PASTE"}, {"+ENV", "BUILD / DROP"},
                                        {"+ARP", "GROOVE"}, {"+REC", "CLEAR"}, {"+SAVE", "UNDO"}, {"+ALGO", "BASS SOUND"},
                                        {"+SELECT", "DRUM FILTER"}};   /* (LOAF BREAKER 0.201: SEL + a button, one
                                          * table: its domain's second function) */
    static const char *const P[10][4][2] = {
        {{"EDIT HELD", "BIG / CLASSIC VIEW"}, {"EDIT", "NEXT SOUND"}, {"PRESETS", "KICK 1-20"},
         {"SELECT", "NEXT SECTION"}},   /* (0.9.2: EDIT round the sounds (0.266), SELECT the sections (0.264)) */
        {{"EDIT HELD", "BIG / CLASSIC VIEW"}, {"EDIT", "NEXT SOUND"}, {"PRESETS", "MEMORY / INSTRUMENT"},
         {"SELECT", "NEXT DRUM"}},
        {{"SEQ + KEY 1-4", "COPY THE BAR THERE"}, {"SEQ + K1", "SHIFT THE LANE"}, {"SEQ + REC", "CLEAR THE DRUMS"},
         {"+ SAVE", "UNDO"}},
        {{"+ FX", "BYPASS SLOT"}, {"FX + ALGO", "MOVE SLOT"}, {"+ REC", "RESET EFFECT"}, {"PRESETS", "EFFECT TYPE"}},
        {{"+ PLAY", "START ITEM (TRACKS)"}, {"PLAY", "PLAY THE TRACK"}, {"PRESETS", "THE TRACK"},
         {"WHITE KEYS", "PATTERNS / TRACKS"}},
        {{"LFO + K1", "SYNTH LEVEL"}, {"LFO + K2", "KICK LEVEL"}, {"LFO + K3", "DRUMS LEVEL"}, {"LFO + K", "LEVELS ANYWHERE"}},
        {{"SETUP: K1", "BEGINNER / EXPERT"}, {"RESET", "ONE PART AT A TIME"}, {"RESET: ALL", "EVERYTHING, 15 TURNS"},
         {"SEL x2", "SEL LOCKED, LIT"}},
        {{"+ K1", ""}, {"+ K2", ""}, {"+ K3", ""}, {"+ K4", ""}},
        {{"ALGO", "THE BREAK"}, {"K1 - K3", "PITCH, GRAIN, SNAP"}, {"K4", "ITS LEVEL"}, {"+ EDIT", "THE KICK"}},
        {{"ARP", "FILL (LATCH: ON / OFF)"}, {"ALGO", "SEQ'S LANES"}, {"K1", "SWING"}, {"K2 - K4", "THE FILL"}}};
    uint32_t i, w = ui.page == PG_KICK ? 0u : ui.page == PG_PERC ? 1u : ui.page == PG_SEQ ? 2u : ui.page == PG_FX ? 3u
                    : ui.page == PG_TRACK ? 4u : ui.page == PG_MIX ? 5u : ui.page == PG_GLOBAL && ui.gpage == GP_FILL ? 9u : ui.page == PG_GLOBAL ? 6u : 7u;
    cv_begin(240, 52, C_BLACK);
    for (i = 0; i < 4u; i++) {           /* (SEL + a button: two columns) */
        cv_text(6, (int32_t)i * 13, &FONT_XS, G[i][0], C_HI);
        cv_text(46, (int32_t)i * 13, &FONT_XS, i != 3u ? G[i][1] : ui.page == PG_PERC ? "COPY DRUM"
                : ui.page == PG_KICK || ui.page == PG_KEQ || IS_KFX() ? "COPY KICK" : G[i][1], C_WHITE);
        cv_text(124, (int32_t)i * 13, &FONT_XS, G[i + 4u][0], C_HI);
        cv_text(170, (int32_t)i * 13, &FONT_XS, i == 2u && sel_bt_page() ? "BREAK TIME" : i == 0u
                ? (ui.page == PG_SEQ ? "CLEAR LANE" : ui.page == PG_FX || (ui.page == PG_KICK && ui.kpage == KP_FX)
                ? "RESET EFFECT"
                : "ON SEQ ONLY") : G[i + 4u][1], C_WHITE);
    }
    cv_blit(0, 88u);
    cv_begin(240, 52, C_BLACK);
    cv_rect(10, 0, 220, 1, C_LINE);      /* (this page's, under a line) */
    for (i = 0; i < 4u; i++) {
        const char *b = P[w][i][1];
        if (w == 7u)                     /* (the knobs: what KNOBS gave them) */
            b = SK_NAME[selk_fn(i)];
        if (w == 0u && i == 3u && ui.kpage == KP_FX) {
            cv_text(10, 3 + (int32_t)i * 12, &FONT_XS, "+ REC", C_HI);
            cv_text(104, 3 + (int32_t)i * 12, &FONT_XS, "RESET EFFECT", C_WHITE);
            continue;
        }
        cv_text(10, 3 + (int32_t)i * 12, &FONT_XS, P[w][i][0], C_HI);
        cv_text(104, 3 + (int32_t)i * 12, &FONT_XS, b, C_WHITE);
    }
    cv_blit(0, 140u);
}

/* (the knobs' arc, LOAF BREAKER TEST .. 0.9.81: the foot's cards' faders since, foot_card) */
static uint8_t foot_bip;                 /* (0.9.82: the last foot_norm's setting both ways, its fader from the middle:
                                          * the DJ filters) */
static float foot_norm(int i)            /* the page's knob i, 0..1, or -1 (no gauge) */
{
    foot_bip = 0u;
    if (ui.page == PG_HOME) {            /* (0.9.82, FLEXOR: the foot's cards a fader where it means something) */
        if (i < 2)
            return tf_norm(0, i);        /* (TEUF: ENERGY, ACID) */
        foot_bip = 1u;                   /* (the synths' and the drums' filters: LP left, HP right) */
        return 0.5f + 0.5f * brk_clampf(i == 2 ? set.fx.dj : (float)set.kick_dj * 0.01f, -1.0f, 1.0f);
    }
    if (ui.page == PG_GEN)
        return tf_norm(1, i);            /* (TEUF) */
    if (ui.page == PG_SYN) {
        foot_bip = (uint8_t)(ui.stab % 3u < 2u);
        return syn_norm(i);              /* (TAWA) */
    }
    if (ui.page == PG_VO) {
        foot_bip = (uint8_t)(i < 2);
        return vo_norm(i);
    }
    if (ui.page == PG_OVL && !ui.opage && i == 0)
        return (float)set.ovl_amt[ovl_last & 15u] * 0.01f;
    if (ui.page == PG_MIX && ui.mpage == 1u && i == 0)
        return set.fx.wet;
    if (ui.page == PG_MIX && ui.mpage == 4u && i == 2)   /* (0.9.97: FILTERS' RESO) */
        return (float)set2.freso * 0.01f;
    if (ui.page == PG_FX && !mb_detail(fx_foc()) && !x_detail(fx_foc())) {
        const brk_fxslot_t *sl = fx_sl(fx_foc());
        return sl->type ? (i == 3 ? sl->mix : sl->p[i & 3]) : -1.0f;
    }
    if (ui.page == PG_KICK && !ui.kclassic)
        return -1.0f;                    /* (the big view: its cards have their bars) */
    if (ui.page == PG_KICK)
        return kick_knob_f(i);
    if (ui.page == PG_MIX && !ui.mpage)
        return i == 0 ? (float)set.brk_level * 0.01f : i == 1 ? set.kick.volume : i == 2 ? set.perc.volume
               : -1.0f;
    return -1.0f;
}
/* the page's knob i (0..3) name, as the foot shows it (LOAF BREAKER 0.9.43: the editor's too) */
static const char *knob_name(int i)
{
    static const char *const KN[NPAGES][4] = {{"ENERGY", "ACID", "FILTER", "DRUM FLT"},   /* (TEUF) */
                                              {"MUTATION", "BASS", "KEY", "KICK VAR"},
                                              {"P1", "P2", "P3", "MIX"},
                                              {"CLOCK IN", "CLOCK OUT", "", "BPM FINE"},   /* (0.9.81: BPM FINE TUNE, the foot too narrow for it) */
                                              {"", "", "", ""},
#if LB_BIG
                                              {"SYNTH", "KICK", "PERC", ""},
#else
                                              {"SYNTH", "KICK", "PERC", "SPEAKER"},   /* (0.9.98) */
#endif
                                              {"SLICE", "PITCH", "HITS", "REVERSE"},
                                              {"", "", "", ""},
                                              {"KICK", "PUT", "LOOPS", ""},
                                              {"AMOUNT", "THRU", "", "LATCH"},   /* (0.9.50: K2 the effect's THRU, K3 RATE or SWEEP: below) */
                                              {"LOW", "MID", "HIGH", "MID FREQ"},
                                              {"", "WAVE TYPE", "WAVE ZOOM", ""},   /* (TEUF: VIEW, BREAK TIME gone) */
                                              {"", "", "", ""},   /* (TAWA: SYNTH, its part's: below) */
                                              {"TUNE", "FILTER", "ECHO", "LEVEL"},   /* (VOICE) */
};
    static const char *const KN_PITCH[4] = {"PITCH", "GRAIN", "SNAP", "LEVEL"};   /* (SOUNDS' BREAK) */
    static const char *const KN_GROOVE[4][4] = {{"FX", "DRUMS", "DUCKS", "ROLL"}, {"COMP", "RATIO", "DUCK", "MAX OUT"},
                                                {"C ATTACK", "C RELEASE", "D RELEASE", "DUCKS"},
                                                {"SYNTH FLT", "DRUM FLT", "RESO", "KICK SW"}};   /* (0.9.97: FILTERS) */
    static const char *const KN_MORE[3][4] = {{"BOUNCE", "KICK EQ", "MODE", "AUTO SAVE"},   /* SETUP (K2 WAVE ZOOM: HOME's
                                      * SETTINGS, 0.9.2) */
                                              {"EFFECT", "ON / OFF", "", ""},   /* (LOAF BREAKER: EFFECTS; K3 DRUM FILTER, K4 KICK
                                          * SWITCH until 0.9.96: MIX › FILTERS since, FLEXOR; */
                                              {"AMOUNT", "KICK", "DROP", "LENGTH"}};   /* FX SET) */
    static const char *const KN_TRK[6][4] = {{"TRACK", "FROM", "END", ""}, {"BUILD", "AFTER", "AUTO DROP", "CRASH"},
                                             {"STYLE", "SWEEP", "RISER", "GAP"}, {"", "RESET", "", "WHAT"},
                                             {"SYNTH", "ROLL FROM", "GAP KEEPS", ""},   /* (0.9.58: K3 GAP KEEPS) */
                                             {"DROP", "BUILD", "STYLE", "AFTER"}};   /* (0.9.58: DROPS) */   /* (0.9.50: SONG › BREAK) */
    static const char *const KN_FILL[4] = {"SWING", "", "FOLLOW", ""};   /* (LOAF BREAKER: GROOVE; 0.244 FILL gone) */
    static const char *const KN_BK[3][4] = {{"PRESET", "KEY", "EFFECT", ""}, {"", "KEY", "SEL +", "REC MODE"},
                                              {"", "KEY", "KIND", "VALUE"}};   /* (ARP's
                                      * BLACK KEYS, MORE) */
    static const char *const KN_LIGHTS[4] = {"GLOW", "PULSE", "PULSE ON", "STYLE"};   /* (0.9.57: SYSTEM › LIGHTS) */
    static const char *const AS_KNOB[2][4] = {{"SEL+K1", "SEL+K2", "SEL+K3", "SEL+K4"}, {"REC+K1", "REC+K2", "REC+K3", "REC+K4"}};
    static const char *const KN_RB[4] = {"", "KEY", "REC +", ""};   /* (0.9.93: REC BLK) */
    const char *name = ui.page == PG_OVL && ui.opage == 6u ? MS_KNOB[i] : ui.page == PG_OVL && ui.opage == 5u ? MO_KNOB[i] : ui.page == PG_OVL && (ui.opage == 3u || ui.opage == 8u) ? AS_KNOB[ui.opage == 8u][i] : ui.page == PG_OVL && ui.opage == 7u ? KN_RB[i] : ui.page == PG_OVL && ui.opage ? KN_BK[(ui.opage - 1u) % 2u][i] :
                       ui.page == PG_GLOBAL && ui.gpage == GP_FILL ? KN_FILL[i] : ui.page == PG_GLOBAL &&
                       ui.gpage == GP_LIGHTS ? KN_LIGHTS[i] : RST_ON ? KN_TRK[3][i] : ui.page == PG_TRACK &&
                       ui.tpage ? KN_TRK[ui.tpage == 7u ? 5u : ui.tpage == 4u ? 2u : (ui.tpage - 1u) & 1u][i] : ui.page == PG_GLOBAL &&
                       ui.gpage >= 2u ? KN_MORE[(ui.gpage - 2u) % 3u][i] : ui.page == PG_GLOBAL && ui.gpage
                       ? KN_PITCH[i] : ui.page == PG_MIX && ui.mpage
                       ? KN_GROOVE[ui.mpage >= 4u ? 3u : ui.mpage == 3u ? 2u : ui.mpage == 2u][i] : KN[ui.page][i];
    if (ui.page == PG_OVL && !ui.opage && i == 2)
        name = ovl_time_kind(ovl_last) == 1 ? "RATE" : ovl_time_kind(ovl_last) == 2 ? "SWEEP" : "";
    if (ui.page == PG_OVL && !ui.opage && i == 3 && ovl_last == OV_RISE)
        name = "RETURN";                 /* (0.9.95: RISE's sweep back, no LATCH) */
    if (ui.page == PG_OVL && ui.opage == 1u && i == 3 && bk_fn(ui.bk_sel) == BKF_ARP)
        name = "ARP FX";                 /* (0.9.45: BLACK KEYS, an ARP key's own effect) */
    if (ui.page == PG_TRACK && !ui.tpage && !RST_ON && i >= 2 && trk_now()->it[ui.trk_cur % TRK_ITEMS] == TI_DROP)
        name = i == 2 ? "STUTTER" : "GAP KEEPS";   /* (0.9.26: a DROP item's K3, K4) */
    if (ui.page == PG_SYN)
        name = SYN_KN[ui.stab % 3u][i & 3];
    if (ui.page == PG_FX)            /* the focused slot's effect: its settings, then MIX */
        name = fx_param_name(ui.fx_focus, (int)i);
    else if (ui.page == PG_KICK)
        name = kick_knob_name((int)i);
    else if (ui.page == PG_PERC)
        name = perc_kname(ui.pvoice, perc_pg(), (int)i);
    else if (ui.page == PG_KEQ)
        name = KEQ_NAME[ui.keq_part & 1u][i];
    else if (ui.page == PG_SEQ && SEQ_BRK)
        name = i == 3 ? "STEPS" : "";   /* (LOAF BREAKER, 0.234: BREAK, K4 its rows shown) */
    else if (ui.page == PG_SEQ && ui.seq_lane >= SL_KICK) {
        static const char *const KN_LANE[2][4] = {{"FILL", "SOUND", "CLR / 4X4", "LENGTH"},
                                                  {"NOTE", "HITS", "COND", "NUDGE"}};   /* (LOAF BREAKER: a
                                      * step held, its own; K2 what the lane plays: KICK, the drum's SOUND) */
        name = KN_LANE[ui.note_key != 0u][i];
        if (ui.note_key && i == 0 && sl_drum(ui.seq_lane) == DR_HAT)
            name = "HH / OH";            /* (0.9.97: the hat's step closed or open) */
        if (!ui.note_key && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
        if (set.novice)              /* (LOAF BREAKER: BEGINNER, no step menu) */
            name = KN_LANE[0][i];
        if (set.novice && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
    }
    if (ui.page == PG_GLOBAL && !ui.gpage && i == 2 && !set.novice)
        name = "METER";              /* (LOAF BREAKER, 0.213: SYSTEM › MIDI K3, EXPERT only) */
    return name ? name : "";
}
/* the foot: the pads, then the page and its knobs with their values */
static int edit_page(void)              /* (0.9.82, FLEXOR: the KICK menu and the drums' big view: no black keys' row;
                                          * the foot their cards, unless a key or SEL is held: their knobs then) */
{
    return (ui.page == PG_KICK && !ui.kclassic) || (ui.page == PG_PERC && ui.pbig);
}
/* LOAF BREAKER (0.9.82, FLEXOR: "ces fameux carrés ... sur les autres pages si ils prennent pas plus de place ... un
 * fader sur l'avancée de certains paramètres quand c'est pertinent, et quand ça ne l'est pas, garder le carré sans la
 * barre"): each knob of the foot a card under the black keys' row, its name, its value, and a fader where the setting
 * has a travel (foot_norm, sk_norm >= 0; a list, a mode, a preset: none). The arc beside the value before */
static void foot_card(uint32_t i, const char *name, uint16_t ncol, const char *v, float norm, int bip)
{
    int32_t x = 2 + (int32_t)i * 60;
    cv_rect(x, 15, 56, 33, C_BLOCK);     /* (0.9.83, FLEXOR: a few pixels more, the value off its fader) */
    rot_edge(x, 15, 56, 33);             /* (TAWA: the bark's edges eaten) */
    if (name[0])
        cv_text(x + 3, 15, &FONT_T, name, ncol);
    if (v[0]) {
        if (text_w(&FONT_XS, v) > 51)    /* (a value wider than its card: the smaller letters, 0.238) */
            cv_text(x + 1, 29, &FONT_T, v, C_WHITE);
        else
            cv_text(x + 3, 27, &FONT_XS, v, C_WHITE);
    }
    if (norm >= 0.0f) {
        int32_t w = (int32_t)(50.0f * brk_clampf(norm, 0.0f, 1.0f) + 0.5f);
        cv_rect(x + 3, 44, 50, 2, ART_PAL[A_BLOOD0]);
        if (bip) {                       /* (both ways: from the middle, its notch) */
            cv_rect(x + 3 + (w < 25 ? w : 25), 44, w < 25 ? 25 - w : w - 25, 2, C_HI);
            cv_rect(x + 27, 43, 2, 4, C_GRAY);
        } else
            cv_rect(x + 3, 44, w, 2, C_HI);
    }
}
static void draw_foot(const brk_status_t *st)
{
    uint32_t i;
    char t[16];
    int ed = edit_page();
    draw_tabs();
    if (ed && !ui.sel_foot && ui.shown < 0 && !ui.x2_focus && !ui.kil_focus) {
        if (ui.page == PG_KICK)          /* (the part's knobs: its cards, as large as they were) */
            kick_cards();
        else
            perc_cards();
        return;
    }
    {                                    /* (0.9.86, FLEXOR: SEQ, no black keys' row: its cards alone, 34 rows from y 206,
                                          * the grid down to 205) */
        int sq = ui.page == PG_SEQ;
        cv_begin(240, sq ? 34u : 48u, C_BLACK);
        if (sq)
            cv_oy = -15;
        else if (ed)
            cv_oy = -8;                  /* (a key or SEL held: its knobs, no keys' row) */
        if (sq)
            ed = 1;                      /* (no keys' row below) */
    }
    if (!ed)                             /* (TAWA: the black keys on a bruise) */
        cv_rect(0, 0, 240, 14, ART_PAL[A_BRUISE]);
    for (i = 0; !ed && i < 11u; i++) {   /* (LOAF BREAKER: each key's function, the layout's) */
        uint32_t f = bk_fn_shown(i);
        int on = f == BKF_ARP ? arpk_on(i) : bkf_lit(f, st);
        int32_t x = 2 + (int32_t)i * 21;
        if (on)
            cv_rect(x, 0, 20, 14, C_HI);
        cv_text(x + (20 - text_w(&FONT_T, BKF_NAME[f])) / 2, 1, &FONT_T, BKF_NAME[f], on ? ART_PAL[A_BLOOD1] : C_WHITE);
    }
    for (i = 0; i < 4u; i++) {
        const char *name = knob_name((int)i);
        if (ui.sel_foot == 2u && reck_fn(i)) {   /* (0.9.93: REC + K1-K4: those given a function; the others the
                                          * page's, below) */
            selk_value(reck_fn(i) - 1u, 0, t);
            foot_card(i, SK_NAME[(reck_fn(i) - 1u) % SK_N], C_HI, t, sk_norm(reck_fn(i) - 1u, 0), 0);
            continue;
        }
        if (ui.sel_foot == 1u) {         /* LOAF BREAKER (0.258, FLEXOR): SEL held or locked (SEL x2): the knobs are
                                          * SEL + K1-K4's, their functions (EDIT KICK › KNOBS) and their values */
            selk_value(selk_fn(i), 0, t);
            foot_card(i, SK_NAME[selk_fn(i)], C_AMB, t, sk_norm(selk_fn(i), 0), 0);
            continue;
        }
        if (ui.shown >= 100 && set.novice) {
            foot_card(i, "", C_GRAY, "", -1.0f, 0);   /* (LOAF BREAKER: BEGINNER, a key held: no knob) */
            continue;
        }
        if (ui.x2_focus && i == 0u && ui.shown < 100) {   /* (0.9.48: X2 held: K1 its LATCH) */
            foot_card(0u, "LATCH", C_HI, set.half_mt_off & (8u << ((ui.x2_focus - 1u) % 3u)) ? "OFF" : "ON", -1.0f, 0);
            continue;
        }
        if (ui.kil_focus && i < 2u && ui.shown < 100) {   /* LOAF BREAKER: KIL held: K1 its LATCH, K2 MUTES (0.9.85) */
            foot_card(i, i ? "MUTES" : "LATCH", C_HI, i ? KIL_NAME[kil_what()] : set.half_mt_off & 4u ? "ON" : "OFF", -1.0f, 0);
            continue;
        }
        if (ui.shown >= 0) {             /* a pad held: its own settings */
            name = pad_knob_name(ui.shown, (int)i);
            t[0] = 0;
            if (name)
                pad_knob_value(ui.shown, (int)i, t);
            foot_card(i, name ? name : "", C_HI, t, -1.0f, 0);
            continue;
        }
        if (!trk_knob_ok((int)i) || !glo_knob_ok((int)i)) {   /* (LOAF BREAKER: BEGINNER, a knob it leaves out: blank) */
            foot_card(i, "", C_GRAY, "", -1.0f, 0);
            continue;
        }
        knob_value((int)i, t);
        {
            float nv = name[0] ? foot_norm((int)i) : -1.0f;
            foot_card(i, name, ui.page == PG_FX ? (fx_sl(fx_foc())->on ? C_HI : C_DIM) : C_GRAY, t, nv, foot_bip);
        }
    }
    cv_oy = 0;
    cv_blit(0, ui.page == PG_SEQ ? 206u : 192u);
}

void app_ui_init(void)
{
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG
    if (!rl_ok())                        /* (0.9.93: the simulator's scenarios, on FLEXOR LAYOUT, written with REC
                                          * recording: REC MODE CLASSIC there unless one sets it) */
        (void)rl_at(0u);
#endif
    flexor_lay_fix(0);                   /* (0.9.58: FLEXOR LAYOUT's key 5 RISE, once) */
    ab_take();                           /* (LOAF BREAKER: TOOLS' A/B: the kick as it was saved) */
    ui.kpreset = (uint8_t)kpre_mem(set.kslot);   /* (0.9.2: the PRESET page names the kick's own) */
    ui.blocks = (uint8_t)(set.bkeys.bk[BK_VIEW] & 1u);   /* (0.9.2: HOME's VIEW as it was left) */
    ui.ksect = 0u;                       /* (LOAF BREAKER, 0.253, FLEXOR: the KICK menu opens on ATTACK's PRESET, the
                                          * built-in kicks first; 0.205-0.252 on BODY, its MIX) */
#if CH_LOGO
    if (splash_t <= 1u)                  /* LOAF BREAKER: the splash stays (no clock when it was drawn: from now) */
        splash_t = plat_ms() | 1u;
#else
    lcd_fill(0, 0, 240, 240, C_BLACK);
#endif
    ui.last_step = ui.last_slice = -2;
    ui.intro = 1u;                       /* the start screen first */
    ui.intro_t0 = plat_ms();
    ui.idle_t = ui.intro_t0;
    ui.intro_drawn = 0u;
    ui.touched = 0u;
    ui.pad_focus = -1;
    ui.shown = -1;
    ui.redraw = RG_HEAD;
}

void app_frame(void)
{
    brk_status_t st;
    const brk_break_t *b;
    uint32_t now = plat_ms(), hdr;
    spk_poll();                          /* (0.9.98: MIX › LEVELS K4 SPEAKER) */
    if (park.on && !playing_now() && !wiped)   /* (0.9.99: a group left changed while playing, written once stopped) */
        (void)park_save();
    input();
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the lights, the still screen; nothing else) */
        leds();
        if (!ctl.drawn) {
            ctl.drawn = 1u;
            ctl_draw();
        }
        return;
    }
    wipe_step();                         /* (LOAF BREAKER, 0.263: WIPE MEMORY, a sector a frame) */
    {                                    /* LOAF BREAKER TEST: GLO MORE's METER: the audio's load (average and peak, % of
                                          * its block), the strips sent to the screen and the passes, a second's worth */
        static uint32_t m_t, m_frames, m_blits, m_sum, m_n, m_pk;
        uint32_t c = plat_cpu_pct();
        m_frames++;
        m_sum += c;
        m_n++;
        m_pk = c > m_pk ? c : m_pk;
        if (now - m_t >= 1000u) {
            if (ui.meter_on && m_n) {
                char a[24] = "CPU ", v[24] = "IMG ", n[8];
                int_text((int32_t)(m_sum / m_n), n);
                text_cat(a, n);
                text_cat(a, "% PK ");
                int_text((int32_t)m_pk, n);
                text_cat(a, n);
                text_cat(a, "%");
                int_text((int32_t)(ui_blits - m_blits), n);
                text_cat(v, n);
                text_cat(v, " FR ");
                int_text((int32_t)m_frames, n);
                text_cat(v, n);
                app_say(a, v);
            }
            m_t = now;
            m_frames = m_sum = m_n = m_pk = 0u;
            m_blits = ui_blits;
        }
    }
    break_poll();
    tf_poll();                           /* (TEUF: the music's life on the bars, its sound to the engine) */
    if (splash_t) {                      /* LOAF BREAKER: the splash 1.5 s, then the start screen from its start */
        if (now - splash_t < 1500u) {
            static uint32_t gl_drawn;    /* (the glitch, settling in the first 700 ms, a frame each 40 ms) */
            if (now - splash_t < 760u && now - gl_drawn >= 40u) {
                gl_drawn = now;
                splash_glitch(now - splash_t);
            }
            ui.touched = 0u;
            return;
        }
        splash_t = 0u;
        ui.intro_t0 = now;
        ui.intro_drawn = 0u;
        ui.redraw = RG_ALL;
    }
    if (ui.touched)                      /* (the time itself: "now | 1" was a millisecond ahead half the time, and
                                          * now - idle_t then wrapped round to the demo at once) */
        ui.idle_t = now;
    leds();
    if (ui.intro) {                      /* any key or button opens the slicer (PLAY also starts the break) */
        if (ui.touched || now - ui.intro_t0 > 16u * INTRO_STEP + INTRO_HOLD)
            intro_end();
        else {
            intro_draw(now);
            return;
        }
    }
    if ((ui.page == PG_TRACK) != (ui.drawn_page == PG_TRACK)) {   /* into or out of ENV: the whole screen again */
        lcd_fill(0, 44, 240, 148, C_BLACK);
        ui.redraw = RG_ALL;
    }
    ui.drawn_page = ui.page;
    {                                    /* LOAF BREAKER TEST: BUILD's TEMPO RISE: the tempo up with the build, back at
                                          * the drop (not while following a clock) */
        static uint8_t ramped;
        if (build_p >= 0.0f && set.drop_accel && !ext_active()) {
            brk_tempo((float)set.tempo_x10 * 0.1f * (1.0f + (float)set.drop_accel * 0.01f * build_p));
            ramped = 1u;
        } else if (ramped) {
            ramped = 0u;
            if (!ext_active())
                brk_tempo((float)set.tempo_x10 * 0.1f);
        }
    }
    if (build_p >= 0.0f && now - ui.build_said >= 250u) {   /* LOAF BREAKER: the build, how far */
        char t[8];
        ui.build_said = now;
        int_text((int32_t)(build_p * 100.0f + 0.5f), t);
        text_cat(t, "%");
        app_say("BUILD", t);
    }
    {                                    /* LOAF BREAKER: a build begun: its own kick (DROP's PRESETS, a track's DROP
                                          * item's K1), the one before back at the drop (or stopped) */
        static int b_was;
        int b = build_p >= 0.0f;
        if (b && !b_was && drop_kick_want && drop_kick_want <= KICK_MEMS &&
            drop_kick_want - 1u != set.kslot % KICK_MEMS) {
            drop_kick_back = (uint8_t)(set.kslot % KICK_MEMS + 1u);
            kick_mem_go(drop_kick_want - 1u);
        }
        b_was = b;
        if (drop_kick_back && !playing_now()) {   /* (LOAF BREAKER, 0.211: st is filled further down: it was read
                                          * before it, the build's kick sometimes back at once) */
            kick_mem_go(drop_kick_back - 1u);
            drop_kick_back = drop_kick_want = 0u;
        }
    }
    if (drop_n != ui.drop_seen) {        /* LOAF BREAKER: a DROP: the screen's flash, 0.9 s; the next pattern (its
                                          * drums already playing: the render took them at the drop) */
        ui.drop_seen = drop_n;
        ui.drop_t = now | 1u;
        if (ui.drop_pat < NPAT_ALL) {    /* (LOAF BREAKER: from another group: in now, from its objects) */
            if (pat_go(ui.drop_pat)) {
                pat_next = -1;
                pat_apply();
                set_dirty = 1u;
            }
            ui.drop_pat = 0xFFu;
        }
        if (drop_kick_back) {            /* (LOAF BREAKER: the kick from before the build back; the pattern dropped
                                          * into's own, a track's, after it) */
            kick_mem_go(drop_kick_back - 1u);
            drop_kick_back = 0u;
        }
        drop_kick_want = 0u;
        track_dropped();                 /* (a track: on from there) */
    }
    if (ui.drop_t && now - ui.drop_t > 900u)   /* (LOAF BREAKER: the drop: the lights strobe 0.9 s, the screen as it
                                          * is: no flash screen) */
        ui.drop_t = 0u;
    if (ui.lobo_t) {                     /* RESET ALL's screen: 3 s, or until a key or button (after its own turn) */
        if (now - ui.lobo_t > 3000u || (ui.touched && now - ui.lobo_t > 500u)) {
            ui.lobo_t = 0u;
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = RG_ALL;
        } else {
            ui.touched = 0u;
            return;
        }
    }
    ui.touched = 0u;
    brk_status(&st);
    b = brk_get_break();
    {                                    /* LOAF BREAKER: AUTO SAVE. A change waits a minute, then is saved once PLAY
                                          * has been stopped 20 s (a flash write stalls the sound: never while playing;
                                          * 0.9.26, FLEXOR: 10 s after the sound's end came too soon; touching the FM-1
                                          * meanwhile holds nothing: "aucun problème tant que play est arrêté depuis 20
                                          * sec") */
#define AS_REST 20000u                   /* (AUTO SAVE: stopped this long first) */
        static uint32_t dirty_t, stop_t; /* (stop_t: when the break last played) */
        if (st.playing || !stop_t)
            stop_t = now | 1u;
        out_sound = 0u;
        if (!set_dirty || !set.auto_save || wiped || wipe_at)
            dirty_t = 0u;
        else if (!dirty_t)
            dirty_t = now | 1u;
        else if (now - dirty_t >= 60000u && !st.playing && now - stop_t >= AS_REST && !ui.lobo_t) {
            int ok = store_all();
            set_dirty = 0u;
            dirty_t = 0u;
            app_say("AUTO SAVE", ok ? "DONE" : "FAILED");
        }
    }
    {                                    /* LOAF BREAKER: the battery's level, looked at every 2 s (the header) */
        static uint32_t bat_t;
        static int bat_seen = -2;
        if (now - bat_t >= 2000u) {
            int bat = plat_battery();
            bat_t = now;
            if (bat != bat_seen) {
                bat_seen = bat;
                ui.redraw |= RG_HEAD;
            }
        }
    }
    track_poll(&st);                     /* LOAF BREAKER: a track playing: its next item */
    {                                    /* LOAF BREAKER: a STUTTER build: the break rolled, 8ths, 16ths, then 32nds,
                                          * let go at the drop */
        static uint8_t tape;             /* (TAWA: a TAPE STOP build: the VINYL BREAK held over its last half bar) */
        float q = build_p;
        int want = build_p >= 0.0f && build_len && b_stut
                   ? (q < 0.5f ? PAD_ROLL8 : q < 0.8f ? PAD_ROLL16 : PAD_ROLL32) : -1;
        int tw = build_p >= 0.0f && build_len && b_style == DS_TAPE && !build_hold && !drop_soon &&
                 (ui.drop_early || build_p * (float)build_len >= (float)build_len - 8.0f);
        if (want != build_stut) {
            if (build_stut >= 0)
                brk_pad(build_stut, 0);
            if (want >= 0)
                brk_pad(want, 1);
            build_stut = (int8_t)want;
        }
        if (tw != (int)tape) {
            brk_pad(PAD_TAPESTOP, tw);
            tape = (uint8_t)tw;
        }
    }
    {                                    /* LOAF BREAKER: PERFORM and GENERATOR show the CDJ view (the default);
                                          * HOME held 0.35 s there: the slice blocks instead, held again: the CDJ
                                          * view (HOME's next part not taken); ~30 times a second (0.254) */
        int home = HOME_PG(ui.page);
        if (!(ui.btn & 1u << B_HOME))
            ui.cdj_skip = 0u;
        ui.blocks = 0u;                  /* (TEUF: the waveform always; HOME held's SLICES, the break's, gone) */
        ui.cdj = (uint8_t)(home && ui.page != PG_HSET && ui.page != PG_VO && !ui.blocks);   /* (TAWA: VOICE its own) */
        if (ui.cdj && now - ui.panel_drawn >= 33u) {   /* (about 30 times a second: 0.178-0.253 20, FLEXOR 0.254: 30
                                          * again, smoother) */
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (pat_next >= 0 && (!st.playing || (st.step >= 0 && (st.half >= 0 ? st.step % 16 == 15   /* (a split's half alone,
                                          * 0.9.71) */
                                                          : (uint32_t)st.step + 1u >= pat_len())))) {
        int ok = pat_go((uint32_t)pat_next);   /* the pattern picked: in for the loop's next round (its last step
                                          * plays; LOAF BREAKER: another group's, read in now; refused: this one's
                                          * changes not saved, playing) */
        pat_next = -1;
        if (ok) {
            if (st.playing)
                brk_rewind();            /* LOAF BREAKER: from its step 1 and the drums' first bar, whatever the
                                          * lengths were */
            pat_apply();
            set_dirty = 1u;
        }
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
    if (st.step != ui.last_step || st.slice != ui.last_slice) {   /* the playhead moved */
        ui.last_step = st.step;
        ui.last_slice = st.slice;
        ui.redraw |= RG_WAVE | RG_BLOCKS;
    }
    if (ui.keys != ui.last_keys) {
        ui.last_keys = ui.keys;
        ui.redraw |= RG_BLOCKS;
    }
    scope_on = (uint8_t)((HOME_PG(ui.page) && ui.page != PG_VO) || ui.page == PG_KICK ||
                         (ed_live_t && plat_ms() - ed_live_t < 1500u));   /* (0.9.43: the editor's LIVE view) */   /* (LOAF BREAKER: the
                                          * scrolling wave's work in the render, only where it shows) */
    if (ui.page == PG_GLOBAL && now - ui.panel_drawn >= (ui.gpage == GP_LIGHTS || !ui.gpage ? 50u : 200u))   /* the GLOBAL page's
                                          * panel: five times a second (LIGHTS, MIDI's metronome: twenty, 0.9.83) */
        ui.redraw |= RG_BLOCKS;
    if (ui.page == PG_TRACK && ui.tpage == 1u) {   /* LOAF BREAKER: PLAY's radio: the needle glides, PRESS PLAY blinks */
        float want = (float)(set.trk % NTRACKS), d = want - ui.radio;
        if (d > 0.01f || d < -0.01f || now - ui.panel_drawn >= 100u) {
            ui.radio += d * 0.35f;
            if (d < 0.01f && d > -0.01f)
                ui.radio = want;
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (ui.page == PG_MIX && ui.mpage == 2u &&
        set.comp && now - ui.panel_drawn >= 50u) {   /* (COMP's reduction moving) */
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
    }
    if (ui.page == PG_MIX && now - ui.mix_drawn >= 50u)   /* the MIXER's meters: about 20 times a second (TEST: was 30) */
        ui.redraw |= RG_BLOCKS;
    brk_fx_watch(ui.page == PG_FX ? fx_foc() : BRK_FX_ALL);   /* (the engine meters that slot alone) */
    {                                    /* the overload guard shed a slot: say so */
        static uint32_t shed_seen;
        uint32_t sh = brk_fx_shed();
        if (sh > shed_seen) {            /* (LOAF BREAKER, 0.226: said as it is: a slot bypassed, or none to) */
            uint32_t k, on = 0u;
            for (k = 0; k < BRK_FX_SLOTS; k++)
                on |= set.fx.slot[k].on;
            app_say("OVERLOAD", on ? "FX SLOT BYPASSED" : "CPU FULL: FEWER SOUNDS");
        }
        shed_seen = sh;
    }
    if (ui.page == PG_FX && fx_sl(fx_foc())->type != FXT_EMPTY && now - ui.panel_drawn >= 66u)
        ui.redraw |= RG_BLOCKS;          /* an effect focused: its picture and meters, about 15 times a second */
    if (foot_dirty) {
        foot_dirty = 0u;
        ui.redraw |= RG_FOOT;
    }
    {                                    /* the strip: a held key's loop, a held pad's animation, or the blocks */
        int16_t want = -1;
        if (ui.help)                     /* SEL held: its combinations */
            want = -2;
        else if (ui.pad_focus >= 0)
            want = ui.pad_focus;
        if (want != ui.shown) {
            if ((want >= 0) != (ui.shown >= 0) || want < -1 || ui.shown < -1)
                lcd_fill(0, 86, 240, 106, C_BLACK);
            if (ui.shown == PAD_TAPESTOP)
                ui.redraw |= RG_WAVE;    /* (the platter gone: the wave back) */
            ui.shown = want;
            ui.redraw |= RG_FOOT | (want != -1 ? RG_FX : RG_BLOCKS);
        }
    }
    if (ui.shown != -1) {                /* the animation runs at about 30 frames a second (the help card stays) */
        if (ui.shown == PAD_TAPESTOP)
            ui.reel += 0.06f * st.tape;
        if (ui.shown >= 0 && now - ui.fx_drawn >= 33u)
            ui.redraw |= RG_FX;
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.258): SEL held a moment (not a click) or locked: the foot
                                          * shows SEL + K1-K4; let go, the page's again */
        uint8_t sf = (uint8_t)((ui.sel_lock || (ui.sel_raw && now - ui.sel_t >= 300u)) && !bk_knobs_held());
        if (!sf && (rm_lock || (rm_hold && now - rm_t >= 300u)) && rec_bk() && !bk_knobs_held())
            sf = 2u;                     /* (0.9.93: REC held a moment or locked: the foot shows REC + K1-K4) */   /* (0.9.57,
                                          * FLEXOR: a black key held with SEL: its own knobs shown and turned) */
        if (sf != ui.sel_foot) {
            ui.sel_foot = sf;
            ui.redraw |= RG_FOOT;
        }
    }
    if (st.pads != ui.last_pads) {
        ui.last_pads = st.pads;
        ui.redraw |= RG_FOOT;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0u;
        ui.redraw |= RG_HEAD;
    }
    /* the header's own state: playing, the tempo, the break */
    if (!st.playing)
        ui.seq_manual = 0u;
    if (ui.page == PG_SEQ && st.playing && !ui.seq_manual && !ui.note_key && !SEQ_BRK && !(bk_seq() & 1u)) {   /* LOAF BREAKER: a lane of 32 or 64
                                          * steps: the keys show the bar playing (ALGORITHM, SEQ again: not, until
                                          * stopped) */
        const pat_t *p = &pats.p[set.pattern % NPAT];
        uint32_t sl = ui.seq_lane % NSEQL, n = lane_len(p, sl) / 16u, bar, want;
        bar = sl < SL_KICK ? (st.step >= 16 ? 1u : 0u) : st.bar64 >= 0 ? (uint32_t)(st.bar64 >> 4) % n : 0u;
        want = sl - SL_BAR[sl] + bar;
        if (n > 1u && want != sl && want < NSEQL && (want >= SL_KICK || brk_shown(want))) {   /* (0.234: not onto a
                                          * break row hidden) */
            ui.seq_lane = (uint8_t)want;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    if (ui.rst_done && !rst_cool()) {    /* LOAF BREAKER: RESET's 3 s at rest over: its picture as it was */
        ui.rst_done = 0u;
        if (RST_ON)
            ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    mo_frame(&st);                       /* (0.9.85: the pattern's MOTION, a step at a time) */
    kv_poll();                           /* (0.9.83: the kick's and the drums' pictures, a slice further a frame) */
    pw_poll();
    if (ui.page == PG_KICK && !ui.kclassic && kscope_hit && now - ui.kscope_drawn >= 200u && st.playing) {
        ui.kscope_drawn = now;           /* (TEST: the KICK menu's live kick, redrawn as it sounds) */
        ui.redraw |= RG_BLOCKS;
    }
    if (ui.rst_n && now - ui.rst_arm >= 2000u) {   /* (LOAF BREAKER: RESET's clicks let go: counted from 0 again) */
        ui.rst_n = 0u;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if (ui.rst_ask && (now - ui.rst_ask >= RST_ASK_MS || !RST_ON)) {   /* (0.239: GLO not pressed in time, or the page
                                          * left: nothing reset) */
        ui.rst_ask = 0u;
        app_say("RESET", "CANCELLED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    {                                    /* (LOAF BREAKER: a screen effect's moment on a kick or the drop: the whole
                                          * screen redrawn as it starts and as it ends) */
        static int sfx_was;
        int l = (set.sfx_on ? sfx_live(now) : 0) | meat_live(now);   /* (TEUF: CHAIR's zoom on the kick too) */
        if (l != sfx_was) {
            sfx_was = l;
            ui.redraw = RG_ALL;
        }
    }
    if (ui.aud_t && now - ui.aud_t >= 160u) {   /* (LOAF BREAKER: a drum played on its key: its card lit, then not) */
        ui.aud_t = 0u;
        ui.redraw |= RG_BLOCKS;
    }
    if (ui.page == PG_VO) {              /* (TAWA: VOICE: the one speaking, how far) */
        static uint32_t seen, drawn;
        uint32_t v = tv_playing() << 8 | vo_rev;
        if (v != seen && now - drawn >= 50u) {
            seen = v;
            drawn = now;
            ui.redraw |= RG_BLOCKS;
        }
    }
    if (kick_hit_n != ui.kick_seen) {    /* (TEST: the kick's flash) */
        ui.kick_seen = kick_hit_n;
        ui.kick_t = now;
    }
    hdr = (uint32_t)st.playing | (uint32_t)set.tempo_x10 << 1 | (uint32_t)set.brk << 13 | (b ? 1u : 0u) << 20 |
          (uint32_t)ext_active() << 21 | (uint32_t)set.pattern << 22 | (uint32_t)ui.rec << 26 |
          (uint32_t)(pat_next >= 0) << 27 | (uint32_t)(now - ui.kick_t < 90u) << 28 |
          (uint32_t)(st.bar16 >= 0 ? (st.bar16 >> 2) & 3 : 0) << 29 | (uint32_t)(st.bar16 >= 0 && !(st.bar16 & 3)) << 31;
    if (hdr != ui.last_hdr) {
        ui.last_hdr = hdr;
        ui.redraw |= RG_HEAD;
    }
    if (ui.redraw & RG_HEAD)
        draw_head(&st, b, now);
    if (ui.meter_x > 0 && now - ui.meter_drawn >= 33u) {   /* the level meter, about 30 times a second */
        draw_meter();
        ui.meter_drawn = now;
    }
    {                                    /* LOAF BREAKER: SEQ left, its grid's top goes: the waveform back */
        static uint8_t last_page;
        if (ui.page != last_page && (last_page == PG_SEQ || last_page == PG_KICK || last_page == PG_GLOBAL))
                                         /* (and the KICK menu's picture, GLOBAL's top) */
            ui.redraw |= RG_WAVE;
        last_page = ui.page;
    }
    {                                    /* LOAF BREAKER: the screen's rows known (rows_send) forgotten on a whole redraw
                                          * and every 2 s, whatever else drew on it then shown right again */
        static uint32_t forget_t;
        if ((ui.redraw & RG_ALL) == RG_ALL || now - forget_t >= 2000u) {
            rows_forget(0u, 240u);
            forget_t = now;
        }
    }
    if (ui.shown != -1)                  /* (0.9.86, FLEXOR: "utiliser des touches noires par dessus la waveform, les eq,
                                          * ou le xsub fait un flickering bizarre": a black key's picture (or a key's, the
                                          * help) holds the strip; the page's own, asked for since (the kick's picture a
                                          * slice at a time, its live scope every 200 ms), waits until it is let go, not
                                          * drawn over it a frame in two) */
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    if (!ui.redraw)
        return;
    if (ui.redraw & RG_WAVE && ui.page != PG_TRACK && ui.page != PG_SEQ && ui.page != PG_GLOBAL &&
        ui.shown != PAD_TAPESTOP &&      /* (0.9.30: VINYL BREAK's platter over it) */
        (ui.page != PG_KICK || ui.kclassic) &&
        (ui.page != PG_PERC || !ui.pbig))   /* (LOAF BREAKER: SEQ is a grid there) */
        draw_wave(&st, b);
    if (ui.redraw & RG_FX) {
        if (ui.shown >= 0)
            draw_fx(ui.shown, &st, now);
        else
            draw_help();
        ui.fx_drawn = now;
    }
    if (ui.redraw & RG_BLOCKS) {
        blk_draws++;
        if (ui.page == PG_OVL)
            draw_ovl();
        else if (ui.page == PG_TRACK || RST_ON)
            draw_track();
        else if (ui.page == PG_SEQ)
            draw_seq(&st);
        else if (ui.page == PG_PERC)
            draw_perc(&st);
        else if (ui.page == PG_KEQ)
            draw_keq();
        else if (ui.page == PG_GLOBAL) {
            draw_global(&st);
            ui.panel_drawn = now;
        } else if (ui.page == PG_FX) {
            draw_chain();
            ui.panel_drawn = now;
        } else if (ui.page == PG_KICK)
            draw_kick(&st);
        else if (ui.page == PG_MIX) {
            draw_mixer();
            ui.mix_drawn = now;
        } else if (ui.page == PG_HSET)
            draw_hset();                 /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        else if (ui.cdj)
            draw_cdj(&st);
        else if (ui.page == PG_VO)
            draw_voice();                /* (TAWA) */
        else
            draw_blocks(&st, ui.keys);
    }
    if (ui.redraw & RG_FOOT)
        draw_foot(&st);
    ui.redraw = 0u;
}

/* the break manager (the site's breaks/ page; LOAF BREAKER 0.9.32, CHOPPAH 1.4's, PRD A-54h): the player's breaks over
 * USB SysEx, F0 7D 43 48 CMD DATA F7 (7D: non-commercial; "CH"), DATA 7-bit packed (each 7 bytes after a byte of their
 * top bits); CMD's bits 4-6 the zone (app.c CU_ZB: 0, 1), bits 0-3 the command. Answers: F0 7D 43 48 0x40|CMD CODE DATA
 * F7, CODE 0 done, 1 playing (stop first), 2 too big or out of place, 3 flash, 4 the bank as written doesn't check.
 * Commands: 1 INFO -> {version 2 u8, playing u8, the player's breaks u8, zones u8, then each zone {its breaks u8,
 * sectors u8, 0 u16, capacity u32, size u32}}; 2 BEGIN {size u32}: the zone's sectors erased, its breaks gone; 3 DATA
 * {offset u32 (16 on: the header comes last), bytes}; 4 COMMIT {the 16-byte header}: written last, the bank checked;
 * 5 READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}; 6 DELETE. Writes only while stopped (they stall
 * the sound). The scratch is the canvas (LOAF BREAKER: no demo) */
static uint32_t pack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 7u) {
        uint32_t hi = k++;
        d[hi] = 0;
        for (j = 0; j < 7u && i + j < n; j++) {
            d[hi] |= (uint8_t)((s[i + j] >> 7) << j);
            d[k++] = s[i + j] & 0x7Fu;
        }
    }
    return k;
}
static uint32_t unpack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 8u)
        for (j = 1; j < 8u && i + j < n; j++)
            d[k++] = (uint8_t)(s[i + j] | ((s[i] >> (j - 1u)) & 1u) << 7);
    return k;
}
static void cu_reply_in(uint8_t *f, uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
    uint32_t k;
    f[0] = 0xF0;
    f[1] = 0x7D;
    f[2] = 0x43;
    f[3] = 0x48;
    f[4] = (uint8_t)(0x40u | cmd);
    f[5] = (uint8_t)code;
    k = 6u + pack7(d, n, f + 6);
    f[k++] = 0xF7;
    (void)plat_sysex_send(f, k);
}
static void cu_reply(uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
    lcd_sync();                          /* (LOAF BREAKER: no demo: the canvas, a frame drawn again after) */
    cu_reply_in((uint8_t *)(void *)cv_px, cmd, code, d, n);
}
/* (LOAF BREAKER 0.9.43, the Studio on a real FM-1: its requests in a buffer on the stack, never the canvas, so a read
 * redraws nothing; the screen drawn again only after a change, ed_turned) */
static uint8_t *ed_o, *ed_f, *ed_ps, ed_turned;
static void ed_reply(uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n) { cu_reply_in(ed_f, cmd, code, d, n); }
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
void app_redraw(void)                    /* (LOAF BREAKER 0.9.43: the mirror lost a part: every row sent again) */
{
    rows_forget(0, 240u);
    ui.redraw |= RG_ALL;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "une interface efficace et complète, beaucoup plus de paramètres en même temps"): the
 * sound editor (the site's editor/ page) over the same SysEx: every part of the KICK menu (but FX1, FX2: the FX page's)
 * and of the drums' pages, knob by knob, headless: the screen's place kept, EXPERT's knobs, the FM-1's own names, texts
 * and turns (kick_knob_turn, perc_turn, keq_turn: the same clamps and steps). Commands (zone 0): 7 ED_INFO -> {1, kick
 * slot, playing, sections, each {name 8, parts, each {part, name 12, 1 editable}}}; 8 ED_KNOB {sound 0 kick / 1..3
 * SN HH CP, part (the drums: their page 0..2), knob, delta int8 (0: read), FX1/FX2's part (MAIN MORE MOD, an MB
 * COMP's)} -> {sound, part, 4 x {name 12, text 16, bar 0..200}; FX1/FX2: then its effect 12, on, part, parts, each
 * name 8} (FX1/FX2's knob 4: PRESETS, the effect; 5: on (delta > 0) / off); 9 ED_ACT {1 KICK n, 2 hit (sound),
 * 3 SAVE, 4 PLAY / STOP} -> ED_INFO's head; 10 ED_WAVE {ms u16} ->
 * 240 columns of the kick's hit, -60..60 */
typedef struct { uint8_t page, kpage, klayer, kks, keq, novice, pvoice, ppage, ksect, kpos, fxf, fxp, fxm; } ed_ctx_t;
static uint8_t ed_fxpage;               /* (FX1, FX2: the part asked, MAIN MORE MOD or an MB COMP's) */
static int ed_kpart(uint32_t p)          /* (kick_part_set's KICK menu, no message; 0: a part not here, FX1 / FX2) */
{
    if (p == KP_PART_PRESET) {
        ui.kpage = KP_PRESET;
        return 1;
    }
    if (p == KP_PART_TOK || p == KP_PART_GATE) {   /* (0.9.45: TOK, TAIL GATE) */
        ui.kpage = p == KP_PART_TOK ? KP_TOK : KP_GATE;
        return 1;
    }
    if (kpx_part(p)) {                   /* (0.9.82: PRE EQ, PRE EQ +, SUB SPLIT) */
        ui.kpage = (uint8_t)(KP_PREQ + p - KP_PART_PREQ);
        return 1;
    }
    if (p >= KP_BASE) {
        uint32_t q = (p - KP_BASE) % 21u;
        if (q < 2u) {
            ui.page = PG_KEQ;
            ui.keq_part = (uint8_t)q;
        } else if (q < 4u) {             /* (FX1, FX2: the kick's slots on the FX page, its part) */
            uint32_t n;
            ui.page = PG_FX;
            ui.fx_focus = (uint8_t)(BRK_FX_SLOTS + q - 2u);
            n = fx_npages(fx_sl(fx_foc())->type);
            ui.fx_page = (uint8_t)(ed_fxpage < n ? ed_fxpage : 0u);
        }
        else if (q >= 17u)
            ui.kpage = (uint8_t)(KP_TAIL + q - 17u);
        else if (q == 15u)
            ui.kpage = KP_CMORPH;
        else if (q == 16u)
            ui.kpage = KP_STYLE;
        else if (q >= 10u) {
            ui.kpage = q == 10u ? KP_KNOBS : KP_KSET;
            ui.kks = (uint8_t)((q - 11u) & 3u);
        } else
            ui.kpage = (uint8_t)(KP_TERROR + q - 4u);
    } else if (p == 0u)
        ui.kpage = KP_MIX;
    else if (p == KP_BASE - 2u)
        ui.kpage = KP_MACRO;
    else if (p == KP_BASE - 1u)
        ui.kpage = KP_OUT;
    else {
        ui.kpage = (p - 1u) & 1u ? KP_FX : KP_LAYER;
        ui.klayer = (uint8_t)((p - 1u) / 2u);
    }
    return 1;
}
static int ed_enter(ed_ctx_t *c, uint32_t snd, uint32_t part)
{
    c->page = ui.page; c->kpage = ui.kpage; c->klayer = ui.klayer; c->kks = ui.kks; c->keq = ui.keq_part;
    c->novice = set.novice; c->pvoice = ui.pvoice; c->ppage = ui.ppage; c->ksect = ui.ksect;
    c->kpos = ui.kpos[ui.ksect % KSECTS];
    c->fxf = ui.fx_focus; c->fxp = ui.fx_page; c->fxm = ui.fx_main;
    set.novice = 0u;
    if (snd) {
        ui.page = PG_PERC;
        ui.pvoice = (uint8_t)((snd - 1u) % 3u);
        ui.ppage = (uint8_t)(part % 3u);
        return 1;
    }
    ui.page = PG_KICK;
    return ed_kpart(part);
}
static void ed_leave(const ed_ctx_t *c)
{
    ui.page = c->page; ui.kpage = c->kpage; ui.klayer = c->klayer; ui.kks = c->kks; ui.keq_part = c->keq;
    set.novice = c->novice; ui.pvoice = c->pvoice; ui.ppage = c->ppage; ui.ksect = c->ksect;
    ui.kpos[ui.ksect % KSECTS] = c->kpos;
    ui.fx_focus = c->fxf; ui.fx_page = c->fxp; ui.fx_main = c->fxm;
    if (ed_turned)
        ui.redraw |= RG_ALL;
}
static uint32_t ed_str(uint8_t *o, const char *t, uint32_t n)   /* t in n bytes, 0-padded (no libc on the FM-1) */
{
    uint32_t j, e = 0;
    for (j = 0; j < n; j++) {
        if (!e && (!t || !t[j])) e = 1;
        o[j] = e ? 0u : (uint8_t)t[j];
    }
    return n;
}

static void ed_knob(uint32_t snd, int i, uint8_t *o)   /* {name 12, text 16, bar 0..200} */
{
    char t[24];
    const char *nm;
    float f;
    uint32_t j;
    t[0] = 0;
    if (snd) {
        nm = perc_kname(ui.pvoice, perc_pg(), i);
        perc_value(i, t);
        f = perc_knob_f(i);
    } else if (ui.page == PG_KEQ) {
        nm = KEQ_NAME[ui.keq_part & 1u][i & 3];
        keq_value(i, t);
        f = set.keq[(ui.keq_part & 1u) * 4u + (uint32_t)(i & 3)];
    } else if (ui.page == PG_FX) {      /* (FX1, FX2: the FX page's own names, texts, amounts) */
        uint32_t sl = fx_foc();
        const brk_fxslot_t *x = fx_sl(sl);
        nm = fx_param_name(sl, i);
        if (nm && nm[0])
            fx_value(sl, i, t);
        if (mb_detail(sl))
            f = ui.fx_page == MBP_GAIN && (i & 3) == 3 ? (float)mbc_at(sl)->solo / (float)MB_BANDS
                                                       : *mb_knob_val(mbc_at(sl), i);
        else if (x_detail(sl))
            f = fxx_of(sl)->x[(uint32_t)(i & 3) + (ui.fx_page == XP_MOD ? 4u : 0u)];
        else
            f = (i & 3) == 3 ? x->mix : x->p[i & 3];
    } else {
        nm = kick_knob_name(i);
        kick_value(i, t);
        f = kick_knob_f(i);
    }
    for (j = 0; j < 12u && nm && nm[j]; j++)
        o[j] = (uint8_t)nm[j];
    for (; j < 12u; j++)
        o[j] = 0u;
    for (j = 0; j < 16u && t[j]; j++)
        o[12u + j] = (uint8_t)t[j];
    for (; j < 16u; j++)
        o[12u + j] = 0u;
    o[28] = (uint8_t)(brk_clampf(f, 0.0f, 1.0f) * 200.0f + 0.5f);
}
static int ed_sysex(uint32_t cmd, const uint8_t *u, uint32_t len)
{
    uint8_t *o = ed_o;
    uint32_t k = 0u, s, j;
    char t[24];
    if (cmd == 9u && len >= 2u) {        /* ED_ACT */
        if (u[0] == 1u)
            kick_mem_go(u[1] % KICK_MEMS);
        else if (u[0] == 2u)
            u[1] ? perc_hit((u[1] - 1u) % 3u) : kick_hit();
        else if (u[0] == 3u) {
            int ok = store_all();
            set_dirty = 0u;
            app_say("SAVE", ok ? "DONE" : "FAILED");
        } else if (u[0] == 4u) {
            transport(!playing_now(), 0);   /* (as PLAY) */
            muted = 0u;
        }
        cmd = 7u;
    }
    if (cmd == 7u) {                     /* ED_INFO */
        o[k++] = 1u;
        o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
        o[k++] = (uint8_t)playing_now();
        o[k++] = (uint8_t)KSECTS;
        for (s = 0; s < KSECTS; s++) {
            k += ed_str(o + k, KSECT_NAME[s], 8u);
            o[k++] = KSECT_N[s];
            for (j = 0; j < KSECT_N[s]; j++) {
                uint32_t p = KSECT[s][j];
                ed_ctx_t x;
                int ok = ed_enter(&x, 0u, p);
                t[0] = 0;
                kick_part_name(p, t);
                ed_leave(&x);
                o[k++] = (uint8_t)p;
                k += ed_str(o + k, t, 12u);
                o[k++] = (uint8_t)ok;
            }
        }
        ed_reply(7u, 0u, o, k);
        return 1;
    }
    if (cmd == 8u && len >= 4u) {        /* ED_KNOB */
        ed_ctx_t x;
        uint32_t snd = u[0] % 4u;
        int ok;
        ed_fxpage = len >= 5u ? u[4] : 0u;
        ok = ed_enter(&x, snd, u[1]);
        if (ok && u[3]) {
            int32_t d = (int8_t)u[3];
            if (snd)
                perc_turn(u[2] & 3, d);
            else if (ui.page == PG_FX) {
                if (u[2] == 4u) {        /* (K5: PRESETS, the effect) */
                    fx_type_turn(d);
                    ui.fx_page = 0u;
                } else if (u[2] == 5u) { /* (K6: on / off, as SEL + FX) */
                    brk_fxslot_t *sl = fx_sl(fx_foc());
                    if (sl->type != FXT_EMPTY && sl->on != (d > 0)) {
                        sl->on = (uint8_t)(d > 0);
                        app_say(BRK_FXT_NAME[sl->type], sl->on ? "ON" : "BYPASS");
                        changed();
                    }
                } else
                    fx_knob_turn(fx_foc(), u[2] & 3, d);
            } else if (ui.page == PG_KEQ)
                keq_turn(u[2] & 3, d);
            else
                kick_knob_turn(u[2] & 3, d);
        }
        o[k++] = (uint8_t)snd;
        o[k++] = u[1];
        for (j = 0; j < 4u; j++, k += 29u)
            if (ok)
                ed_knob(snd, (int)j, o + k);
            else
                memset(o + k, 0, 29u);
        if (ok && ui.page == PG_FX) {    /* (FX1, FX2: the effect, on, its part, its parts' names) */
            uint32_t n = fx_npages(fx_sl(fx_foc())->type), m;
            k += ed_str(o + k, fx_name(fx_foc()), 12u);
            o[k++] = (uint8_t)fx_sl(fx_foc())->on;
            o[k++] = ui.fx_page;
            o[k++] = (uint8_t)n;
            for (m = 0; m < n; m++)
                k += ed_str(o + k, fx_sl(fx_foc())->type == FXT_MBCOMP ? MBP_NAME[m % NMBP] : XP_NAME[m % NXP], 8u);
        }
        ed_leave(&x);
        ed_reply(8u, ok ? 0u : 2u, o, k);
        return 1;
    }
    if (cmd == 10u && len >= 2u) {       /* ED_WAVE */
        uint32_t ms = (uint32_t)u[0] | (uint32_t)u[1] << 8;
        kick_wave(&set.kick, (int8_t *)o, 240u, ms < 50u ? 50u : ms > 2000u ? 2000u : ms, 60u);
        ed_reply(10u, 0u, o, 240u);
        return 1;
    }
    return 0;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "un séquenceur plus digeste"): the editor's sequencer, the pattern in RAM whole, edited
 * through SEQ's own code (lane_toggle, lane_knob, seq_turn: the same steps, clamps and undo). 11 ED_SEQ {} -> {1,
 * pattern 0..63, playing, bar64 (0xFF none), break step (0xFF none), slices, break steps, bars of KICK SN HH CP, the
 * kick's memory, the drums', novice, group changed, the next pattern (0xFF none), the bars' masks [4][4] u16, stepb (kick 64, the others 32 each:
 * HITS bits 0-1, COND 2-4, NUDGE 5-7), the kick's notes 64 int8, the break's steps 32 x {slice, pitch, flags}};
 * 12 ED_STEP {op, a, b, c, delta int8}: 1 a drum's step on / off (a drum, b its step 0..63), 2 a step's knob (c: K1
 * NOTE, K2 HITS, K3 COND, K4 NUDGE), 3 a lane's knob (b its bar; c: FILL, SOUND, CLR / 4X4, LENGTH), 4 a break step's
 * knob (b 0..31; c: SLICE, PITCH, REPEAT, REVERSE), 5 the pattern a (0..63), 6 SEL + SAVE's undo -> ED_SEQ (code 2:
 * refused) */
static void ed_seq(uint32_t code)
{
    uint8_t *o = ed_o;
    const pat_t *p = pat_now();
    brk_status_t st;
    uint32_t k = 0u, d, b, i;
    brk_status(&st);
    o[k++] = 1u;
    o[k++] = (uint8_t)pat_cur();
    o[k++] = (uint8_t)playing_now();
    o[k++] = (uint8_t)(st.playing && st.bar64 >= 0 ? st.bar64 : 0xFF);
    o[k++] = (uint8_t)(st.playing && st.step >= 0 ? st.step % (int32_t)PAT_STEPS : 0xFF);
    o[k++] = (uint8_t)n_slices();
    o[k++] = (uint8_t)pat_len();
    for (d = 0; d < NDRUMS; d++)
        o[k++] = (uint8_t)drum_bars(p, d);
    o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
    for (d = 0; d < 3u; d++)
        o[k++] = (uint8_t)*perc_slot(d);
    o[k++] = (uint8_t)set.novice;
    o[k++] = (uint8_t)grp_changed();
    o[k++] = (uint8_t)(pat_next >= 0 ? pat_next : 0xFF);
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++) {
            uint32_t m = drum_bar(p, d, b);
            o[k++] = (uint8_t)m;
            o[k++] = (uint8_t)(m >> 8);
        }
    for (d = 0; d < NDRUMS; d++)
        for (i = 0; i < (d == DR_KICK ? 64u : 32u); i++)
            o[k++] = *stepb(set.pattern, d, i);
    for (i = 0; i < 64u; i++)
        o[k++] = (uint8_t)kick_note(p, i);
    for (i = 0; i < PAT_STEPS; i++) {
        o[k++] = p->st[i][0];
        o[k++] = p->st[i][1];
        o[k++] = p->st[i][2];
    }
    ed_reply(11u, code, o, k);
}
static int ed_step(const uint8_t *u)
{
    uint8_t lane = ui.seq_lane, step = ui.seq_step, nk = ui.note_key, nt = ui.note_turned, sb = ui.seq_brk;
    uint8_t nov = set.novice;
    uint32_t op = u[0], dr = u[1] % NDRUMS, at = u[2], kn = u[3] & 3u;
    int32_t d = (int8_t)u[4];
    int ok = 1;
    set.novice = 0u;
    ui.seq_brk = 0u;
    ui.note_key = 0u;
    if (op == 1u || op == 2u) {          /* a drum's step: its lane (its drum's bar), its place in it */
        ui.seq_lane = (uint8_t)(SL_KICK + dr * 4u + (at & 63u) / 16u);
        if (op == 1u)
            lane_toggle(ui.seq_lane, at & 15u);
        else if (d) {
            ui.note_key = (uint8_t)((at & 15u) + 1u);
            lane_knob((int)kn, d);
        }
    } else if (op == 3u && d) {
        ui.seq_lane = (uint8_t)(SL_KICK + dr * 4u + (at & 3u));
        lane_knob((int)kn, d);
    } else if (op == 4u && d) {
        ui.seq_lane = (uint8_t)((at % PAT_STEPS) / 16u);
        ui.seq_step = (uint8_t)(at % PAT_STEPS);
        seq_turn((int)kn, d);
    } else if (op == 5u) {                 /* (as PRESETS: playing, at the loop's end) */
        uint32_t want = u[1] % NPAT_ALL;
        if (grp_blocked(want))
            ok = 0;
        else if (playing_now())
            pat_next = (int8_t)want;
        else if ((ok = pat_go(want)) != 0) {
            pat_apply();
            set_dirty = 1u;
        }
        if (ok)
            say_int(playing_now() ? "NEXT PATTERN" : "PATTERN", (int32_t)want + 1, "");
    } else if (op == 6u) {
        ok = undo_idx < NPAT;
        undo_swap();
    }
    ui.seq_lane = lane;
    ui.seq_step = step;
    ui.note_key = nk;
    ui.note_turned = nt;
    ui.seq_brk = sb;
    set.novice = nov;
    seq_lane_fix();
    ui.redraw |= RG_ALL;                 /* (a step: always a change) */
    return ok;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "gérer séquenceur, banque de patterns et tracks ... comme si j'utilisais un DAW"): the
 * editor's rest, cmd 13 (ED_X), its first byte what: 1 STATUS {1, scope wanted, since u32} -> {1, 1, playing, tempo x10
 * u16, ext clock, break, breaks, break step, bar64, pattern, next, track, track on, its item, bars done u16, of u16,
 * drop in int8, kick, novice, unsaved (bit 0 settings, bit 1 patterns), BREAK TIME half, WAVE TYPE, scope_w u32, bar
 * u16, columns, each {lows, mids, highs, peak}} (no canvas: the screen left alone, so it may come often); 2 PAGE {2,
 * page, a, b, knob, delta} any page's knobs as the foot shows them (MIX a its part; SONG a its part, b the item; SYSTEM a
 * its part, never RESET; ARP a its tab, b the black key; FX a the slot, b its part; HOME, GENERATOR, SETTINGS), turned
 * by knob_turn (FX: knob 4 the effect, 5 on / off) -> {2, page, a, b, 4 x {name 12, text 16, bar 0..200 or 255}, FX: its
 * effect 12, on, part, parts, each 8}; 3 TRACK {3, track} -> {3, track, the track picked, on, its item, end, from, it
 * 32, rep 32, break 32, kick 32}; 4 TRACK WRITE {4, track, end, from, it, rep, break, kick} -> as 3; 5 TRACK PLAY {5, 1
 * play / 2 stop / 3 pick, track}; 6 BANK {6, group} -> {6, group, 16 x {bars 4, masks 4 x 4 u16, break steps u32}};
 * 7 RGB {7, what (0 the kick, 1..3 SN HH CP, 4 the break), ms u16} -> {7, what, 240 x {lows, mids, highs, peak}; the
 * break: bars, slices, each its column, name 12}; 8 TRANSPORT {8, op, value u16}: 1 tempo (x10), 2 the break, 3 PLAY
 * / STOP, 4 the breaks' names -> STATUS, the names {8, n, each 12} */
static uint32_t edx_status(uint8_t *o, const uint8_t *u, uint32_t len)
{
    brk_status_t st;
    uint32_t k = 0u, w = scope_w, from, done = 0u, total = 0u, c;
    int32_t din = -1;
    brk_status(&st);
    o[k++] = 1u;
    o[k++] = 1u;
    o[k++] = (uint8_t)playing_now();
    o[k++] = (uint8_t)set.tempo_x10;
    o[k++] = (uint8_t)(set.tempo_x10 >> 8);
    o[k++] = (uint8_t)ext_active();
    o[k++] = set.brk;
    o[k++] = (uint8_t)n_breaks;
    o[k++] = (uint8_t)(st.playing && st.step >= 0 ? st.step % (int32_t)PAT_STEPS : 0xFF);
    o[k++] = (uint8_t)(st.playing && st.bar64 >= 0 ? st.bar64 : 0xFF);
    o[k++] = (uint8_t)pat_cur();
    o[k++] = (uint8_t)(pat_next >= 0 ? pat_next : 0xFF);
    o[k++] = set.trk;
    (void)trk_where(&st, &done, &total, &din);
    o[k++] = ui.trk_on;
    o[k++] = ui.trk_pos;
    o[k++] = (uint8_t)done;
    o[k++] = (uint8_t)(done >> 8);
    o[k++] = (uint8_t)total;
    o[k++] = (uint8_t)(total >> 8);
    o[k++] = (uint8_t)(int8_t)(din > 127 ? 127 : din);
    o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
    o[k++] = set.novice;
    o[k++] = (uint8_t)((set_dirty ? 1u : 0u) | (grp_changed() ? 2u : 0u));
    o[k++] = (uint8_t)(set.bkeys.bk[BK_BHALF] & 1u);
    o[k++] = set.wstyle;
    o[k++] = (uint8_t)w;
    o[k++] = (uint8_t)(w >> 8);
    o[k++] = (uint8_t)(w >> 16);
    o[k++] = (uint8_t)(w >> 24);
    o[k++] = (uint8_t)st.bar;
    o[k++] = (uint8_t)(st.bar >> 8);
    from = w;
    if (len >= 6u && u[1]) {             /* (the LIVE view: the columns since the last asked, 240 at most: a second and
                                          * more, the page's hiccups bridged) */
        uint32_t since = rd32(u + 2);
        ed_live_t = plat_ms() | 1u;
        from = w - since <= 240u ? since : w - 240u;
    }
    o[k++] = (uint8_t)(w - from);
    for (c = from; c != w; c++) {
        const uint8_t *v = scope[c % SCOPE_N];
        o[k++] = v[0];
        o[k++] = v[1];
        o[k++] = v[2];
        o[k++] = v[3];
    }
    return k;
}
typedef struct { uint8_t page, mpage, tpage, gpage, opage, bk, fxf, fxp, fxm, trk, novice; } edx_ctx_t;
static int edx_page(const uint8_t *u, uint32_t len, uint8_t *o, uint32_t *n)
{
    edx_ctx_t c = {ui.page, ui.mpage, ui.tpage, ui.gpage, ui.opage, ui.bk_sel, ui.fx_focus, ui.fx_page, ui.fx_main,
                   ui.trk_cur, set.novice};
    uint32_t pg = u[1], a = u[2], b = u[3], k = 0u, i;
    int32_t d = len >= 6u ? (int8_t)u[5] : 0;
    int ok = 1;
    set.novice = 0u;
    ui.page = (uint8_t)pg;
    if (pg == PG_MIX)
        ui.mpage = (uint8_t)(a % 5u);
    else if (pg == PG_TRACK) {
        ui.tpage = (uint8_t)(a == 6u ? 6u : a % 5u);   /* (0.9.50: 6 BREAK) */
        ui.trk_cur = (uint8_t)(b % TRK_ITEMS);
    } else if (pg == PG_GLOBAL)
        ok = a < 8u && a != 5u ? (ui.gpage = (uint8_t)a, 1) : 0;   /* (never RESET; 7 LIGHTS, 0.9.57) */
    else if (pg == PG_OVL) {
        ui.opage = (uint8_t)(a % 3u);
        ui.bk_sel = (uint8_t)(b % 11u);
    } else if (pg == PG_FX) {
        if (a < BRK_FX_ALL) {
            uint32_t np;
            ui.fx_focus = (uint8_t)a;
            np = fx_npages(fx_sl(fx_foc())->type);
            ui.fx_page = (uint8_t)(b < np ? b : 0u);
        } else
            ok = 0;
    } else if (pg != PG_HOME && pg != PG_GEN && pg != PG_SYN && pg != PG_HSET)
        ok = 0;                          /* (the kick, the drums, SEQ: their own commands) */
    if (ok && d) {
        if (pg == PG_FX && u[4] == 4u) {
            fx_type_turn(d);
            ui.fx_page = 0u;
        } else if (pg == PG_FX && u[4] == 5u) {
            brk_fxslot_t *sl = fx_sl(fx_foc());
            if (sl->type != FXT_EMPTY && sl->on != (d > 0)) {
                sl->on = (uint8_t)(d > 0);
                app_say(BRK_FXT_NAME[sl->type], sl->on ? "ON" : "BYPASS");
                changed();
            }
        } else if (u[4] < 4u)
            knob_turn(EN_K1 + (int)u[4], d);
    }
    o[k++] = 2u;
    o[k++] = (uint8_t)pg;
    o[k++] = ui.page == PG_MIX ? ui.mpage : ui.page == PG_TRACK ? ui.tpage : ui.page == PG_GLOBAL ? ui.gpage :
             ui.page == PG_OVL ? ui.opage : ui.page == PG_FX ? ui.fx_focus : 0u;
    o[k++] = ui.page == PG_TRACK ? ui.trk_cur : ui.page == PG_OVL ? ui.bk_sel : ui.page == PG_FX ? ui.fx_page : 0u;
    for (i = 0; i < 4u; i++, k += 29u) {
        char t[24];
        float f;
        if (!ok) {
            memset(o + k, 0, 29u);
            continue;
        }
        t[0] = 0;
        knob_value((int)i, t);
        ed_str(o + k, knob_name((int)i), 12u);
        ed_str(o + k + 12u, t, 16u);
        if (pg == PG_FX && mb_detail(fx_foc()))
            f = ui.fx_page == MBP_GAIN && i == 3u ? (float)mbc_at(fx_foc())->solo / (float)MB_BANDS
                                                  : *mb_knob_val(mbc_at(fx_foc()), (int)i);
        else if (pg == PG_FX && x_detail(fx_foc()))
            f = fxx_of(fx_foc())->x[i + (ui.fx_page == XP_MOD ? 4u : 0u)];
        else
            f = foot_norm((int)i);
        o[k + 28u] = f < 0.0f ? 255u : (uint8_t)(brk_clampf(f, 0.0f, 1.0f) * 200.0f + 0.5f);
    }
    if (ok && pg == PG_FX) {
        uint32_t np = fx_npages(fx_sl(fx_foc())->type), m;
        k += ed_str(o + k, fx_name(fx_foc()), 12u);
        o[k++] = (uint8_t)fx_sl(fx_foc())->on;
        o[k++] = ui.fx_page;
        o[k++] = (uint8_t)np;
        for (m = 0; m < np; m++)
            k += ed_str(o + k, fx_sl(fx_foc())->type == FXT_MBCOMP ? MBP_NAME[m % NMBP] : XP_NAME[m % NXP], 8u);
    }
    ui.page = c.page; ui.mpage = c.mpage; ui.tpage = c.tpage; ui.gpage = c.gpage; ui.opage = c.opage; ui.bk_sel = c.bk;
    ui.fx_focus = c.fxf; ui.fx_page = c.fxp; ui.fx_main = c.fxm; ui.trk_cur = c.trk; set.novice = c.novice;
    if (ed_turned)
        ui.redraw |= RG_ALL;
    *n = k;
    return ok;
}
static uint32_t edx_track(uint32_t tn, uint8_t *o)
{
    const track_t *t = &pats.trk[tn % NTRACKS];
    uint32_t k = 0u, i;
    o[k++] = 3u;
    o[k++] = (uint8_t)(tn % NTRACKS);
    o[k++] = set.trk;
    o[k++] = ui.trk_on;
    o[k++] = ui.trk_pos;
    o[k++] = t->end;
    o[k++] = t->rsv[0];
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = t->it[i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = t->rep[i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = steps.tb[tn % NTRACKS][i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = steps.tk[tn % NTRACKS][i];
    k += TRK_ITEMS;
    o[k++] = (uint8_t)(pat_len() / 16u);      /* (a pattern's loop, in bars; a drop's build: DROP's BUILD) */
    o[k++] = DROP_BARS[set.drop_bars % 5u];
    return k;
}
static void edx_track_write(const uint8_t *u, uint32_t len)   /* (the page's whole track, each item checked) */
{
    track_t *t = &pats.trk[u[1] % NTRACKS];
    uint32_t i, n = 0u, tn = u[1] % NTRACKS;
    const uint8_t *it = u + 4, *rp = it + TRK_ITEMS, *tb = rp + TRK_ITEMS, *tk = tb + TRK_ITEMS;
    if (len < 4u + 4u * TRK_ITEMS)
        return;
    for (i = 0; i < TRK_ITEMS; i++) {
        uint8_t v = it[i];
        int pat = v >= 1u && v <= NPAT_ALL;
        if (n < i || !(pat || v == TI_DROP || v == TI_GAP))
            v = TI_END;                  /* (nothing after an END) */
        else
            n = i + 1u;
        t->it[i] = v;
        t->rep[i] = (uint8_t)(rp[i] >= 1u && rp[i] <= 16u ? rp[i] : 1u);
        steps.tb[tn][i] = v == TI_DROP ? (uint8_t)(tb[i] & ((tb[i] >> 3 & 15u) <= NDROPS ? 0x7Fu : 7u)) :   /* (0.9.58: its drop too) */ pat && tb[i] <= n_breaks ? tb[i] : 0u;
        steps.tk[tn][i] = pat || v == TI_DROP ? (uint8_t)(tk[i] <= KICK_MEMS ? tk[i] : 0u) : 0u;
    }
    t->end = (uint8_t)(u[2] <= 2u ? u[2] : 0u);
    t->rsv[0] = (uint8_t)(u[3] < n ? u[3] : 0u);
    if (ui.trk_on && tn == set.trk % NTRACKS && ui.trk_pos >= n)
        track_stop("CHANGED");
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t edx_bank(uint32_t g, uint8_t *o)   /* (16 patterns' pictures: the group in RAM, or another read in) */
{
    pat_t *ps = pats.p;
    uint32_t k = 0u, i, d, b, j;
    g %= NGRP;
    if (g != set.pgrp % NGRP) {
        ps = (pat_t *)(void *)ed_ps;
        if (grp_parked(g))               /* (0.9.99: a parked group: from RAM) */
            memcpy(ps, grp_parked(g), sizeof pats.p);
        else if (!grp_has(g) || plat_store_load(OBJ_PG0 + g, ps, sizeof pats.p) != (int)sizeof pats.p) {
            o[k++] = 6u;
            o[k++] = (uint8_t)g;
            memset(o + k, 0, 16u * 40u);   /* (none saved: empty) */
            return k + 16u * 40u;
        }
    }
    o[k++] = 6u;
    o[k++] = (uint8_t)g;
    for (i = 0; i < NPAT; i++) {
        const pat_t *p = &ps[i];
        uint32_t bm = 0u;
        if (ps != pats.p) {              /* (another group's: its drums' bars 3, 4 found as a drop's) */
            dx_tp = p;
            dx_tg = (uint8_t)g;
            dx_ts = (uint8_t)i;
        }
        for (d = 0; d < NDRUMS; d++)
            o[k++] = (uint8_t)drum_bars(p, d);
        for (d = 0; d < NDRUMS; d++)
            for (b = 0; b < 4u; b++) {
                uint32_t m = drum_bar(p, d, b);
                o[k++] = (uint8_t)m;
                o[k++] = (uint8_t)(m >> 8);
            }
        for (j = 0; j < PAT_STEPS; j++)
            if (p->st[j][0])
                bm |= 1u << j;
        o[k++] = (uint8_t)bm;
        o[k++] = (uint8_t)(bm >> 8);
        o[k++] = (uint8_t)(bm >> 16);
        o[k++] = (uint8_t)(bm >> 24);
    }
    dx_tp = 0;
    return k;
}
static uint32_t edx_rgb(const uint8_t *u, uint8_t *o)
{
    uint32_t what = u[1], ms = (uint32_t)u[2] | (uint32_t)u[3] << 8, k = 0u, i;
    uint8_t (*col)[4] = (uint8_t (*)[4])(void *)(o + 2);
    ms = ms < 50u ? 50u : ms > 2000u ? 2000u : ms;
    o[k++] = 7u;
    o[k++] = (uint8_t)what;
    if (what == 0u)
        kick_rgb(&set.kick, col, 240u, ms);
    else if (what <= 3u)
        perc_rgb(what - 1u, perc_voice(what - 1u), col, 240u, ms);
    else {                               /* the break playing, whole, its bands as the CDJ view's (app.c's scope) */
        const brk_break_t *bb = brk_get_break();
        memset(col, 0, 240u * 4u);
        if (bb && bb->len) {
            float l1 = 0.0f, l2 = 0.0f, a1 = 0.0285f * 44100.0f / (float)bb->rate,
                  a2 = brk_clampf(0.356f * 44100.0f / (float)bb->rate, 0.0f, 1.0f), pk[4] = {0};
            static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
            uint32_t c = 0u, j;
            for (i = 0; i < bb->len; i++) {
                float x = bb->pcm ? (float)bb->pcm[i] * (1.0f / 32768.0f) : 0.0f, v[4];
                l1 += (x - l1) * a1;
                l2 += (x - l2) * a2;
                v[0] = brk_absf(l1);
                v[1] = brk_absf(l2 - l1);
                v[2] = brk_absf(x - l2);
                v[3] = brk_absf(x);
                for (j = 0; j < 4u; j++)
                    if (v[j] > pk[j])
                        pk[j] = v[j];
                if ((i + 1u) * 240u / bb->len != c || i + 1u == bb->len) {
                    for (j = 0; j < 4u; j++) {
                        col[c % 240u][j] = (uint8_t)brk_clampf(pk[j] * G[j], 0.0f, 255.0f);
                        pk[j] = 0.0f;
                    }
                    c = (i + 1u) * 240u / bb->len;
                }
            }
        }
        k += 240u * 4u;
        o[k++] = (uint8_t)(bb ? bb->bars : 0u);
        o[k++] = (uint8_t)(bb ? bb->nslices : 0u);
        for (i = 0; bb && i < bb->nslices && i < BRK_MAX_SLICES; i++)
            o[k++] = (uint8_t)(bb->slice[i] * 240u / bb->len);
        k += ed_str(o + k, bb ? break_name(set.brk) : "", 12u);
        return k;
    }
    return k + 240u * 4u;
}
static int edx_sysex(const uint8_t *u, uint32_t len)
{
    uint8_t *o = ed_o;
    uint32_t n = 0u;
    int ok = 1;
    if (len < 2u)
        return 0;
    if (u[0] == 2u && len >= 5u)
        ok = edx_page(u, len, o, &n);
    else if (u[0] == 3u)
        n = edx_track(u[1], o);
    else if (u[0] == 4u) {
        edx_track_write(u, len);
        n = edx_track(u[1], o);
    } else if (u[0] == 5u) {
        if (u[1] == 1u) {
            set.trk = (uint8_t)(u[2] % NTRACKS);
            track_play(0);
        } else if (u[1] == 2u && ui.trk_on)
            track_stop("STOPPED");
        else if (u[1] == 3u) {
            set.trk = (uint8_t)(u[2] % NTRACKS);
            ui.trk_cur = 0u;
            changed();
        }
        n = edx_track(set.trk, o);
    } else if (u[0] == 6u)
        n = edx_bank(u[1], o);
    else if (u[0] == 7u && len >= 4u)
        n = edx_rgb(u, o);
    else if (u[0] == 8u && len >= 4u) {
        uint32_t v = (uint32_t)u[2] | (uint32_t)u[3] << 8;
        if (u[1] == 4u) {                /* the breaks' names */
            uint32_t i;
            o[n++] = 8u;
            o[n++] = (uint8_t)n_breaks;
            for (i = 0; i < n_breaks && i < 40u; i++)
                n += ed_str(o + n, break_name(i), 12u);
        } else {
            if (u[1] == 1u && !ext_active()) {
                set.tempo_x10 = (uint16_t)clamp((int32_t)v, 400, 3000);
                changed();
            } else if (u[1] == 2u && v < n_breaks)
                break_ask(v);
            else if (u[1] == 3u) {       /* (as PLAY) */
                transport(!playing_now(), 0);
                muted = 0u;
            }
            n = edx_status(o, u, 0u);
        }
    } else
        return 0;
    ed_reply(13u, ok ? 0u : 2u, o, n);
    return 1;
}
/* LOAF BREAKER (0.9.45, FLEXOR: the site's IMPORT page): the drum kit (app.c KIT_AT), zone 2 of the break manager's
 * commands: 1 INFO -> {capacity u32, size u32 (0: none), then each drum {samples u32, rate u32, name 12}}; 2 BEGIN
 * {size u32}: its sectors erased, the samples silent; 3 DATA {offset u32 (16 on), bytes}; 4 COMMIT {the 16-byte
 * header}: written last, the kit checked; 5 READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}; 6 DELETE.
 * The same answers (CODE 1 playing, 2 size, 3 flash, 4 doesn't
 * check); writes only while stopped */
/* (TAWA: and zone 1, the voices' bank (app.c VO_AT), the same BEGIN, DATA, COMMIT, READ, DELETE; its INFO below) */
static uint32_t kit_size;
static uint8_t kit_z;                    /* (whose BEGIN it was) */
static int voice_info(void);
static int bank_sysex(uint32_t z, uint32_t cmd, const uint8_t *u, uint32_t len)
{
    const uint32_t base = z == 1u ? VO_AT : KIT_AT, cap = z == 1u ? VO_CAP : KIT_CAP, head = z == 1u ? VO_HEAD : KIT_HEAD;
    uint32_t code = 0u, i;
    if (cmd == 1u && z == 1u)
        return voice_info();
    if (cmd == 1u) {
        uint8_t r[8u + 3u * 20u];
        const uint32_t *h = (const uint32_t *)(const void *)plat_data(KIT_AT);
        uint32_t v, w[2];
        w[0] = KIT_CAP;
        w[1] = kit_has ? 16u + h[2] : 0u;
        memcpy(r, w, 8u);
        for (v = 0; v < 3u; v++) {
            const kit_ent_t *e = kit_ent(v);
            uint32_t q[2];
            char t[13];
            q[0] = e ? e->len : 0u;
            q[1] = e ? e->rate : 0u;
            kit_name(v, t);
            memcpy(r + 8u + v * 20u, q, 8u);
            memcpy(r + 16u + v * 20u, t, 12u);
        }
        cu_reply(0x21u, 0u, r, sizeof r);
        return 1;
    }
    if (cmd == 5u) {                     /* READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}: any time */
        uint8_t r[4u + 256u];
        uint32_t off = rd32(u), k = rd32(u + 4);
        if (len < 8u || k > 256u || off > cap || k > cap - off) {
            cu_reply(z << 4 | 5u, 2u, 0, 0u);
            return 1;
        }
        memcpy(r, u, 4u);
        memcpy(r + 4, plat_data(base + off), k);
        cu_reply(z << 4 | 5u, 0u, r, 4u + k);
        return 1;
    }
    if (playing_now()) {
        app_say("STOP FIRST", z == 1u ? "TO LOAD VOICES" : "TO LOAD SAMPLES");
        cu_reply(z << 4 | cmd, 1u, 0, 0u);
        return 1;
    }
    if (cmd == 2u || cmd == 6u) {        /* BEGIN, DELETE: the samples silent first (the render reads them) */
        for (i = 0; i < (z == 1u ? TV_N : 3u); i++)
            if (z == 1u)
                tv_sample(i, 0, 0u, 0u);
            else
                perc_set_sample(i, 0, 0u, 0u);
        *(z == 1u ? &vo_has : &kit_has) = 0u;
        kit_size = cmd == 2u ? rd32(u) : 1u;
        if (cmd == 2u && (len < 4u || kit_size < head || kit_size > cap))
            code = 2u;
        for (i = 0; !code && i < (z == 1u ? 1u : (kit_size + 4095u) / 4096u); i++)   /* (the voices' 29 sectors: the first,
                                          * each other one as DATA comes to it) */
            if (plat_data_erase(base + i * 4096u))
                code = 3u;
        if (cmd == 6u)
            z == 1u ? vo_scan() : kit_scan();
        if (cmd == 2u && !code)
            app_say("RECEIVING", z == 1u ? "VOICES" : "DRUM SAMPLES");
        if (code)
            kit_size = 0u;
    } else if (cmd == 3u) {              /* DATA: after the header, into what BEGIN erased */
        uint32_t off = rd32(u), at, k;
        len -= 4u;
        if (!kit_size || kit_z != z || len > 600u || off < 16u || off > kit_size || len > kit_size - off)
            code = 2u;
        for (i = 0; !code && i < len; i += k) {
            at = base + off + i;
            k = 4096u - (at & 0xFFFu);
            k = k < len - i ? k : len - i;
            if ((z == 1u && !(at & 0xFFFu) && plat_data_erase(at)) || plat_data_write(at, u + 4 + i, k))
                code = 3u;
        }
        if (code)
            kit_size = 0u;
    } else if (cmd == 4u) {              /* COMMIT: the header last, then the whole checked */
        if (!kit_size || kit_z != z || len < 16u || plat_data_write(base, u, 16u))
            code = 3u;
        kit_size = 0u;
        z == 1u ? vo_scan() : kit_scan();
        if (!code && !(z == 1u ? vo_has : kit_has))
            code = 4u;
        if (!code)
            app_say(z == 1u ? "VOICES" : "DRUM SAMPLES", z == 1u ? "LOADED: HOME, VOICE" : "LOADED: PRESETS");
        changed();
    } else
        return 0;
    kit_z = (uint8_t)z;
    if (code > 1u)
        app_say(z == 1u ? "VOICES NOT LOADED" : "SAMPLES NOT LOADED", code == 4u ? "THEY DON'T CHECK" : "FLASH OR SIZE");
    cu_reply(z << 4 | cmd, code, 0, 0u);
    return 1;
}
/* TAWA: the voices, zone 1 (the PC's page, app.c VO_AT): 1 INFO -> {capacity u32, size u32 (0: none), the bank's crc32,
 * VO_STEPS, the eight's settings (TV_SET each) as they are now}; 2-6 the bank (bank_sysex); 7 SET {voice, its settings};
 * 8 STEPS {0 what plays, 1..15 GENERATOR's key} -> {it, their number, then each (vo_step_t)}; 9 PUT {0 to what plays now,
 * 1 with the next PLAY / QUEUE / KEEP's track, their number, each}: a track sent without comes in with none; 10 HIT
 * {voice, down}: as its key. 7 to 10 any time: no flash written */
static int voice_info(void)
{
    uint8_t r[13u + sizeof set2.vo];
    uint32_t w[3];
    w[0] = VO_CAP;
    w[1] = vo_has ? 16u + ((const uint32_t *)(const void *)plat_data(VO_AT))[2] : 0u;
    w[2] = vo_has ? set2.vo_crc : 0u;
    memcpy(r, w, 12u);
    r[12] = VO_STEPS;
    memcpy(r + 13, set2.vo, sizeof set2.vo);
    cu_reply(0x11u, 0u, r, sizeof r);
    return 1;
}
static int voice_sysex(uint32_t cmd, const uint8_t *u, uint32_t len)
{
    uint8_t r[1u + sizeof(vo_seq_t)];
    uint32_t code = 0u;
    if (cmd == 7u && len >= 1u + TV_SET && u[0] < TV_N) {
        memcpy(set2.vo[u[0]], u + 1, TV_SET);
        vo_set_sane(set2.vo[u[0]]);
        set_dirty = 1u;
        ui.redraw |= RG_FOOT;
    } else if (cmd == 8u && len >= 1u && u[0] <= 15u) {
        const vo_seq_t *q = u[0] ? &set2.svs[u[0] - 1u] : &set2.vs;
        r[0] = u[0];
        memcpy(r + 1, q, sizeof *q);
        cu_reply(0x18u, 0u, r, 2u + q->n * sizeof(vo_step_t));
        return 1;
    } else if (cmd == 9u && len >= 2u && u[1] <= VO_STEPS && len >= 2u + u[1] * sizeof(vo_step_t)) {
        vo_seq_t q;
        memset(&q, 0, sizeof q);
        memcpy(&q, u + 1, 1u + u[1] * sizeof(vo_step_t));
        vo_seq_sane(&q);
        if (u[0])
            tg.vh = q;
        else {
            vo_seq_put(&q);
            set_dirty = 1u;
        }
    } else if (cmd == 10u && len >= 2u && u[0] < TV_N)
        vo_key(u[0], u[1] != 0u);
    else
        code = 2u;
    cu_reply(0x10u | cmd, code, 0, 0u);
    return 1;
}
/* TAWA: the PC's set page (app/site/sets.html): zone 3, the tracks as GENERATOR's keys keep them (a track: set2.tf's 16
 * bytes, then set2.syn's SY_N). 1 INFO -> {1 (this protocol), TF_GEN_VER, TS_N, SY_N, playing, tempo_x10 u16, the keys
 * kept u16 (bit n: key n + 1), its level (7)}; 2 NOW -> {the track playing, tempo_x10 u16, (2:) the bar lines since PLAY u16, the
 * step (0xFF stopped), the build (0 none, 1 asked, 2 on), the PC's track waiting (0 none, 1 the drop, 2 its bar line,
 * 3 its build), its bar lines to come}; 3 PLAY {when (0 the next bar line, 1 a DROP, in on it; (7:) + 16: its own ACID and BASS switches, else the player's stay), tempo_x10 u16 (0:
 * kept), the track, its name (16 at most)}; 4 KEY {n} -> {n, kept, the track}; 5 KEEP {n, the track} (to the store at
 * the next stop, as a key's); 6 FREE {n}; (2:) 7 QUEUE {when, tempo_x10 u16, in (bar lines, 0 or 1 the next; on a
 * DROP: the drop on the nth, its build started to land there), its drop's style (DS_* + 1, 0 DROP's), its build
 * (DROP_BARS's index + 1, 0 DROP's), the track, its name}: DROP's settings untouched; (3:) when 2, a glide: in its
 * last u[4] bars (0 all) the macros and the SYNTH page drift to the track's, the energy a step a bar line, then it is
 * in on its bar line; NOW's next byte: the glide (1 armed, 2 on), (8:) then the voices' (below); 8 SCENE {energy, acid, bass, mutation, flags (bits 0
 * acid off, 1 bass off), the 8 fine settings, the LFO's depth}: the track playing as it is, its seed kept; (4:) 9 KIT
 * -> {1, the drums the player's (not the generator's as it left them), the drums (TF_KITD: tf_kit_get), the kick
 * (kick_t as it is), its synth (KS_N)}; 10 HOLD {what (bit 0 the drums, 1 the kick), the drums, the kick, its synth}:
 * with the next PLAY / QUEUE's track, in with its drums (the kick made safe, its volume kept); (5:) 11 SCREEN {since u32,
 * from (a row), its pixel} -> {the version u32 when it looked, the row and pixel to go on from (row 240: all seen), then
 * pieces of rows {y, x, n u16, n bytes of its pixels from x as fm1-base's mirror codes them}}: the rows changed since
 * (common.c scr), from `from` on, as many as fit
 * (what the SysEx ring takes now: never a wait); the page's next pass asks from the version given once it saw all.
 * Answers F0 7D 43 48 0x70|CMD CODE
 * DATA F7, CODE 0 done, 2 out of place. Any time: no flash written here */
/* a piece of a row of the screen, from pixel x on, as fm1-base's mirror codes a rect's pixels (device/mirror.c; the
 * page's decoder is its viewer's): 0nnnnnnn n + 1 more of the colour now, 10iiiiii the colour now from the cache,
 * 11nnnnnn hi lo a new colour (cached) n + 1 times. As many pixels as fit in room (*x moved past them): its bytes */
static uint32_t scr_code(const uint16_t *px, uint32_t *x, uint8_t *o, uint32_t room)
{
    uint16_t cache[64], cur = 0u;
    uint32_t i = *x, k = 0u;
    memset(cache, 0, sizeof cache);
    while (i < 240u) {
        uint16_t c = (uint16_t)(px[i] >> 8 | px[i] << 8);
        uint32_t n = 1u, h = (uint32_t)c * 40503u >> 10 & 63u, m;
        while (i + n < 240u && px[i + n] == px[i])
            n++;
        if (c != cur) {                  /* (its first pixel, or as many as one new colour takes) */
            if (cache[h] == c) {
                if (k + 1u > room)
                    break;
                o[k++] = (uint8_t)(0x80u | h);
                m = 1u;
            } else {
                if (k + 3u > room)
                    break;
                m = n > 64u ? 64u : n;
                o[k++] = (uint8_t)(0xC0u | (m - 1u));
                o[k++] = (uint8_t)(c >> 8);
                o[k++] = (uint8_t)c;
                cache[h] = c;
            }
            cur = c;
            i += m;
            n -= m;
        }
        for (; n && k < room; n -= m, i += m) {
            m = n > 128u ? 128u : n;
            o[k++] = (uint8_t)(m - 1u);
        }
        if (n)
            break;
    }
    *x = i;
    return k;
}
/* (5: SCREEN) the rows changed since `since`, from row `from`, pixel `fx` on: whole rows or pieces of them (a busy row
 * codes to more than the ring takes at once: the rest in the next answer), {y, x, n u16, its code} each */
static void set_screen(uint32_t since, uint32_t from, uint32_t fx)
{
    uint8_t *o = scr.out;
    uint32_t k = 6u, y, x = 0u, n, room = plat_sysex_room(), g = scr.g;
    uint32_t budget = room < 64u ? 6u : (room - 12u) * 7u / 8u - 2u;   /* (what the SysEx ring takes now, the frame
                                          * packed (8 bytes for 7) with its head and F7: never a wait) */
    scr.t = plat_ms();
    if (!scr.on) {                       /* (the page looks: the screen drawn whole again, into the copy) */
        scr.on = 1u;
        app_redraw();
    }
    if (budget > sizeof scr.out)
        budget = sizeof scr.out;
    for (y = from < 240u ? from : 240u; y < 240u; y++, x = 0u) {
        uint32_t x0;
        if (scr.ver[y] <= since)
            continue;
        x = x0 = y == from && fx < 240u ? fx : 0u;
        if (k + 8u > budget || !(n = scr_code(scr.fb + y * 240u, &x, o + k + 4u, budget - k - 4u)))
            break;
        o[k] = (uint8_t)y;
        o[k + 1u] = (uint8_t)x0;
        o[k + 2u] = (uint8_t)n;
        o[k + 3u] = (uint8_t)(n >> 8);
        k += 4u + n;
        if (x < 240u)                    /* (full: the rest of it next time) */
            break;
    }
    o[0] = (uint8_t)g;
    o[1] = (uint8_t)(g >> 8);
    o[2] = (uint8_t)(g >> 16);
    o[3] = (uint8_t)(g >> 24);
    o[4] = (uint8_t)y;
    o[5] = (uint8_t)(x < 240u ? x : 0u);
    cu_reply(0x3Bu, 0u, o, k);
}
static void set_kit_reply(void)         /* (4: KIT: the drums, mine or the generator's, and the kick) */
{
    uint8_t o[2u + TF_KITD + sizeof(kick_t) + KS_N];
    const pat_t *p = &pats.p[set.pattern % NPAT];
    uint32_t b, own = !tf_drums_mine();
    for (b = 0; b < 4u; b++)             /* (a kick other than four to the floor: programmed too) */
        own |= kick_bar(p, b) != 0x1111u;
    o[0] = 1u;
    o[1] = (uint8_t)own;
    tf_kit_get(o + 2);
    memcpy(o + 2u + TF_KITD, &set.kick, sizeof(kick_t));
    memcpy(o + 2u + TF_KITD + sizeof(kick_t), set.ksyn, KS_N);
    cu_reply(0x39u, 0u, o, sizeof o);
}
static int set_hold(const uint8_t *u, uint32_t len)   /* (4: HOLD {what, the drums, the kick, its synth}) */
{
    if (len < 1u + TF_KITD + sizeof(kick_t) + KS_N) {
        cu_reply(0x3Au, 2u, 0, 0u);
        return 1;
    }
    memcpy(tg.kit.d, u + 1, TF_KITD);
    memcpy(&tg.kit.k, u + 1 + TF_KITD, sizeof(kick_t));
    memcpy(tg.kit.ks, u + 1 + TF_KITD + sizeof(kick_t), KS_N);
    tf_kick_sane(&tg.kit.k, tg.kit.ks);
    tg.kit.arm = u[0] & 3u;
    cu_reply(0x3Au, 0u, 0, 0u);
    return 1;
}
#define TF_GEN_VER 1u                    /* (a change in what a seed plays: gate it on a bit of the track, TS_KIND's 6-7
                                          * free, so the PC's saved tracks keep their sound) */
static int set_sysex(uint32_t cmd, const uint8_t *u, uint32_t len)
{
    enum { TL = 16 + SY_N };
    uint8_t r[12 + TL];
    uint32_t i;
    if (cmd == 1u) {
        uint32_t m = 0u;
        for (i = 0; i < 15u; i++)
            m |= set2.fav[i][TS_TAG] == TF_FAV ? 1u << i : 0u;
        r[0] = 1u;
        r[1] = TF_GEN_VER;
        r[2] = TS_N;
        r[3] = SY_N;
        r[4] = (uint8_t)playing_now();
        r[5] = (uint8_t)set.tempo_x10;
        r[6] = (uint8_t)(set.tempo_x10 >> 8);
        r[7] = (uint8_t)m;
        r[8] = (uint8_t)(m >> 8);
        r[9] = 8u;                       /* (the protocol's level: 2, QUEUE and NOW's clock; 3, SCENE and the glide; 4, KIT
                                          * and HOLD; 5, SCREEN; 7, the switches kept, `own`; 8, the voices, zone 1; r[0]
                                          * stays 1 for the pages that check it) */
        cu_reply(0x31u, 0u, r, 10u);
        return 1;
    }
    if (cmd == 2u) {                     /* (then the clock: the bar lines since PLAY, the step, the build (0 none, 1
                                          * asked, 2 on), the PC's track waiting (tg.pc.on) and its bar lines to come) */
        brk_status_t st;
        int32_t l = tf_pc_left();
        brk_status(&st);
        memcpy(r, set2.tf, 16u);
        memcpy(r + 16, set2.syn, SY_N);
        r[TL] = (uint8_t)set.tempo_x10;
        r[TL + 1] = (uint8_t)(set.tempo_x10 >> 8);
        r[TL + 2] = (uint8_t)tg.barn;
        r[TL + 3] = (uint8_t)(tg.barn >> 8);
        r[TL + 4] = (uint8_t)(st.playing && st.pat_pos != 0xFFFFu ? st.pat_pos % 16u : 0xFFu);
        r[TL + 5] = (uint8_t)(build_p >= 0.0f ? 2u : build_wait ? 1u : 0u);
        r[TL + 6] = tg.pc.on;
        r[TL + 7] = (uint8_t)(l < 0 ? 0 : l > 255 ? 255 : l);
        r[TL + 8] = tg.gl.on;            /* (3: its glide, 1 armed, 2 on) */
        r[TL + 9] = vo_rev;              /* (8: the voices' steps changed, the bar of the eight, the one speaking + 1) */
        r[TL + 10] = vo_pos >> 4;
        r[TL + 11] = (uint8_t)tv_playing();
        cu_reply(0x32u, 0u, r, TL + 12u);
        return 1;
    }
    if ((cmd == 3u && len >= 3u + TL) || (cmd == 7u && len >= 6u + TL)) {
        /* PLAY {when (0 the bar line, 1 the drop), bpm (0 kept), the track, its name}; QUEUE (protocol 2) {when, bpm,
         * in (its bar line: 0 or 1 the next, n the nth; on the drop: the drop on it), its drop's style (DS_* + 1) and
         * build (DROP_BARS's index + 1; 0: DROP's own), the track, its name} */
        uint32_t when = u[0], w = when & 15u, o = cmd == 7u ? 6u : 3u, bpm = u[1] | (uint32_t)u[2] << 8, n = cmd == 7u ? u[3] : 0u, k;
        memcpy(tg.pc.k, u + o, 16u);
        memcpy(tg.pc.ks, u + o + 16, SY_N);
        tf_sane(tg.pc.k, tg.pc.ks);
        tg.pc.bpm = (uint16_t)(bpm ? clamp((int32_t)bpm, 400, 3000) : 0);
        tg.pc.seed = (uint16_t)(tg.pc.k[TS_SEED0] | tg.pc.k[TS_SEED1] << 8);
        tg.pc.ds = (uint8_t)(cmd == 7u && u[4] && u[4] <= DS_N ? (u[4] == 1u ? DS_ROLL + 1u : u[4]) : 0u);   /* (1: SNARE ROLL) */
        tg.pc.db = (uint8_t)(cmd == 7u && u[5] && u[5] <= 5u ? u[5] : 0u);
        for (k = 0; k < 16u && o + TL + k < len; k++) {
            uint8_t c = u[o + TL + k];
            tg.pc.name[k] = (char)(c >= 'a' && c <= 'z' ? c - 32u : c >= 32u && c < 127u ? c : '?');
        }
        tg.pc.name[k] = 0;
        if (tg.nx.on == 1u)              /* (a NEW TRACK waiting: the PC's instead) */
            tg.nx.on = 0u;
        tg.sv.on = 0u;
        tg.pc.own = when >> 4 & 1u;
        tg.pc.on = 0u;
        tg.gl.on = 0u;
        tg.kit.pc = tg.kit.arm;          /* (4: the drums and kick HOLD sent before it, if any) */
        tg.kit.arm = 0u;
        tg.pc.vs = tg.vh;                /* (8: and its voices' steps, PUT before it) */
        tg.vh.n = 0u;
        if (w == 2u && playing_now() && n >= 2u) {   /* (3: a glide, its last u[4] bars (0: all of them)) */
            tg.pc.at = (uint16_t)(tg.barn + n);
            tg.pc.on = 2u;
            tg.pc.ds = 0u;
            tg.gl.bars = (uint8_t)(u[4] && u[4] <= n ? u[4] : n);
            tg.gl.on = 1u;
            app_say("GLIDE", tg.pc.name[0] ? tg.pc.name : "FROM THE PC");
        } else if (!playing_now()) {
            tf_pc_go();
            app_say("READY", tg.pc.name[0] ? tg.pc.name : "FROM THE PC");
        } else if (w != 1u) {
            tg.pc.at = (uint16_t)(tg.barn + (n > 1u ? n : 1u));
            tg.pc.on = 2u;
            app_say(n > 1u ? "IN BARS" : "NEXT BAR", tg.pc.name[0] ? tg.pc.name : "FROM THE PC");
        } else if (n) {
            tg.pc.at = (uint16_t)(tg.barn + n);
            tg.pc.on = 3u;
            app_say("DROP IN BARS", tg.pc.name[0] ? tg.pc.name : "FROM THE PC");
            tf_pc_due();
        } else {
            tg.pc.on = 1u;
            if (build_p < 0.0f && !build_wait)
                tf_pc_build(0);
            app_say("ON THE DROP", tg.pc.name[0] ? tg.pc.name : "FROM THE PC");
        }
        cu_reply(0x30u | cmd, 0u, 0, 0u);
        return 1;
    }
    if (cmd == 11u && len >= 5u) {       /* (5: SCREEN) */
        set_screen((uint32_t)u[0] | (uint32_t)u[1] << 8 | (uint32_t)u[2] << 16 | (uint32_t)u[3] << 24, u[4], len >= 6u ? u[5] : 0u);
        return 1;
    }
    if (cmd == 9u) {                     /* (4: KIT) */
        set_kit_reply();
        return 1;
    }
    if (cmd == 8u && len >= 5u + TFX_N + 1u) {   /* (3: SCENE {energy, acid, bass, mutation, flags (acid off, bass off),
                                          * the fine settings, the LFO's depth}: the track playing, its seed kept) */
        uint32_t i;
        if (u[0] != set2.tf[TS_ENERGY]) {   /* (the patterns again, at the next bar line) */
            tg.gen_due = 1u;
            tg.gen_t = plat_ms() - 1000u;
        }
        set2.tf[TS_ENERGY] = u[0] > 100u ? 100u : u[0];
        set2.tf[TS_ACID] = u[1] > 100u ? 100u : u[1];
        set2.tf[TS_BASS] = u[2] > 100u ? 100u : u[2];
        set2.tf[TS_MUT] = u[3] > 100u ? 100u : u[3];
        set2.tf[TS_FLAGS] = (uint8_t)((set2.tf[TS_FLAGS] & ~(TFF_ACID_OFF | TFF_BASS_OFF)) | (u[4] & (TFF_ACID_OFF | TFF_BASS_OFF)));
        for (i = 0; i < TFX_N; i++)
            set2.syn[i] = (int8_t)clamp((int8_t)u[5 + i], -50, 50);
        set2.syn[SY_LDEPTH] = (int8_t)clamp((int8_t)u[5 + TFX_N], 0, 100);
        tg.gl.on = 0u;                   /* (a glide under way: this instead) */
        set_dirty = 1u;
        foot_dirty = 1u;
        ui.redraw |= RG_ALL;
        cu_reply(0x38u, 0u, 0, 0u);
        return 1;
    }
    if (cmd >= 4u && cmd <= 6u && len >= 1u && u[0] < 15u) {
        uint8_t *f = set2.fav[u[0]];
        if (cmd == 4u) {
            r[0] = u[0];
            r[1] = f[TS_TAG] == TF_FAV;
            memcpy(r + 2, f, 16u);
            memcpy(r + 2 + 16, set2.sfav[u[0]], SY_N);
            cu_reply(0x34u, 0u, r, 2u + TL);
            return 1;
        }
        if (cmd == 5u && len < 1u + TL) {
            cu_reply(0x35u, 2u, 0, 0u);
            return 1;
        }
        if (cmd == 5u) {
            memcpy(f, u + 1, 16u);
            memcpy(set2.sfav[u[0]], u + 1 + 16, SY_N);
            tf_sane(f, set2.sfav[u[0]]);
            f[TS_TAG] = TF_FAV;
            set2.svs[u[0]] = tg.vh;
            tg.vh.n = 0u;
        } else
            f[TS_TAG] = 0u;
        tg.fav_dirty = 1u;
        set_dirty = 1u;
        ui.redraw |= RG_ALL;             /* (GENERATOR's keys lit as they are now) */
        cu_reply(0x30u | cmd, 0u, 0, 0u);
        return 1;
    }
    cu_reply(0x30u | cmd, 2u, 0, 0u);
    return 1;
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t *u = (uint8_t *)(void *)cv_px;   /* (the canvas, its last blit done: lcd_sync) */
    uint32_t cmd, len, z;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x43u || p[2] != 0x48u)
        return 0;
    cmd = p[3] & 15u;
    z = p[3] >> 4 & 7u;
    if (z == 1u && cmd >= 7u) {          /* (TAWA: the voices' settings and steps) */
        uint8_t b[8u + sizeof(vo_seq_t)];
        return voice_sysex(cmd, b, unpack7(p + 4, n - 4u > 172u ? 172u : n - 4u, b));
    }
    if ((z == 2u || z == 1u) && cmd <= 6u) {   /* (0.9.45: the drum kit, IMPORT; TAWA: the voices' bank) */
        lcd_sync();
        ui.idle_t = plat_ms();
        ui.redraw |= RG_ALL;
        len = unpack7(p + 4, n - 4u > 700u ? 700u : n - 4u, u);
        return bank_sysex(z, cmd, u, len);
    }
    if (z == 3u && cmd == 10u) {         /* (TAWA: HOLD, a drum kit's size: as zone 2, in the canvas) */
        lcd_sync();
        ui.idle_t = plat_ms();
        ui.redraw |= RG_ALL;
        return set_hold(u, unpack7(p + 4, n - 4u > 700u ? 700u : n - 4u, u));
    }
    if (z == 3u) {                       /* (TAWA: the PC's set page) */
        uint8_t b[64];
        return set_sysex(cmd, b, unpack7(p + 4, n - 4u > 72u ? 72u : n - 4u, b));
    }
    if (z >= 2u)
        return 0;
    if (!z && cmd == 13u && n >= 6u && n <= 20u) {   /* (the editor's STATUS: small, often; the canvas left alone) */
        uint8_t q[16], o[32u + 240u * 4u], f[8u + (32u + 240u * 4u) * 8u / 7u + 8u];
        uint32_t m = unpack7(p + 4, n - 4u, q);
        if (q[0] == 1u) {
            cu_reply_in(f, 13u, 0u, o, edx_status(o, q, m));
            return 1;
        }
    }
    if (!z && cmd >= 7u && cmd <= 13u) { /* (LOAF BREAKER 0.9.43: the Studio, any time; its bytes on the stack: the
                                          * request 600, the answer 1120, then its frame or another group's patterns) */
        uint32_t buf[1000];
        uint8_t *b = (uint8_t *)buf, *e = b;
        ed_o = b + 600;
        ed_f = ed_ps = b + 1720;
        len = unpack7(p + 4, n - 4u > 600u ? 600u : n - 4u, e);
        ed_turned = (uint8_t)(cmd == 9u || cmd == 12u || (cmd == 8u && len >= 4u && e[3]) ||
                              (cmd == 13u && len >= 2u && (e[0] == 4u || e[0] == 5u || (e[0] == 8u && e[1] != 4u) ||
                                                          (e[0] == 2u && len >= 6u && e[5]))));
        if (ed_turned)
            ui.idle_t = plat_ms();
        if (cmd <= 10u)
            return ed_sysex(cmd, e, len) || 1;
        if (cmd == 13u)                  /* (the rest: pages, tracks, the patterns, RGB, transport) */
            return edx_sysex(e, len) || 1;
        if (cmd == 11u) {                /* (its sequencer) */
            ed_seq(0u);
            return 1;
        }
        if (len >= 5u) {
            int ok = ed_step(e);
            ed_seq(ok ? 0u : 2u);
        }
        return 1;
    }
    return 0;                            /* (TEUF: no break manager: the player's breaks are gone) */
}

#ifdef PLAT_HOST
/* the host simulator's commands: "splash" draws the power-on screen (the device draws it before app_init; the
 * simulator never does) */
static int host_fails;
int app_host_fails(void) { return host_fails; }
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a; (void)b; (void)c; (void)d;
    if (!strcmp(cmd, "ensure_play")) {   /* ensure_play: playing (tools/soak.py's end, whatever came before) */
        brk_status_t st;
        set.clk_in = 0u;                 /* (a random turn may have left it following a MIDI clock that never comes) */
        ext.i = ext.n = 0u;
        ext.run = 0u;
        brk_status(&st);
        if (!st.playing)
            transport(1, 0);
        return 1;
    }
    if (!strcmp(cmd, "splash")) {
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "layout_0961")) {   /* layout_0961: the black keys as FLEXOR LAYOUT was 0.9.61-0.9.77 (R8 R16 R32 ARP
                                          * ARP(RISE) TRI X4 X2 SUB DST KIL, no SEL layer, REC records), as CUSTOM: the
                                          * scenarios written on it */
        static const uint8_t L[11] = {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, BKF_ARP, BKF_ARP, BKF_TRI, BKF_X4, BKF_X2,
                                      BKF_SUB, BKF_DST, BKF_KIL};
        uint32_t j;
        for (j = 0; j < 11u; j++)
            set.bkeys.bk[2u + j] = L[j];
        set.bkeys.bk[1] = BKP_CUSTOM;
        memset(kx2.selk, 0, sizeof kx2.selk);
        kx2.selrec = 0u;
        kx2.rsv[RK_RSV] = kx2.rsv[RK_RSV + 1u] = 0u;
        return 1;
    }
    if (!strcmp(cmd, "layout_0953")) {   /* layout_0953: the black keys as FLEXOR LAYOUT was 0.9.53-0.9.57 (R8 R16 R32 VNL
                                          * GAT FLT ARP ARP KIL DST SUB), as CUSTOM: the scenarios written on it */
        static const uint8_t L[11] = {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_TAPESTOP, PAD_GATE, PAD_FILTER, BKF_ARP,
                                      BKF_ARP, BKF_KIL, BKF_DST, BKF_SUB};
        uint32_t j;
        for (j = 0; j < 11u; j++)
            set.bkeys.bk[2u + j] = L[j];
        set.bkeys.bk[1] = BKP_CUSTOM;
        set.rsv2[0] = 0u;                /* (the ARP keys: ovl_pad's effect, as then) */
        return 1;
    }
    if (!strcmp(cmd, "kick_sub_decay")) {   /* kick_sub_decay MS: the SUB layer's decay to that (the knob's 2 % steps miss
                                          * some: tools' pictures) */
        float lo = 0.0f, hi = 1.0f, want = (float)atoi(a);
        int n;
        for (n = 0; n < 24; n++) {
            float m = (lo + hi) * 0.5f;
            if (kick_decay_ms(KL_SUB, m) < want)
                lo = m;
            else
                hi = m;
        }
        set.kick.l[KL_SUB].decay = lo;
        settings_apply();
        printf("  kick SUB decay %d ms\n", (int)(kick_decay_ms(KL_SUB, lo) + 0.5f));
        return 1;
    }
    if (!strcmp(cmd, "kset")) {          /* kset NAME VALUE: one of the kick's settings exactly as its knob shows it (the
                                          * listening pages of kicks FLEXOR makes presets from): disto, disto2 0..100;
                                          * dtype 0..8 (FOLD ..); drive, grit, punch, click, sub (levels) %; subdrv %
                                          * (0: the SUB's effect off); tdrive (TAIL +'s DRIVE) 0..100; tmode 0 CLASSIC,
                                          * 1 CLEAN, 2 SPLIT, 3 DIRTY; tamt their setting 0..100; eqlow, eqmid, eqhigh
                                          * dB; drop, dshape, hold -50..50; dtime MS */
        kick_t *k = &set.kick;
        float v = strtof(b, 0);
        int32_t n = atoi(b);
        if (!strcmp(a, "disto"))
            KICK_TERROR(k) = (uint8_t)clamp(n, 0, 100);
        else if (!strcmp(a, "disto2"))
            KICK_TERROR2(k) = (uint8_t)clamp(n, 0, 100);
        else if (!strcmp(a, "dtype"))
            KICK_T_TYPE(k) = (uint8_t)clamp(n, 0, (int32_t)KICK_T_TYPES - 1);
        else if (!strcmp(a, "drive"))
            k->intensity = v * 0.01f;
        else if (!strcmp(a, "sub") || !strcmp(a, "punch") || !strcmp(a, "grit") || !strcmp(a, "click"))
            k->l[!strcmp(a, "sub") ? KL_SUB : !strcmp(a, "punch") ? KL_PUNCH : !strcmp(a, "grit") ? KL_GRIT : KL_CLICK]
                .level = v * 0.01f;
        else if (!strcmp(a, "subdrv")) {
            kick_layer_t *s = &k->l[KL_SUB];
            s->fx = n > 0 ? KFX_DRIVE : KFX_OFF;
            s->fa = v * 0.01f;
            if (n > 0 && s->wet < 0.05f)
                s->wet = 1.0f;
        } else if (!strcmp(a, "tdrive"))
            klab.cur.drive = (uint8_t)clamp(n, 0, 100);
        else if (!strcmp(a, "tmode"))
            klab.cur.mode = (uint8_t)clamp(n, 0, (int32_t)KTM_N - 1);
        else if (!strcmp(a, "tamt"))     /* (0.9.71: SPLIT's time, DIRTY's rise, 0..100) */
            klab.cur.amt = (uint8_t)clamp(n, 0, 100);
        else if (!strcmp(a, "eqlow") || !strcmp(a, "eqmid") || !strcmp(a, "eqhigh"))
            set.keq[!strcmp(a, "eqlow") ? 0 : !strcmp(a, "eqmid") ? 1 : 2] = 0.5f + v / 24.0f;
        else if (!strcmp(a, "drop") || !strcmp(a, "dshape") || !strcmp(a, "hold"))
            set.ksyn[!strcmp(a, "drop") ? KS_DROP : !strcmp(a, "dshape") ? KS_SHAPE : KS_HOLD] = (int8_t)clamp(n, -50, 50);
        else if (!strcmp(a, "dtime")) {  /* (ks_text: 120 ms x 2^(v x 0.04)) */
            int32_t j, best = 0;
            for (j = -50; j <= 50; j++)
                if (brk_absf(120.0f * brk_exp2f_c((float)j * 0.04f) - v) <
                    brk_absf(120.0f * brk_exp2f_c((float)best * 0.04f) - v))
                    best = j;
            set.ksyn[KS_TIME] = (int8_t)best;
        } else if (strchr(a, '.')) {     /* (raw, the listening pages' presets: LAYER.level|pitch|decay|tone|fa|fb|wet
                                          * 0..1 and LAYER.fx 0..4 (sub punch grit click); syn.drop .. syn.tune -50..50;
                                          * lab.note|curve|end|filt|ftime 0..; t.sub|fizz|sus|drive|screech|tail,
                                          * t2.sub|scream|push as the knobs' numbers) */
            static const char *const LN[] = {"sub", "punch", "grit", "click"};
            static const char *const SN[] = {"drop", "time", "shape", "hold", "rumble", "rtime", "asym", "tune"};
            const char *f = strchr(a, '.') + 1;
            uint32_t j, ok = 0;
            for (j = 0; j < 4u; j++)
                if (!strncmp(a, LN[j], strlen(LN[j])) && a[strlen(LN[j])] == '.') {
                    kick_layer_t *l = &k->l[j];
                    ok = 1u;
                    if (!strcmp(f, "level")) l->level = v;
                    else if (!strcmp(f, "pitch")) l->pitch = v;
                    else if (!strcmp(f, "decay")) l->decay = v;
                    else if (!strcmp(f, "tone")) l->tone = v;
                    else if (!strcmp(f, "fa")) l->fa = v;
                    else if (!strcmp(f, "fb")) l->fb = v;
                    else if (!strcmp(f, "wet")) l->wet = v;
                    else if (!strcmp(f, "fx")) l->fx = (uint8_t)clamp(n, 0, KICK_FX - 1);
                    else ok = 0;
                }
            if (!strncmp(a, "syn.", 4))
                for (j = 0; j < KS_N; j++)
                    if (!strcmp(f, SN[j]))
                        set.ksyn[j] = (int8_t)clamp(n, -50, 50), ok = 1u;
            if (!strncmp(a, "lab.", 4)) {
                uint8_t *p = !strcmp(f, "note") ? &klab.cur.note : !strcmp(f, "curve") ? &klab.cur.curve :
                             !strcmp(f, "end") ? &klab.cur.end : !strcmp(f, "filt") ? &klab.cur.filt :
                             !strcmp(f, "ftime") ? &klab.cur.ftime : 0;
                if (p)
                    *p = (uint8_t)clamp(n, 0, 100), ok = 1u;
            }
            if (!strncmp(a, "t.", 2) || !strncmp(a, "t2.", 3)) {
                uint8_t *p = !strcmp(a, "t.sub") ? &KICK_T_SUB(k) : !strcmp(a, "t.fizz") ? &KICK_T_FIZZ(k) :
                             !strcmp(a, "t.sus") ? &KICK_T_SUS(k) : !strcmp(a, "t.drive") ? &KICK_T_DRIVE(k) :
                             !strcmp(a, "t.screech") ? &KICK_T_SCREECH(k) : !strcmp(a, "t.tail") ? &KICK_T_TAIL(k) :
                             !strcmp(a, "t2.sub") ? &KICK_T2_SUB(k) : !strcmp(a, "t2.scream") ? &KICK_T2_SCREAM(k) :
                             !strcmp(a, "t2.push") ? &KICK_T2_PUSH(k) : 0;
                if (p)
                    *p = (uint8_t)(int8_t)clamp(n, -50, 100), ok = 1u;
            }
            if (!strncmp(a, "px.", 3)) { /* (0.9.82: the PRE EQ and SUB SPLIT raw, kick.h kick_px_t: px.low|mid|high dB,
                                          * px.lof|midf|hif semitones, px.q (MID's), px.ql, px.qh (0.9.87), px.xo 0..53, px.sg, px.sdrv, px.sdec) */
                kick_px_t *x = kpx_at(set.kslot);
                ok = 1u;
                if (!strcmp(f, "low") || !strcmp(f, "mid") || !strcmp(f, "high"))
                    x->eq_g[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2] = (int8_t)clamp(n, -KICK_PX_DB, KICK_PX_DB);
                else if (!strcmp(f, "lof") || !strcmp(f, "midf") || !strcmp(f, "hif"))
                    x->eq_f[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2] = (int8_t)clamp(n, -24, 30);
                else if (!strcmp(f, "q")) x->eq_q = (int8_t)clamp(n, -8, 12);
                else if (!strcmp(f, "ql") || !strcmp(f, "qh")) x->eq_qe[f[1] == 'h'] = (int8_t)clamp(n, -8, 12);
                else if (!strcmp(f, "xo")) x->xo = (uint8_t)clamp(n, 0, (int32_t)KICK_XO_N);
                else if (!strcmp(f, "sg")) x->sg = (int8_t)clamp(n, -50, 50);
                else if (!strcmp(f, "sdrv")) x->sdrv = (uint8_t)clamp(n, 0, 100);
                else if (!strcmp(f, "sdec")) x->sdec = (uint8_t)clamp(n, 0, 100);
                else ok = 0;
            }
            if (!ok) {
                printf("  kset: no setting %s\n", a);
                host_fails++;
                return 1;
            }
        } else if (!strcmp(a, "csub"))
            set.csub = (uint8_t)clamp(n, 0, 100);
        else {
            printf("  kset: no setting %s\n", a);
            host_fails++;
            return 1;
        }
        settings_apply();
        printf("  kick %s %s\n", a, b);
        return 1;
    }
    if (!strcmp(cmd, "scope_dump")) {    /* scope_dump FILE: the CDJ view's ring (r g b peak a column), the newest's
                                          * index, the step and its phase now (tools: PRESS PLAY's picture) */
        FILE *f = fopen(a, "w");
        brk_status_t st;
        uint32_t i, w = scope_w;
        brk_status(&st);
        if (f) {
            fprintf(f, "%u %d %d\n", (unsigned)w, (int)st.bar16, (int)(st.phase * 1000.0f));
            for (i = 0; i < SCOPE_N; i++)
                fprintf(f, "%u %u %u %u\n", scope[i][0], scope[i][1], scope[i][2], scope[i][3]);
            fclose(f);
        }
        return 1;
    }
    if (!strcmp(cmd, "expect_bpm")) {    /* expect_bpm LO HI (whole BPM): the tempo the engine plays at */
        int32_t x100 = (int32_t)(brk_get_tempo() * 100.0f + 0.5f), bad = x100 < atoi(a) * 100 || x100 > atoi(b) * 100;
        host_fails += bad ? 1 : 0;
        printf("%s tempo %d.%02d BPM (%s..%s)\n", bad ? "FAIL" : "  ok", (int)(x100 / 100), (int)(x100 % 100), a, b);
        return 1;
    }
    return 0;
}
/* the scenarios' checks of the UI's state (expect WHAT VALUE) */
int app_expect(const char *what, int *got)
{
    static const char *const W[] = {"page", "gpage", "kpage", "seq_lane", "fx_focus", "fx_on", "lane_kick",
                                    "lane_hat", "pattern", "brk", "brk_next", "help", "drums_chain", "lobo",
                                    "ovl_on", "ovl_last", "ovl_latch", "roll_pitch_x10", "demo", "fx_page",
                                    "mb_solo", "mb_thr_low", "mb_slot2_thr_low", "trk_on", "trk_pos", "fx_p1", "kfx_fa", "kfx", "knotes", "comp", "knfn", "half_on", "intensity", "kpage", "t_type", "t_screech", "drop_style", "selk1", "selk3_fn", "khits", "trk_cur", "trk_it", "fx_type", "mb_kick", "mb_pre", "fill", "kbass1", "accel", "trk_from", "arp_fx", "arp_amt", "arp_more", "arp_thru", "ovl_rate", "kpreset", "aud_d", "kslot", "dirty", "brk_lvl", "kick_vol", "sfx_on", "sel_lock", "kick_dj", "csub", "kmorph", "kmorph_to", "ktune", "pbig", "playing", "kbar1", "kbar2", "kbar3", "selk1_fn", "selk4_fn", "kdrop", "ter_off", "terror", "mpage", "pgrp", "grp_dirty", "piano", "pcur", "hvn1", "hvn2", "hvn3", "minst", "mel_vol", "einst", "kpre", "kl_mode", "kl_note", "kl_src", "kl_end", "ab", "kview", "ksect", "wstyle", "kfocus", "rst_cool", "tut", "ezoom", "kv_ms", "beat", "lane_mask", "swing", "drop_bars", "ppre", "pfx", "pdirt", "proom", "lane_steps", "fx_scene", "keasy", "subdrv", "seq_brk", "brkview", "bk_pre", "bk_fn", "bk_key", "frz_len", "opage", "auto_save", "bhalf", "wiped", "skin", "bstut", "bgapm", "pads", "padlat", "fthru", "key", "key_n", "klen0", "rdiv0", "n_user", "n_breaks", "brk_dj", "rthru", "drv_off", "sub_off", "tok", "gate", "arp_bits", "bk_arpfx", "kit", "psmp", "kx2on", "selk", "swcat", "swval", "swfx", "building", "wslayer", "klen15", "kdec15", "broll", "stut", "fxwet", "tempo10", "kitsel", "kit0kick", "vthru", "dafter",
                                    "lglow", "lpulse", "lon", "lstyle", "llitk", "lmidk", "ldimk", "llitb", "lmidb", "ldimb", "keqflat", "dsel", "dbars", "tpage", "kbrk", "kbmode", "kbgain", "reckey", "recfn", "recording", "trkwant", "bstep", "trk", "notesin", "duckwhat", "kswitch", "kickhold", "subfa", "dft", "swon", "strip", "kl_amt", "dbrk", "split", "split_at", "half", "half_ask", "layer", "split_b", "kdec0", "bpitch", "chaos", "cmath", "crolls", "cseed", "rkick", "rsnare", "rhat", "chsw", "ctl", "ctln", "ctllast", "ctllitk", "ctlmidk", "ctlmaster", "pxlow", "pxmid", "pxhigh", "pxmidf", "pxq", "pxlof", "xo", "xsg", "xdrv", "xdec", "phits", "kilwhat", "mo", "morec", "mofn0", "mon0", "blkdraws", "xoff", "hgate", "kvar", "mocur", "mused", "moset", "rain", "rainhop", "pxql", "pxqh", "peqoff", "recmode", "reclock", "recb", "reck1", "bkfn0", "rret", "chpg", "chev", "chtg", "chwh", "chco", "chfl", "chsty", "pslices", "dmute", "bft", "freso", "hopen", "ohd", "ohl", "spk", "spkcut", "parked",
                                    "tf_energy", "tf_acid", "tf_bass", "tf_mut", "tf_root", "tf_style", "tf_flags",
                                    "tf_seed", "tf_auto", "tf_ta", "tf_held", "tf_hat0", "tf_clap1", "tf_kind", "tf_next", "tf_nh", "tf_favs", "tf_smp", "stab", "syn_acut", "syn_bdrv",
                                    "syn_ldepth", "syn_lrate", "fav0_acut", "pc_on", "pc_left", "barn", "b_style", "gl_on", "scr_on",
                                    "vo_has", "vo_on", "vo_sel", "vo_n", "vo_pos", "vo_tune"};   /* (TEUF; TAWA: SYNTH, VOICE) */
    int v[305];
    uint32_t i;
    v[0] = ui.page;
    v[1] = ui.gpage;
    v[2] = ui.kpage;
    v[3] = ui.seq_lane;
    v[4] = ui.fx_focus;
    v[5] = fx_sl(fx_foc())->on;
    v[6] = pat_now()->lane[LANE_KICK];
    v[7] = pat_now()->lane[LANE_HAT];
    v[8] = (int)pat_cur();            /* (LOAF BREAKER: 0..63, the group's 16 after the others) */
    v[9] = set.brk;
    v[10] = brk_next;
    v[11] = ui.help;
    v[12] = set.drums_chain;
    v[13] = ui.lobo_t != 0u;
    v[14] = (int)(ovl_held | ovl_latched);
    v[15] = ovl_last;
    v[16] = set.ovl_latch;
    v[17] = (int)(set.pads.roll_pitch * 10.0f + (set.pads.roll_pitch < 0.0f ? -0.5f : 0.5f));
    v[18] = 0;                           /* (no demo) */
    v[19] = ui.fx_page;
    v[20] = mbc_at(fx_foc())->solo;
    v[21] = (int)(brk_mb_thr_db(mbc_at(fx_foc())->thr[MB_LOW]) - 0.5f);   /* whole dB */
    v[22] = (int)(brk_mb_thr_db(set.mbc[1].thr[MB_LOW]) - 0.5f);
    v[23] = ui.trk_on;
    v[24] = ui.trk_pos;
    v[25] = (int)(fx_sl(fx_foc())->p[0] * 100.0f + 0.5f);
    v[26] = (int)(set.kick.l[ui.klayer % KICK_LAYERS].fa * 100.0f + 0.5f);
    v[27] = set.kick.l[ui.klayer % KICK_LAYERS].fx;
    for (i = 0, v[28] = 0; i < 64u; i++)  /* (the kick's steps with a note) */
        v[28] += kick_note(pat_now(), i) != 0;
    v[29] = set.comp;
    v[30] = ui.knfn;
    {
        brk_status_t hs;
        brk_status(&hs);
        v[31] = (int)(hs.pads >> PAD_HALF & 1u);
    }
    v[32] = (int)(set.kick.intensity * 100.0f + 0.5f);
    v[33] = ui.kpage;
    v[34] = KICK_T_TYPE(&set.kick);
    v[35] = KICK_T_SCREECH(&set.kick);
    v[36] = set.drop_style;
    v[37] = set.selk_asg2 & 15u;
    v[38] = (int)selk_fn(2u);
    {                                    /* (the kick's hits since the last look) */
        static uint32_t seen;
        v[39] = (int)(kick_hit_n - seen);
        if (!strcmp(what, "khits"))
            seen = kick_hit_n;
    }
    v[40] = ui.trk_cur;
    v[41] = trk_now()->it[ui.trk_cur % TRK_ITEMS];
    v[42] = (int)fx_sl(fx_foc())->type;
    v[43] = 0;                           /* ("mb_kick": MB KICK, gone in 0.229) */
    v[44] = (int)mb_preset(fx_foc());
    v[45] = 0;                           /* ("fill": FILL, gone in 0.244) */
    v[46] = set.kbass[1];
    v[47] = set.drop_accel;
    v[48] = TRK_FROM;
    v[49] = set.ovl_pad & 15u;
    v[50] = set.ovl_amt[set.ovl_pad & 15u];
    v[51] = ui.pad_more;
    v[52] = (int)arp_route(ovl_last);   /* (0.9.50: the effect touched last's THRU) */
    v[53] = set.ovl_rate;
    v[54] = ui.kpreset;
    v[55] = ui.aud_t ? ui.aud_d : -1;
    v[56] = set.kslot;
    v[57] = set_dirty;
    v[58] = set.brk_level;
    v[59] = (int)(set.kick.volume * 100.0f + 0.5f);
    v[60] = set.sfx_on;
    v[61] = ui.sel_lock;
    v[62] = set.kick_dj;
    v[63] = set.csub;
    v[64] = set.kmorph;
    v[65] = set.kmorph_to;
    v[66] = set.ksyn[KS_TUNE];
    v[67] = ui.pbig;
    v[68] = playing_now();
    v[69] = (int)drum_bar(pat_now(), DR_KICK, 1u);
    v[70] = (int)drum_bar(pat_now(), DR_KICK, 2u);
    v[71] = (int)drum_bar(pat_now(), DR_KICK, 3u);
    v[72] = (int)selk_fn(0u);
    v[73] = (int)selk_fn(3u);
    v[74] = set.ksyn[KS_DROP];
    v[75] = terror_off ? 1 : 0;
    v[76] = KICK_TERROR(&set.kick);
    v[77] = ui.mpage;
    v[78] = set.pgrp;
    v[79] = grp_changed();
    v[80] = v[81] = v[82] = v[83] = v[84] = v[85] = v[86] = 0;   /* (KEYS and the MELODY's, 0.198-0.208: gone) */
    v[87] = ui.einst;
    v[88] = steps.kpre[0][8] + steps.kpre[1][8] + steps.kpre[2][8] + steps.kpre[3][8];
    v[89] = klab.cur.mode;
    v[90] = klab.cur.note;
    v[91] = klab.cur.src;
    v[92] = klab.cur.end;
    v[93] = ab_b;
    v[94] = ui.kclassic ? 2 : ui.kview;
    v[95] = ui.ksect;
    v[96] = set.wstyle;
    v[97] = set.kfocus;
    v[98] = rst_cool();
    v[99] = set.tut;
    v[100] = (int)ez_idx();
    v[101] = (int)kv_ms();
    v[102] = 0;                          /* ("beat": BEGINNER's BEAT, gone in 0.229) */
    v[103] = (int)sl_get(pat_now(), ui.seq_lane % NSEQL);
    v[104] = set.swing;
    v[105] = set.drop_bars;
    v[106] = perc_x(ui.pvoice)[PX_PRE];
    v[107] = perc_x(ui.pvoice)[PX_FX];
    v[108] = perc_x(ui.pvoice)[PX_DIRT];
    v[109] = perc_x(ui.pvoice)[PX_ROOM];
    v[110] = (int)(16u * sl_bars(&pats.p[set.pattern % NPAT], ui.seq_lane));
    v[111] = 0;                          /* ("fx_scene": the scenes, gone in 0.229) */
    v[112] = keasy_pg;
    v[113] = set.kick.l[KL_SUB].fx == KFX_DRIVE ? (int)(set.kick.l[KL_SUB].fa * 100.0f + 0.5f) : -1;
    v[114] = SEQ_BRK ? 1 : 0;
    v[115] = (int)brk_view();
    v[116] = (int)bk_preset();           /* (LOAF BREAKER: the black keys: the preset, the key BLACK KEYS edits and */
    v[117] = (int)bk_fn(ui.bk_sel);      /* its function, FREEZE's LENGTH, ARP's tab) */
    v[118] = ui.bk_sel;
    v[119] = set.pads.frz_len;
    v[120] = ui.opage;
    v[121] = set.auto_save;
    v[122] = set.bkeys.bk[BK_BHALF] & 1u;
    v[123] = wiped ? 2 : wipe_at ? 1 : 0;   /* (the host keeps the store apart: the erase itself is the FM-1's) */
    v[124] = art_bounce();               /* (TAWA: BOUNCE; the skins' until LOAF BREAKER) */
    v[125] = build_p >= 0.0f && b_stut;
    v[126] = build_p >= 0.0f ? b_gapm : 0;
    {
        brk_status_t ps;
        brk_status(&ps);
        v[127] = (int)ps.pads;
    }
    v[128] = pad_latched;
    v[129] = (int)bk_fthru();
    {
        brk_status_t ks;
        brk_status(&ks);
        v[130] = ks.key;
        v[131] = (int)ks.key_n;
    }
    v[132] = set.keys[0].len;
    v[133] = set.pads.roll_div[0];
    v[134] = 0;                          /* (TEUF: no player's breaks) */
    v[135] = (int)n_breaks;
    v[136] = (int)(set.fx.dj * 100.0f + (set.fx.dj < 0.0f ? -0.5f : 0.5f));   /* (0.9.40: the break's filter, -100..100) */
    v[137] = (int)(set.pads.rsv[0] % 3u);   /* (the rolls' THRU: SENDS' K4) */
    v[138] = drive_off ? 1 : 0;          /* (0.9.43: the kick's DRV switch) */
    v[139] = subfx_off ? 1 : 0;          /* (0.9.43: the kick's SUB FX switch) */
    v[142] = (int)ovl_pad_bits();        /* (0.9.45: the ARP keys' effects sounding, a bit each OV_*) */
    v[143] = (int)arpk_fx(ui.bk_sel);    /* (the BLACK KEYS page's key: its ARP effect) */
    v[144] = (int)kit_has;               /* (0.9.45: the drum samples, a bit each: SN HH CP) */
    v[145] = perc_smp(PV_SNARE);         /* (the snare playing its sample) */
    v[146] = kick_x2;                    /* (0.9.48: X2, the kicks doubled) */
    v[147] = (int)selb_fn(ui.bk_sel);    /* (0.9.49: the key's SEL function, 1 + BKF_*, 0 none) */
    v[148] = 0;                          /* (swcat: SEL WHITE, gone in 0.9.71) */
    v[149] = v[150] = 0;                 /* (swval, swfx: SEL WHITE, gone in 0.9.71) */
    v[151] = build_p >= 0.0f || build_wait;   /* (a build on its way to the drop) */
    v[152] = 0;                          /* (ARP › SETTINGS' layer, 0.9.50-0.9.51: gone) */
    v[153] = set.keys[15].len;           /* (the last white key's LENGTH, its DECAY) */
    v[154] = set.keys[15].start >> 4;
    v[155] = (int)bk_broll();            /* (0.9.50: SONG › BREAK, bit 0 ROLL, bits 2-3 from) */
    v[156] = build_stut;                 /* (the roll pad a build holds, -1 none) */
    v[157] = (int)(set.fx.wet * 100.0f + 0.5f);   /* (0.9.50: the FX fader, %) */
    v[158] = set.tempo_x10;              /* (0.9.54: the tempo, tenths of a BPM) */
    v[159] = v[160] = 0;                 /* (kitsel, kit0kick: KITS, gone in 0.9.71) */
    v[162] = set.drop_after;             /* (0.9.55: AFTER DROP, 255 SAME) */
    for (i = 0; i < 4u; i++)             /* (0.9.57: SYSTEM › LIGHTS; then how many keys and buttons are lit, mid,
                                          * glowing) */
        v[163 + i] = (int)led_cfg(i);
    {
        const uint32_t L[6] = {lt_lk, lt_mk, lt_dk, lt_lb, lt_mb, lt_db};
        for (i = 0; i < 6u; i++) {
            uint32_t m = L[i], n = 0u;
            for (; m; m &= m - 1u)
                n++;
            v[167 + i] = (int)n;
        }
    }
    v[173] = keq_flat;                   /* (0.9.57: SETUP K2 KICK EQ OFF) */
    v[174] = (int)drop_sel();            /* (0.9.58: the drop selected, 0..7; its build's index) */
    v[175] = set.drop_bars;
    v[176] = ui.tpage;
    v[177] = kbrk_hold;                  /* (0.9.58: KILL BREAK out, its MODE, the break's level now, %) */
    v[178] = (int)kb_mode();
    v[179] = (int)(kbrk_g * 100.0f + 0.5f);   /* (KILL BREAK's gain on the break, %) */
    v[180] = (int)rec_key_on();          /* (0.9.58: REC as a black key, its function; REC recording) */
    v[181] = (int)rec_fn();
    v[182] = ui.rec;
    {                                    /* (0.9.63: SEL WHITE's TRACK waiting, + 1; the break's step; the track) */
        brk_status_t bs;
        brk_status(&bs);
        v[183] = 0;                      /* (trkwant: SEL WHITE's TRACK, gone in 0.9.71) */
        v[184] = bs.step;
        v[185] = set.trk;
        v[186] = (int)notes_in();        /* (0.9.64: NOTES IN, 0 ALL 1 DRUMS 2 OFF) */
        v[187] = set.duck_what;          /* (DUCKS: 0 BREAK, 1 BOTH, 2 PERC) */
        v[188] = (int)ksw_mode();        /* (0.9.64: KICK SWITCH; KIL holding the kicks) */
        v[189] = kick_hold;
        v[190] = (int)(set.kick.l[KL_SUB].fa * 100.0f + 0.5f);   /* (0.9.66: SUB DRIVE's gain, on or off) */
        v[191] = (int)dft_kind();        /* (0.9.67: the drums' filter's kind) */
        v[192] = 0;                      /* (swon: SEL WHITE, gone in 0.9.71) */
        v[193] = (int)strip_style();     /* (0.9.70: the strip's style, SS_*) */
        v[194] = klab.cur.amt;           /* (0.9.71: TAIL MODE SPLIT's or DIRTY's setting) */
        v[195] = set.drop_brk;           /* (0.9.71: DROP BREAK, 255 NEXT) */
        v[196] = (int)split_on();        /* (0.9.71: the split; the break playing's first half's slices; the half in
                                          * force and asked for, -1 both; the layer's key; break B + 1) */
        v[197] = brk_get_break() ? (int)brk_get_break()->split : 0;
        {
            brk_status_t bs;
            brk_status(&bs);
            v[198] = bs.half;
            v[200] = bs.layer;
        }
        v[199] = brk_get_half();
        v[201] = (int)(sp_get(set.brk) & SP_BMASK);
        v[202] = set.keys[0].start >> 4; /* (0.9.71: the first white key's DECAY) */
        v[203] = set.pitch;              /* (0.9.73: the breaks' PITCH, 0 at every start) */
        v[204] = kx2.chaos[0];           /* (0.9.75: HOME › CHAOS; the Slice Map: how many kicks, snares, hats) */
        v[205] = kx2.chaos[1];
        v[206] = kx2.chaos[2];
        v[207] = kx2.chaos[3];
        {
            const brk_break_t *bb = brk_get_break();
            uint32_t q;
            v[208] = v[209] = v[210] = 0;
            for (q = 0; bb && q < bb->nslices && q < BRK_MAX_SLICES; q++) {
                v[208] += bb->roles[q] >> BRK_ROLE_KICK & 1;
                v[209] += bb->roles[q] >> BRK_ROLE_SNARE & 1;
                v[210] += bb->roles[q] >> BRK_ROLE_HAT & 1;
            }
        }
        v[211] = !chaos_off;             /* (0.9.76: the CHS key's switch, 1 on) */
    }
    v[212] = ctl_on;                     /* (0.9.79: CONTROLLER: on; messages sent, the last (status | a << 8 | v << 16);
                                          * the keys it lights, mid; MASTER as sent) */
    v[213] = (int)ctl.n;
    v[214] = (int)ctl.last;
    v[215] = (int)ctl.lit_k;
    v[216] = (int)ctl.mid_k;
    v[217] = ctl.msent;
    {                                    /* (0.9.82: the kick's PRE EQ and SUB SPLIT) */
        const kick_px_t *x = kpx_at(set.kslot);
        v[218] = x->eq_g[0];
        v[219] = x->eq_g[1];
        v[220] = x->eq_g[2];
        v[221] = x->eq_f[1];
        v[222] = x->eq_q;
        v[223] = x->eq_f[0];
        v[224] = x->xo;
        v[225] = x->sg;
        v[226] = x->sdrv;
        v[227] = x->sdec;
    }
    {                                    /* (0.9.85: the drums' hits since the last look; KIL's MUTES) */
        static uint32_t seen;
        v[228] = (int)(perc_hit_n - seen);
        if (!strcmp(what, "phits"))
            seen = perc_hit_n;
    }
    v[229] = (int)kil_what();
    {                                    /* (0.9.86: the page's strip drawn, since the last look) */
        static uint32_t seen;
        v[234] = (int)(blk_draws - seen);
        if (!strcmp(what, "blkdraws"))
            seen = blk_draws;
    }
    v[236] = set.gate;                   /* (0.9.86: HOME's GATE) */
    v[237] = set2.kvar;                  /* (TAWA: KICK VAR) */
    v[235] = kpx_at(set.kslot)->xoff & 1u;   /* (0.9.86: the XSB switch off) */
    v[230] = (int)mo_of();               /* (0.9.85: MOTION: the pattern's, REC, its first lane's function + 1, its steps) */
    v[231] = mo_arm;
    v[232] = mo_cur() ? mo.fn[mo_cur() - 1u][0] : 0;   /* (0.9.86: the motion playing in its chain) */
    v[233] = 0;
    for (i = 0; mo_cur() && i < MO_STEPS; i++)
        v[233] += mo.v[mo_cur() - 1u][0][i] != MO_NONE;
    v[238] = (int)mo_cur();
    v[239] = 0;
    for (i = 0; i < MO_N; i++)
        v[239] |= mo_used(i) << i;
    v[240] = (int)mo_set();
    v[241] = 0;                          /* (0.9.87: LOAF RAIN's, gone in TAWA) */
    v[242] = 0;
    v[243] = kpx_at(set.kslot)->eq_qe[0];   /* (0.9.87: PRL's and PRH's Q) */
    v[244] = kpx_at(set.kslot)->eq_qe[1];
    v[245] = kpx_at(set.kslot)->xoff >> 1 & 1u;   /* (0.9.93: the PEQ switch off) */
    v[246] = (int)rec_bk();              /* (0.9.93: REC MODE BLACK KEYS, REC locked, the key's REC function, REC + K1's,
                                          * black key 1's function as it plays now) */
    v[247] = rm_lock;
    v[248] = (int)recb_fn(ui.bk_sel);
    v[249] = (int)reck_fn(0u);
    v[250] = (int)bk_fn(0u);
    v[251] = (int)rise_ret();
    v[252] = ui.chpg;
    for (i = 0; i < 6; i++)
        v[253 + i] = set2.ch[i];
    v[259] = 0;                          /* (0.9.95: the pattern playing's break steps given a slice: CHAOS's PRINT) */
    for (i = 0; i < (int)PAT_STEPS; i++)
        v[259] += pats.p[set.pattern % NPAT].st[i][0] >= 2u;
    v[260] = drum_mute;
    v[261] = set2.bft;                   /* (0.9.97: MIX › FILTERS) */
    v[262] = set2.freso;
    for (i = 0, v[263] = 0; i < 32; i++)  /* (0.9.97: the pattern's open hat steps, OH) */
        v[263] += hat_open(set.pattern, (uint32_t)i);
    v[264] = (int)oh_dec();
    v[265] = (int)oh_lvl();
    v[266] = set2.spk;                   /* (0.9.98: MIX › LEVELS K4 SPEAKER; the speaker cut now) */
    v[267] = app_spk_cut;
    v[268] = park.on ? park.g + 1 : 0;   /* (0.9.99: the group left changed while playing, 1..4; 0 none) */
    v[269] = set2.tf[TS_ENERGY];         /* (TEUF: the generator's settings, the tweaks held, the drums it wrote) */
    v[270] = set2.tf[TS_ACID];
    v[271] = set2.tf[TS_BASS];
    v[272] = set2.tf[TS_MUT];
    v[273] = set2.tf[TS_ROOT];
    v[274] = set2.tf[TS_STYLE];
    v[275] = set2.tf[TS_FLAGS];
    v[276] = (int)tf_seed();
    v[277] = set2.tf[TS_AUTO];
    v[278] = set2.tf[TS_TA];
    v[279] = tg.held;
    v[280] = (int)drum_bar(&pats.p[set.pattern % NPAT], DR_HAT, 0u);
    v[281] = (int)drum_bar(&pats.p[set.pattern % NPAT], DR_CLAP, 1u);
    v[282] = set2.tf[TS_KIND];
    v[283] = tg.nx.on;
    v[284] = tg.nh;
    for (i = 0, v[285] = 0; i < 15u; i++)
        v[285] |= (set2.fav[i][TS_TAG] == TF_FAV) << i;
    v[287] = ui.stab;                    /* (TAWA: SYNTH's part, its settings, the first saved track's) */
    v[288] = set2.syn[TFX_ACUT];
    v[289] = set2.syn[TFX_BDRV];
    v[290] = set2.syn[SY_LDEPTH];
    v[291] = (int)syn_rate();
    v[292] = set2.sfav[0][TFX_ACUT];
    v[293] = tg.pc.on;                   /* (TAWA: the PC's track waiting for its DROP, its bar line, its build) */
    v[294] = (int)tf_pc_left();
    v[295] = tg.barn;
    v[296] = b_style;                    /* (the build's style: the PC's own, DROP's kept) */
    v[297] = tg.gl.on;
    v[298] = scr.on && plat_ms() - scr.t <= SCR_IDLE_MS;   /* (TAWA: the PC's page looking at the screen) */
    v[299] = vo_has;
    v[300] = (int)(tv_playing() & 255u);
    v[301] = vo_sel;
    v[302] = set2.vs.n;
    v[303] = vo_pos;
    v[304] = set2.vo[vo_sel][TV_TUNE];
    v[286] = set2.tf[TS_SMP];                  /* (0.9.96: KDR KSN KHH KCP, a bit a drum: 1 snare, 2 hat, 4 clap) */
    v[161] = set.vinyl & 3u;             /* (0.9.54: VINYL BREAK's THRU, 0 BOTH 1 BREAK 2 KICK) */
    v[140] = kx2_at(set.kslot)->tok;     /* (0.9.45: the kick's TOK level) */
    v[141] = kx2_at(set.kslot)->gate;    /* (its TAIL GATE's division) */
    for (i = 0; i < sizeof W / sizeof W[0]; i++)
        if (!strcmp(what, W[i])) {
            *got = v[i];
            return 1;
        }
    return 0;
}
#endif
