/* SPDX-License-Identifier: MPL-2.0
 * Tests for the desktop engine. Usage: test_engine <notes|copies|journey|levels|presets|clicks> */
#include <stdio.h>
#include "../engine/dd_engine.c"

static int fails = 0;
#define CHECK(ok, ...) do { if (!(ok)) { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* The same notes as the FM-1: these fingerprints were made with the firmware's own synth running. */
static void t_notes(void)
{
    static const struct { uint32_t seed; uint8_t realm, bpm, density, deja_vu, phase, culm; uint32_t notes, hash; } P[4] = {
        { 167129u, 3, 45, 56, 79, 0,  0, 60, 0x29a6f77au }, { 561321u, 0, 47, 57, 79, 0,  0, 97, 0x6dc14669u },
        { 626738u, 4, 41, 51, 72, 6,  0, 43, 0x68ec5e5cu }, { 250921u, 9, 38, 54, 82, 9, 42, 71, 0x3c7f0abbu } };
    for (int i = 0; i < 4; i++) {
        dd_engine *e = dd_new(); gen_engine_t *g = &e->gen; synth_t *s = &e->snd.s;
        g->intro_hold = 1u; gen_apply_realm(g, s, P[i].realm, NULL); gen_rebuild_from_seed(g, P[i].seed);
        g->bpm = P[i].bpm; g->density = P[i].density; g->deja_vu = P[i].deja_vu; g->intro_hold = 0u; g->cycle_phase = P[i].phase; g->culmination = P[i].culm;
        gen_update_tempo(g); dd_on(s, LAY_DRONE, (uint8_t)(48u + g->root % 12u), 90u, VOICE_OWNER_GEN);
        for (uint32_t left = 64u * DD_RATE; left; ) { uint32_t n = left < DD_BLOCK ? left : DD_BLOCK; gen_tick_audio(g, s, n); left -= n; }
        CHECK(dd_note_hash(e) == P[i].hash && dd_note_count(e) == P[i].notes, "preset %d: %u notes %08x, expected %u notes %08x", i, dd_note_count(e), dd_note_hash(e), P[i].notes, P[i].hash);
        dd_destroy(e);
    }
}

/* Two copies that take turns must sound exactly like one copy alone, at any buffer size. */
static void t_copies(void)
{
    enum { N = 12 * DD_RATE }; static float a[2][N], b[2][N], c[2][N]; static const int SZ[6] = { 1, 37, 64, 441, 1024, 511 };
    dd_engine *x = dd_create(), *y = dd_create(), *z = dd_create(); dd_set_world(x, 5); dd_set_world(y, 5); dd_set_world(z, 7);
    dd_process(x, a[0], a[1], N);
    for (int at = 0, k = 0; at < N; k++) { int n = SZ[k % 6]; if (n > N - at) n = N - at; dd_process(y, b[0] + at, b[1] + at, n); dd_process(z, c[0] + at, c[1] + at, n); at += n; }
    CHECK(!memcmp(a, b, sizeof a), "a second copy or another buffer size changed the sound");
    CHECK(memcmp(a, c, sizeof a), "two different worlds sound identical");
    dd_destroy(x); dd_destroy(y); dd_destroy(z);
}

/* Three days at the fastest speed: all ten phases in order, then a new dawn with a new seed. */
static void t_journey(void)
{
    static float l[4096], r[4096]; dd_engine *e = dd_create(); dd_set_speed(e, DD_HASTE);
    uint32_t seed = dd_seed(e); int last = 0, order = 1, culm = 0; double t = 0.0, born = 0.0;
    while (t < 104.0) {
        dd_process(e, l, r, 4096); t += 4096.0 / DD_RATE; int p = dd_phase(e); if (e->gen.culmination > culm) culm = e->gen.culmination;
        if (p != last) { if (p != (last + 1) % 10) order = 0; if (p == 0) born = t; last = p; }
    }
    CHECK(order, "phases out of order"); CHECK(culm > 100, "the Final Hour never bloomed (%d)", culm);
    CHECK(born > 99.8 && born < 100.4, "new dawn after %.2f s, expected 100", born); CHECK(dd_seed(e) != seed, "the seed did not change at dawn");
    dd_set_speed(e, DD_FROZEN); double at = dd_journey_seconds(e); dd_process(e, l, r, 4096); CHECK(dd_journey_seconds(e) == at, "frozen time moved");
    dd_destroy(e);
}

static double loud(dd_engine *e, int sec, float *peak)
{
    static float l[DD_BLOCK], r[DD_BLOCK]; double p = 0.0; long n = 0; hd_svf k[2] = {{0}}; const hd_co c = hd_coef(120.0f, 1.41f, HD_BASE);
    for (int b = 0; b < sec * DD_RATE / DD_BLOCK; b++) {
        dd_process(e, l, r, DD_BLOCK);
        for (int i = 0; i < DD_BLOCK; i++) {
            if (!(fabsf(l[i]) < 2.0f && fabsf(r[i]) < 2.0f)) { *peak = 99.0f; return 0.0; }
            if (fabsf(l[i]) > *peak) *peak = fabsf(l[i]);
            if (fabsf(r[i]) > *peak) *peak = fabsf(r[i]);
            if (b > 1500) { float x = hd_hp(&k[0], &c, l[i]), y = hd_hp(&k[1], &c, r[i]); p += x * x + y * y; n += 2; }
        }
    }
    return 10.0 * log10(p / (n ? n : 1) + 1e-12);
}

/* Every world is about as loud as the others, and the worst settings stay under the ceiling and die away. */
static void t_levels(void)
{
    double lo = 99.0, hi = -99.0; float pk = 0.0f;
    for (int w = 0; w < 12; w++) { dd_engine *e = dd_create(); dd_set_world(e, w); dd_set_phase(e, w % 10, 0.0f); double d = loud(e, 25, &pk); if (d < lo) lo = d; if (d > hi) hi = d; dd_destroy(e); }
    printf("  worlds: %.1f to %.1f dB, highest peak %.2f\n", lo, hi, pk);
    CHECK(hi - lo < 5.0, "worlds differ by %.1f dB", hi - lo); CHECK(pk < 0.892f, "peak %.3f", pk);
    dd_engine *e = dd_create(); synth_t *s = &e->snd.s; memset(&s->fx, 127, sizeof s->fx); s->fx.freeze = 0; s->fx.perf_flags = 0; s->fx.master_filt = 64; s->master_vol = 127;
    for (int l = 0; l < 4; l++) { s->lay[l].level = s->lay[l].fx_send = s->lay[l].cutoff = s->lay[l].timbre = 127; e->gen.lay_freq[l] = 100; }
    e->gen.density = 100; e->gen.ghost = 100; pk = 0.0f; loud(e, 25, &pk); CHECK(pk < 0.892f, "everything at maximum peaks at %.3f", pk);
    e->gen.playing = 0; for (int l = 0; l < 4; l++) s->lay[l].mute = 1;
    s->fx.tape_dust = 0; hd_all_off(&e->snd.hd); pk = 0.0f; loud(e, 25, &pk); pk = 0.0f; loud(e, 2, &pk);
    CHECK(pk < 0.003f, "effects still ring at %.4f after 25 s of silence", pk); dd_destroy(e);
}

/* Every preset plays, at about the same loudness; the low versions play the same notes, one octave down. */
static void t_presets(void)
{
    double lo = 99.0, hi = -99.0; float pk = 0.0f; uint32_t hash[32]; const int n = dd_preset_count();
    CHECK(n == 29, "%d presets", n);
    for (int i = 0; i < n && i < 32; i++) {
        dd_engine *e = dd_new(); dd_set_preset(e, i); double d = loud(e, 18, &pk); hash[i] = dd_note_hash(e);
        if (d < lo) lo = d;
        if (d > hi) hi = d;
        CHECK(dd_preset_name(i)[0] && d > -40.0, "preset %d is silent or has no name", i);
        if (i >= 12 && i < 24) CHECK(hash[i] == hash[i - 12] && e->snd.s.lay[LAY_BELLS].octave == -1, "%s does not match its world", dd_preset_name(i));
        dd_set_world(e, 0); CHECK(e->snd.s.lay[LAY_BELLS].octave == 0, "the low melody leaked into the next world"); dd_destroy(e);
    }
    dd_engine *o = dd_create(); CHECK(dd_world(o) == 9 && dd_seed(o) == 250921u && dd_phase(o) == 0, "the opening preset is not loaded"); dd_destroy(o);
    printf("  presets: %.1f to %.1f dB, highest peak %.2f\n", lo, hi, pk);
    CHECK(hi - lo < 6.0, "presets differ by %.1f dB", hi - lo); CHECK(pk < 0.892f, "peak %.3f", pk);
}

/* A plain tone through the echo, reverb and shimmer must come out without ticks, also while settings jump. */
static void t_clicks(void)
{
    hd_fx *f = (hd_fx *)calloc(1, sizeof *f); float l[DD_BLOCK], r[DD_BLOCK], a[DD_BLOCK], b[DD_BLOCK]; double ph = 0.0, floor_ = 0.0, worst = 0.0; long n = 0; hd_svf h[2] = {{0}}; const hd_co c = hd_coef(9000.0f, 1.41f, HD_BASE);
    f->to.t60 = 5; f->to.shimmer = 0.5f; f->to.dampc = 0.3f; f->to.wet = 0.6f; f->to.dfb = 0.5f; f->to.wow = 10; f->to.send = 0.7f; f->to.in = 1; f->dtime = 12000;
    for (int k = 0; k < 40 * DD_RATE / DD_BLOCK; k++) {
        if (k % 700 == 699) { f->to.wet = f->to.wet > 0.5f ? 0.3f : 0.6f; f->to.wow = f->to.wow > 15 ? 10 : 22; f->to.shimmer = f->to.shimmer > 0.4f ? 0.2f : 0.5f; f->to.t60 = f->to.t60 > 4 ? 3 : 5; }
        for (int i = 0; i < DD_BLOCK; i++) { ph += 330.0 / DD_RATE; ph -= floor(ph); l[i] = r[i] = 0.2f * (float)sin(ph * 6.283185307); }
        hd_fx_run(f, l, r, a, b, DD_BLOCK);
        for (int i = 0; i < DD_BLOCK; i++) { float x = hd_hp(&h[1], &c, hd_hp(&h[0], &c, a[i])); if (k < 400) continue; floor_ += x * x; n++; if (fabsf(x) > worst) worst = fabsf(x); }
    }
    printf("  worst tick %.6f, background %.6f\n", worst, sqrt(floor_ / n));
    CHECK(worst < 0.0001, "the effects tick (%.6f)", worst); free(f);
}

int main(int argc, char **argv)
{
    const char *t = argc > 1 ? argv[1] : "";
    if (!strcmp(t, "notes")) t_notes(); else if (!strcmp(t, "copies")) t_copies(); else if (!strcmp(t, "journey")) t_journey();
    else if (!strcmp(t, "levels")) t_levels(); else if (!strcmp(t, "presets")) t_presets(); else if (!strcmp(t, "clicks")) t_clicks(); else { fprintf(stderr, "unknown test\n"); return 2; }
    printf("%s: %s\n", fails ? "FAIL" : "PASS", t);
    return fails != 0;
}
