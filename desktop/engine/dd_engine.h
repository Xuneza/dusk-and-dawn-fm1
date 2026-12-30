/* SPDX-License-Identifier: MPL-2.0
 * Dusk & Dawn desktop engine: the public interface. Works from C and C++.
 * Any number of engines can run at once, each on its own thread. dd_process never allocates or locks.
 * Setters are not thread-safe: call them from the audio thread, between calls to dd_process.
 */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DD_RATE  44118   /* the engine's own sample rate; the host wrapper converts */
#define DD_BLOCK 256     /* the composer steps in blocks of this size, whatever the host asks for */
#define DD_LATENCY 256   /* look-ahead of the limiter, in samples */

typedef struct dd_engine dd_engine;
enum { DD_FROZEN = 0, DD_SLOW, DD_NORMAL, DD_SWIFT, DD_HASTE };

dd_engine *dd_create(void);                       /* opens with a sad preset, at Dawn of the First Day */
void       dd_destroy(dd_engine *e);
void       dd_set_world(dd_engine *e, int world); /* 0..11, with that world's own seed */
int         dd_preset_count(void);
const char *dd_preset_name(int preset);
int         dd_opening_preset(void);         /* the one a new engine starts with */
void        dd_set_preset(dd_engine *e, int preset); /* world, seed, melody register and, for some, where the journey starts */
void       dd_set_melody_octave(dd_engine *e, int octave); /* -1 = the low, sadder melody, 0 = as written; choosing a world resets it */
void       dd_set_seed(dd_engine *e, uint32_t seed);
void       dd_set_phase(dd_engine *e, int phase, float position); /* 0..9, and 0..1 within the phase */
void       dd_set_speed(dd_engine *e, int speed); /* DD_FROZEN .. DD_HASTE */
void       dd_set_sorrow(dd_engine *e, float amount); /* 0 = plain mix .. 1 = heaviest (the default) */
void       dd_solo(dd_engine *e, int layer);      /* 0..3, or -1 for all */
void       dd_process(dd_engine *e, float *left, float *right, int frames); /* any number of frames */

int        dd_world(const dd_engine *e);
uint32_t   dd_seed(const dd_engine *e);
int        dd_phase(const dd_engine *e);
double     dd_journey_seconds(const dd_engine *e); /* 0..1200 */
uint32_t   dd_note_hash(const dd_engine *e);       /* fingerprint of every note played so far */
uint32_t   dd_note_count(const dd_engine *e);
#ifdef __cplusplus
}
#endif
