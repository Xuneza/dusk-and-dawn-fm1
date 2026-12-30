/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn desktop engine: the FM-1's composer, the desktop sound, and the three-day journey.
 */
#define NOCTURNE_HOST 1
#include <stdlib.h>
#include <string.h>
#include "dd_engine.h"
#include "../../firmware/synth.h"
#include "dd_hd.h"

/* The composer only ever sees a synth_t. It is the first member here, so the hooks can find the voices from it. */
typedef struct { synth_t s; hd_engine hd; } dd_sound;
#define DD_HD(s) (&((dd_sound *)(void *)(s))->hd)

/* Every note the firmware's sequencer plays also goes to the desktop voices */
static void dd_on(synth_t *s, uint8_t l, uint8_t n, uint8_t v, uint8_t o)  { synth_note_on_ex(s, l, n, v, o); hd_note_on(DD_HD(s), s, l, n, v); }
static void dd_off(synth_t *s, uint8_t l, uint8_t n, uint8_t o)            { synth_note_off_ex(s, l, n, o); hd_note_off(DD_HD(s), l, n); }
static void dd_release(synth_t *s, uint8_t o)                              { synth_release_owner(s, o); hd_all_off(DD_HD(s)); }
static void dd_silence(synth_t *s)                                         { synth_all_notes_off(s); hd_all_off(DD_HD(s)); }
#define synth_note_on_ex    dd_on
#define synth_note_off_ex   dd_off
#define synth_release_owner dd_release
#define synth_all_notes_off dd_silence
#include "../../firmware/gen_engine.h"

struct dd_engine {
    dd_sound     snd;                 /* must stay first */
    gen_engine_t gen;
    double       journey;             /* position in the three days, in samples at normal speed */
    int          speed, solo;
    float        out[2][DD_BLOCK];
    int          pos;                 /* next unread sample in out */
};

static const double DD_SPEED[5] = { 0.0, 0.5, 1.0, 3.0, 12.0 };   /* same steps as the FM-1 */

/* The journey runs on audio time, so it continues with the window closed and is right in an offline export.
 * Same rules as app_sync_cycle_phase in firmware/app_core.h. */
static void dd_journey(dd_engine *e, int frames)
{
    gen_engine_t *g = &e->gen; synth_t *s = &e->snd.s;
    const double total = CYCLE_TOTAL_MS / 1000.0 * DD_RATE;
    e->journey += frames * DD_SPEED[e->speed];
    if (e->journey >= total) {
        e->journey -= total;
        if (g->cycle_phase == CYCLE_PHASE_COUNT - 1u) { gen_on_dawn_rebirth(g, s); return; }
    }
    uint32_t ms = (uint32_t)(e->journey * 1000.0 / DD_RATE), ph = ms / CYCLE_PHASE_MS;
    if (ph >= CYCLE_PHASE_COUNT) ph = CYCLE_PHASE_COUNT - 1u;
    uint32_t culm = 0u;
    if (ph == CYCLE_PHASE_COUNT - 1u) {
        const uint32_t start = CYCLE_PHASE_MS * 88u / 100u, in = ms % CYCLE_PHASE_MS;
        if (in >= start) { culm = (in - start) * 127u / (CYCLE_PHASE_MS - start); if (culm > 127u) culm = 127u; }
    }
    g->culmination = (uint8_t)culm;
    if (ph != g->cycle_phase) {
        g->cycle_phase = (uint8_t)ph; g->culm_toll_stage = 0u; g->final_ost_step = 0u;
        g->director_phase = (uint8_t)(ph < 3u ? 0u : (ph < 6u ? 1u : (ph < 9u ? 2u : 3u)));
        if (ph < CYCLE_PHASE_COUNT - 1u) s->culmination_shimmer = 0u;
        gen_update_tempo(g);
        return;
    }
    s->culmination_shimmer = (uint8_t)culm;
    if (ph == CYCLE_PHASE_COUNT - 1u && g->playing && !s->lay[LAY_BELLS].mute && g->lay_freq[LAY_BELLS] > 0u) {
        if (culm >= 36u && g->culm_toll_stage == 0u)      { g->culm_toll_stage = 1u; dd_on(s, LAY_BELLS, (uint8_t)(60u + g->root % 12u), 100u, VOICE_OWNER_GEN); }
        else if (culm >= 84u && g->culm_toll_stage == 1u) { g->culm_toll_stage = 2u; dd_on(s, LAY_BELLS, (uint8_t)(67u + g->root % 12u), 108u, VOICE_OWNER_GEN); }
    }
}

static dd_engine *dd_new(void)
{
    dd_engine *e = (dd_engine *)calloc(1, sizeof *e);
    if (!e) return NULL;
    hd_init(&e->snd.hd, 118403u);
    synth_init(&e->snd.s);
    gen_init(&e->gen, &e->snd.s, NULL);
    e->speed = DD_NORMAL; e->solo = -1; e->pos = DD_BLOCK;
    return e;
}
void dd_destroy(dd_engine *e) { free(e); }

void dd_set_world(dd_engine *e, int world) { gen_apply_realm(&e->gen, &e->snd.s, (uint8_t)(world < 0 ? 0 : world % (int)REALM_COUNT), NULL); }
void dd_set_seed(dd_engine *e, uint32_t seed) { gen_rebuild_from_seed(&e->gen, seed % 1000000u); gen_sync_synth_dna(&e->gen, &e->snd.s); gen_update_tempo(&e->gen); }
void dd_set_phase(dd_engine *e, int phase, float position)
{
    phase = phase < 0 ? 0 : (phase > 9 ? 9 : phase); position = position < 0.0f ? 0.0f : (position > 0.999f ? 0.999f : position);
    e->journey = (phase + (double)position) * (CYCLE_PHASE_MS / 1000.0) * DD_RATE + 64.0;   /* just inside, clear of rounding */
}
void dd_set_melody_octave(dd_engine *e, int octave) { e->snd.s.lay[LAY_BELLS].octave = (int8_t)clamp_i32(octave, -2, 2); }

/* ---- Presets: the 12 worlds, the same worlds with the melody an octave down, and the 4 soundtrack recordings ---- */
#define DD_NO_SEED 0xFFFFFFFFu
typedef struct { const char *name; uint32_t seed; uint8_t world; int8_t octave, phase; uint8_t bpm, density, deja_vu, verb, shimmer, echo; } dd_preset;
#define DD_WORLD(n, w)  { n, DD_NO_SEED, w, 0, -1, 0, 0, 0, 0, 0, 0 }
#define DD_LOW(n, w)    { n " (LOW MELODY)", DD_NO_SEED, w, -1, -1, 0, 0, 0, 0, 0, 0 }
static const dd_preset DD_PRESETS[] = {
    DD_WORLD("ASHEN DAWN", 0),  DD_WORLD("HOLLOW ROAD", 1), DD_WORLD("LANTERN LOW", 2), DD_WORLD("MUD & REEDS", 3),
    DD_WORLD("RAIN REQUIEM", 4), DD_WORLD("CINDER PEAK", 5), DD_WORLD("SUNK CHORUS", 6), DD_WORLD("EMBER VIGIL", 7),
    DD_WORLD("WALTZ ASHES", 8), DD_WORLD("EMPTY GRAVE", 9), DD_WORLD("MOSS CRADLE", 10), DD_WORLD("FINAL VIGIL", 11),
    DD_LOW("ASHEN DAWN", 0),    DD_LOW("HOLLOW ROAD", 1),   DD_LOW("LANTERN LOW", 2),   DD_LOW("MUD & REEDS", 3),
    DD_LOW("RAIN REQUIEM", 4),   DD_LOW("CINDER PEAK", 5),   DD_LOW("SUNK CHORUS", 6),   DD_LOW("EMBER VIGIL", 7),
    DD_LOW("WALTZ ASHES", 8),   DD_LOW("EMPTY GRAVE", 9),   DD_LOW("MOSS CRADLE", 10),  DD_LOW("FINAL VIGIL", 11),
    { "SOUNDTRACK: MUD & REEDS",      167129u, 3, 0, 0, 45, 56, 79, 116, 61, 74 },
    { "SOUNDTRACK: ASHEN DAWN",       561321u, 0, 0, 0, 47, 57, 79, 114, 52, 72 },
    { "SOUNDTRACK: RAIN REQUIEM",     626738u, 4, 0, 6, 41, 51, 72, 115, 58, 76 },
    { "SOUNDTRACK: FINAL HOUR ELEGY", 250921u, 9, 0, 9, 38, 54, 82, 123, 60, 80 },
    { "ELEGY FROM DAWN",              250921u, 9, 0, 0, 38, 54, 82, 118, 50, 74 },   /* the elegy's music, from the first morning */
};
#define DD_OPENING 28
int dd_preset_count(void) { return (int)(sizeof DD_PRESETS / sizeof DD_PRESETS[0]); }
const char *dd_preset_name(int i) { return i >= 0 && i < dd_preset_count() ? DD_PRESETS[i].name : ""; }
void dd_set_preset(dd_engine *e, int i)
{
    if (i < 0 || i >= dd_preset_count()) return;
    const dd_preset *p = &DD_PRESETS[i]; gen_engine_t *g = &e->gen; synth_t *s = &e->snd.s;
    dd_set_world(e, p->world);
    dd_set_melody_octave(e, p->octave);
    if (p->seed != DD_NO_SEED) {
        dd_set_seed(e, p->seed);
        g->bpm = p->bpm; g->density = p->density; g->deja_vu = p->deja_vu; gen_update_tempo(g);
        s->fx.verb_size = p->verb; s->fx.verb_shimmer = p->shimmer; s->fx.dly_fb = p->echo;
    }
    if (p->phase >= 0) dd_set_phase(e, p->phase, 0.0f);
}
int dd_opening_preset(void) { return DD_OPENING; }

dd_engine *dd_create(void) { dd_engine *e = dd_new(); if (e) dd_set_preset(e, DD_OPENING); return e; }

void dd_set_speed(dd_engine *e, int speed) { e->speed = speed < 0 ? 0 : (speed > 4 ? 4 : speed); }
void dd_set_sorrow(dd_engine *e, float amount) { e->snd.hd.sorrow = hd_clamp(amount, 0.0f, 1.0f); }
void dd_solo(dd_engine *e, int layer) { e->solo = layer > 3 ? 3 : layer; }

void dd_process(dd_engine *e, float *left, float *right, int frames)
{
    while (frames > 0) {
        if (e->pos == DD_BLOCK) {
            dd_journey(e, DD_BLOCK);
            gen_tick_audio(&e->gen, &e->snd.s, DD_BLOCK);
            hd_render(&e->snd.hd, &e->snd.s, e->out[0], e->out[1], DD_BLOCK, e->solo);
            e->pos = 0;
        }
        int n = DD_BLOCK - e->pos; if (n > frames) n = frames;
        memcpy(left, e->out[0] + e->pos, (size_t)n * sizeof(float)); memcpy(right, e->out[1] + e->pos, (size_t)n * sizeof(float));
        left += n; right += n; e->pos += n; frames -= n;
    }
}

int      dd_world(const dd_engine *e)           { return e->gen.realm; }
uint32_t dd_seed(const dd_engine *e)            { return e->gen.seed; }
int      dd_phase(const dd_engine *e)           { return e->gen.cycle_phase; }
double   dd_journey_seconds(const dd_engine *e) { return e->journey / DD_RATE; }
uint32_t dd_note_hash(const dd_engine *e)       { return e->snd.hd.hash; }
uint32_t dd_note_count(const dd_engine *e)      { return e->snd.hd.events; }
