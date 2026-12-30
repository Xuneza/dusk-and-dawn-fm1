/* SPDX-License-Identifier: MPL-2.0
 * Renders the desktop engine to a WAV file, or measures its voices.
 *   dd_render play <world> <phase> <out.wav> [seconds] [seed|-1] [layer|-1]
 *   dd_render preset <number> <out.wav> [seconds]
 *   dd_render cal                        prints engine/dd_cal.inc (run it with that file zeroed)
 */
#include <stdio.h>
#include "../engine/dd_engine.c"

static void put(FILE *f, uint32_t v, int n) { while (n--) { fputc((int)(v & 255u), f); v >>= 8; } }

static int play(int argc, char **argv)
{
    const int pre = !strcmp(argv[1], "preset");
    if (argc < (pre ? 4 : 5)) return 2;
    dd_engine *e = dd_create(); const int sec = pre ? (argc > 4 ? atoi(argv[4]) : 60) : (argc > 5 ? atoi(argv[5]) : 60), seed = !pre && argc > 6 ? atoi(argv[6]) : -1; int n = sec * DD_RATE;
    if (!e) return 1;
    if (pre) dd_set_preset(e, atoi(argv[2]));
    else { dd_set_world(e, atoi(argv[2])); if (seed >= 0) dd_set_seed(e, (uint32_t)seed);
    dd_set_phase(e, atoi(argv[3]), 0.0f); dd_solo(e, argc > 7 ? atoi(argv[7]) : -1); }
    FILE *f = fopen(argv[pre ? 3 : 4], "wb"); if (!f) return 1;
    fwrite("RIFF", 1, 4, f); put(f, 36u + (uint32_t)n * 8u, 4); fwrite("WAVEfmt ", 1, 8, f); put(f, 16, 4); put(f, 3, 2); put(f, 2, 2); put(f, DD_RATE, 4); put(f, DD_RATE * 8, 4); put(f, 8, 2); put(f, 32, 2); fwrite("data", 1, 4, f); put(f, (uint32_t)n * 8u, 4);
    float l[DD_BLOCK], r[DD_BLOCK], x[DD_BLOCK * 2];
    while (n > 0) { int k = n < DD_BLOCK ? n : DD_BLOCK; dd_process(e, l, r, k); for (int i = 0; i < k; i++) { x[i * 2] = l[i]; x[i * 2 + 1] = r[i]; } fwrite(x, 8, (size_t)k, f); n -= k; }
    fclose(f); printf("world %d seed %06u  notes %u  score %08x\n", dd_world(e), dd_seed(e), dd_note_count(e), dd_note_hash(e)); dd_destroy(e);
    return 0;
}

/* Loudness of each voice when the layer plays its usual part, averaged over several worlds */
static int cal(void)
{
    static const float WANT[4] = { -25.0f, -24.0f, -22.0f, -36.0f };
    static const int WORLDS[4] = { 0, 3, 8, 11 };
    for (int lay = 0; lay < 4; lay++) {
        printf("    {");
        for (int v = 0; v < 6; v++) {
            double sum = 0.0; 
            for (int w = 0; w < 4; w++) {
                dd_engine *e = dd_create(); float d[4][2][DD_BLOCK], wl[DD_BLOCK], wr[DD_BLOCK]; double p = 0.0; int blocks = 40 * DD_RATE / DD_BLOCK; hd_svf k[2] = {{0}};
                dd_set_world(e, WORLDS[w]); e->snd.s.lay[lay].engine = (uint8_t)v;
                if (lay == LAY_BELLS) { e->snd.s.lay[lay].attack = v == 1 ? 42 : (v == 3 ? 46 : 10); e->snd.s.lay[lay].decay = v == 1 ? 104 : 108; }
                hd_all_off(&e->snd.hd); 
                const hd_co c = hd_coef(150.0f, 1.41f, HD_BASE);      /* rough loudness weighting */
                for (int b = 0; b < blocks; b++) {
                    synth_t *s = &e->snd.s; memset(d, 0, sizeof d); gen_tick_audio(&e->gen, s, DD_BLOCK); hd_controls(&e->snd.hd, s, DD_BLOCK / HD_BASE);
                    s->lfo_ph[lay] += synth_lfo_inc(s->lay[lay].lfo_rate) * DD_BLOCK;
                    hd_layer(&e->snd.hd, s, lay, d[lay][0], d[lay][1], wl, wr, DD_BLOCK, e->snd.hd.time); e->snd.hd.time += DD_BLOCK / HD_BASE;
                    if (b > blocks / 5) for (int i = 0; i < DD_BLOCK; i++) { float x = d[lay][0][i] + wl[i], y = d[lay][1][i] + wr[i]; if (lay) { x = hd_hp(&k[0], &c, x); y = hd_hp(&k[1], &c, y); } p += x * x + y * y; }
                }
                sum += 10.0 * log10(p / (blocks * 0.8 * DD_BLOCK * 2.0) + 1e-12); dd_destroy(e);
            }
            printf(" %.1ff%s", WANT[lay] - sum / 4.0, v < 5 ? "," : "");
        }
        printf(" },\n"); fflush(stdout);
    }
    return 0;
}

int main(int argc, char **argv)
{
    int r = argc > 1 && !strcmp(argv[1], "cal") ? cal() : (argc > 1 && (!strcmp(argv[1], "play") || !strcmp(argv[1], "preset")) ? play(argc, argv) : 2);
    if (r == 2) fprintf(stderr, "usage: dd_render play <world> <phase> <out.wav> [seconds] [seed|-1] [layer|-1]\n       dd_render cal\n");
    return r;
}
