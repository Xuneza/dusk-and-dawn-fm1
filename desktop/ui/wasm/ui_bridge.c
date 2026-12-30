/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn desktop interface: the bridge between the interface and the live engine.
 *
 * PARAMS below is the one list of controls. Each has a text id that must never change once released.
 * The interface reads the list at start, so a new control needs one line here and one line in src/layout.js.
 */
#include "../../engine/dd_engine.c"
#include <stdio.h>

#define EXPORT __attribute__((visibility("default")))
#define OFF(field)  ((int)offsetof(dd_engine, field))
#define LAYER(n, key) \
    { key ".voice",   OFF(snd.s.lay[n].engine),    0,   5, 0 }, { key ".level",  OFF(snd.s.lay[n].level),    0, 127, 0 }, \
    { key ".mute",    OFF(snd.s.lay[n].mute),      0,   1, 0 }, { key ".octave", OFF(snd.s.lay[n].octave),  -2,   2, 1 }, \
    { key ".tone",    OFF(snd.s.lay[n].cutoff),    0, 127, 0 }, { key ".timbre", OFF(snd.s.lay[n].timbre),   0, 127, 0 }, \
    { key ".detune",  OFF(snd.s.lay[n].detune),    0, 127, 0 }, { key ".attack", OFF(snd.s.lay[n].attack),   0, 127, 0 }, \
    { key ".release", OFF(snd.s.lay[n].decay),     0, 127, 0 }, { key ".breath", OFF(snd.s.lay[n].lfo_depth), 0, 127, 0 }, \
    { key ".breathrate", OFF(snd.s.lay[n].lfo_rate), 0, 127, 0 }, { key ".send", OFF(snd.s.lay[n].fx_send),  0, 127, 0 }, \
    { key ".activity", OFF(gen.lay_freq[n]),       0, 100, 0 }

typedef struct { const char *id; int offset, lo, hi, is_signed; } param_t;
static const param_t PARAMS[] = {
    LAYER(0, "drone"), LAYER(1, "shade"), LAYER(2, "bells"), LAYER(3, "atmos"),
    { "gen.density", OFF(gen.density), 0, 100, 0 },      { "gen.memory", OFF(gen.deja_vu), 0, 100, 0 },
    { "gen.drift",   OFF(gen.drift), 0, 100, 0 },        { "gen.pace",   OFF(gen.pace), 0, 100, 0 },
    { "gen.hold",    OFF(gen.sustain_hold), 0, 100, 0 }, { "gen.spread", OFF(gen.spread), 0, 100, 0 },
    { "gen.ghost",   OFF(gen.ghost), 0, 100, 0 },        { "gen.evolve", OFF(gen.evolve), 0, 100, 0 },
    { "gen.lock",    OFF(gen.motif_lock), 0, 1, 0 },     { "gen.snap",   OFF(gen.scale_lock), 0, 1, 0 },
    { "gen.scale",   OFF(gen.scale), 0, 8, 0 },          { "gen.root",   OFF(gen.root), 0, 11, 0 },
    { "gen.tempo",   OFF(gen.bpm), 32, 84, 0 },
    { "fx.size",     OFF(snd.s.fx.verb_size), 0, 127, 0 },    { "fx.shimmer", OFF(snd.s.fx.verb_shimmer), 0, 127, 0 },
    { "fx.damp",     OFF(snd.s.fx.verb_damp), 0, 127, 0 },    { "fx.reverb",  OFF(snd.s.fx.verb_mix), 0, 127, 0 },
    { "fx.echotime", OFF(snd.s.fx.dly_time), 0, 127, 0 },     { "fx.echo",    OFF(snd.s.fx.dly_fb), 0, 127, 0 },
    { "fx.wow",      OFF(snd.s.fx.tape_wow), 0, 127, 0 },     { "fx.warmth",  OFF(snd.s.fx.tape_drive), 0, 127, 0 },
    { "fx.tilt",     OFF(snd.s.fx.master_filt), 0, 127, 0 },  { "fx.width",   OFF(snd.s.fx.stereo_width), 0, 127, 0 },
    { "fx.dust",     OFF(snd.s.fx.tape_dust), 0, 127, 0 },    { "fx.duck",    OFF(snd.s.fx.tail_duck), 0, 127, 0 },
    { "fx.freeze",   OFF(snd.s.fx.freeze), 0, 1, 0 },
    { "master.volume", OFF(snd.s.master_vol), 0, 127, 0 },
    /* offset -1: not a plain byte in the engine */
    { "fx.submerge", -1, 0, 1, 0 }, { "fx.surge", -1, 0, 1, 0 },
    { "master.sorrow", -1, 0, 100, 0 }, { "journey.speed", -1, 0, 4, 0 }, { "journey.play", -1, 0, 1, 0 },
};
enum { NPARAM = sizeof PARAMS / sizeof *PARAMS, P_VIRTUAL = NPARAM - 5, P_SUBMERGE = P_VIRTUAL, P_SURGE, P_SORROW, P_SPEED, P_PLAY };

static dd_engine *E;
static int   speed = DD_NORMAL, hush;     /* hush: after a panic nothing sounds, weather included, until the music plays again */
static float out_l[2048], out_r[2048], peak[2], meter[4];
static int32_t params[NPARAM], motif[32], gates[4];
static double tele[24];
static char text[4096];

EXPORT void ui_init(void) { if (E) dd_destroy(E); E = dd_create(); speed = DD_NORMAL; hush = 0; }

EXPORT int32_t ui_get(int i)
{
    if (i < 0 || i >= NPARAM) return 0;
    if (i >= P_VIRTUAL) switch (i) {
        case P_SUBMERGE: return (E->snd.s.fx.perf_flags & PFX_DEEPLP) != 0;
        case P_SURGE:    return (E->snd.s.fx.perf_flags & PFX_SHIMMER) != 0;
        case P_SORROW:   return (int32_t)(E->snd.hd.sorrow * 100.0f + 0.5f);
        case P_SPEED:    return speed;
        default:         return E->gen.playing;
    }
    const uint8_t *b = (const uint8_t *)E + PARAMS[i].offset;
    return PARAMS[i].is_signed ? (int8_t)*b : *b;
}

static void flag(uint8_t bit, int on) { uint8_t *f = &E->snd.s.fx.perf_flags; *f = (uint8_t)(on ? *f | bit : *f & ~bit); }

EXPORT void ui_set(int i, int v)
{
    if (i < 0 || i >= NPARAM) return;
    v = v < PARAMS[i].lo ? PARAMS[i].lo : (v > PARAMS[i].hi ? PARAMS[i].hi : v);
    gen_engine_t *g = &E->gen; synth_t *s = &E->snd.s;
    if (i >= P_VIRTUAL) {
        if (i == P_SUBMERGE)    flag(PFX_DEEPLP, v);
        else if (i == P_SURGE)  flag(PFX_SHIMMER, v);
        else if (i == P_SORROW) dd_set_sorrow(E, v / 100.0f);
        else if (i == P_SPEED)  { speed = v; if (g->playing) dd_set_speed(E, v); }
        else if (v != g->playing) {
            g->playing = (uint8_t)v;
            dd_set_speed(E, v ? speed : DD_FROZEN);      /* the journey waits while the music is paused */
            if (!v) gen_stop_voices(g, s);
            else { g->sample_acc = g->step_samples; if (g->lay_freq[LAY_DRONE]) synth_note_on_ex(s, LAY_DRONE, (uint8_t)(48u + g->root), 90, VOICE_OWNER_GEN); }
        }
        return;
    }
    ((uint8_t *)E)[PARAMS[i].offset] = (uint8_t)v;
    s->gen_sustain_hold = g->sustain_hold; s->gen_ghost = g->ghost;
    gen_sync_synth_dna(g, s); gen_update_tempo(g);
}

EXPORT void ui_world(int w)            { dd_set_world(E, w); }
EXPORT void ui_preset(int i)           { dd_set_preset(E, i); }
EXPORT void ui_seed(uint32_t seed)     { dd_set_seed(E, seed); E->gen.sample_acc = E->gen.step_samples; }
EXPORT void ui_roll(uint32_t entropy)  { gen_roll_seed(&E->gen, &E->snd.s, entropy); }
EXPORT void ui_key(int note)           { note = note < 24 ? 24 : (note > 108 ? 108 : note); gen_inject_key_seed(&E->gen, &E->snd.s, (uint8_t)note); }
EXPORT void ui_mutate(void)            { gen_mutate(&E->gen); }
EXPORT void ui_travel(int phase, float position) { dd_set_phase(E, phase, position); }

/* Cut everything that sounds: notes, weather, reverb, echo and frozen tails. The world and its settings stay; the music waits for play. */
EXPORT void ui_panic(void)
{
    hd_engine *h = &E->snd.hd; const float sorrow = h->sorrow; const uint32_t hash = h->hash, events = h->events, seed = h->seed;
    ui_set(P_PLAY, 0); synth_all_notes_off(&E->snd.s);
    E->snd.s.fx.freeze = 0;
    hd_init(h, seed); h->sorrow = sorrow; h->hash = hash; h->events = events;
    memset(E->out, 0, sizeof E->out); memset(meter, 0, sizeof meter); E->pos = DD_BLOCK; hush = 1;
}

/* motif: 16 scale degrees, 16 octaves. Written back by ui_motif_put when a saved world is opened. */
EXPORT int32_t *ui_motif(void) { for (int i = 0; i < 16; i++) { motif[i] = E->gen.turing_deg[i]; motif[16 + i] = E->gen.turing_oct[i]; } return motif; }
EXPORT int32_t *ui_gates(void) { for (int i = 0; i < 4; i++) gates[i] = E->gen.gate_mask[i]; return gates; }
EXPORT void ui_motif_put(void)
{
    const int n = AMBIENT_SCALES[E->gen.scale % SCALE_COUNT].count;
    for (int i = 0; i < 16; i++) { E->gen.turing_deg[i] = (uint8_t)((uint32_t)motif[i] % (uint32_t)n); int o = motif[16 + i]; E->gen.turing_oct[i] = (int8_t)(o < -1 ? -1 : (o > 1 ? 1 : o)); }
    for (int i = 0; i < 4; i++) E->gen.gate_mask[i] = (uint16_t)gates[i];
}

EXPORT float *ui_left(void)  { return out_l; }
EXPORT float *ui_right(void) { return out_r; }
EXPORT void ui_render(int frames)
{
    if (frames > 2048) frames = 2048;
    if (E->gen.playing) hush = 0;
    if (hush) { memset(out_l, 0, sizeof out_l); memset(out_r, 0, sizeof out_r); return; }
    dd_process(E, out_l, out_r, frames);
    for (int i = 0; i < frames; i++) { float a = fabsf(out_l[i]), b = fabsf(out_r[i]); if (a > peak[0]) peak[0] = a; if (b > peak[1]) peak[1] = b; }
    float now[4] = { 0 };
    for (int i = 0; i < HD_VOICES; i++) { const hd_voice *v = &E->snd.hd.v[i]; if (v->on && v->layer < 3) now[v->layer] += v->env * v->vel; }
    for (int i = 0; i < 3; i++) now[i] *= E->snd.hd.gain[i];
    now[3] = E->snd.hd.gain[3] * (0.35f + 0.65f * E->snd.hd.storm);
    for (int i = 0; i < 4; i++) meter[i] += (now[i] - meter[i]) * 0.25f;
}

EXPORT int32_t *ui_params(void) { for (int i = 0; i < NPARAM; i++) params[i] = ui_get(i); return params; }

/* What the interface shows. Order is fixed; see TELE in src/engine.js. */
EXPORT double *ui_telemetry(void)
{
    const gen_engine_t *g = &E->gen; int n = 0;
    tele[n++] = dd_world(E); tele[n++] = dd_seed(E); tele[n++] = dd_phase(E); tele[n++] = dd_journey_seconds(E);
    tele[n++] = g->culmination / 127.0; for (int i = 0; i < 4; i++) tele[n++] = meter[i];
    tele[n++] = peak[0]; tele[n++] = peak[1]; tele[n++] = g->cur_chord_root; tele[n++] = g->tick_count;
    tele[n++] = 44118.0 * 60.0 / (g->step_samples ? g->step_samples : 1); tele[n++] = dd_note_count(E); tele[n++] = g->seed_meter; tele[n++] = g->last_input_midi;
    peak[0] = peak[1] = 0.0f;
    return tele;
}

/* Everything with a name, as JSON, so the interface never keeps its own copy of the engine's tables */
static char *put(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *name(char *p, const char *s) { *p++ = '"'; char *q = p; while (*s) *p++ = *s++; while (p > q && p[-1] == ' ') p--; *p++ = '"'; return p; }
EXPORT const char *ui_param(int i)
{
    if (i < 0 || i >= NPARAM) return "";
    char num[64]; char *p = name(put(text, "{\"id\":"), PARAMS[i].id);
    snprintf(num, sizeof num, ",\"lo\":%d,\"hi\":%d}", PARAMS[i].lo, PARAMS[i].hi); *put(p, num) = 0; return text;
}
EXPORT const char *ui_names(void)
{
    char *p = put(text, "{\"worlds\":["), num[48]; int i, l;
    for (i = 0; i < (int)REALM_COUNT; i++) { if (i) *p++ = ','; p = name(put(p, "{\"name\":"), DARK_REALMS[i].name); p = name(put(p, ",\"lore\":"), DARK_REALMS[i].lore); snprintf(num, sizeof num, ",\"seed\":%u,\"theme\":%u}", (unsigned)DARK_REALMS[i].seed, DARK_REALMS[i].theme); p = put(p, num); }
    p = put(p, "],\"voices\":[");
    for (l = 0; l < 4; l++) { if (l) *p++ = ','; *p++ = '['; for (i = 0; i < 6; i++) { if (i) *p++ = ','; p = name(p, ENGINE_NAMES[l][i]); } *p++ = ']'; }
    p = put(p, "],\"scales\":["); for (i = 0; i < (int)SCALE_COUNT; i++) { if (i) *p++ = ','; p = name(p, AMBIENT_SCALES[i].name); }
    p = put(p, "],\"roots\":["); for (i = 0; i < 12; i++) { if (i) *p++ = ','; p = name(p, NOTE_NAMES[i]); }
    p = put(p, "],\"presets\":["); for (i = 0; i < dd_preset_count(); i++) { if (i) *p++ = ','; p = name(p, dd_preset_name(i)); }
    snprintf(num, sizeof num, "],\"opening\":%d}", dd_opening_preset()); *put(p, num) = 0; return text;
}
