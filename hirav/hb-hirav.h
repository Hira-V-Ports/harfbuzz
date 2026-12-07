/* software/ports/harfbuzz/hirav/hb-hirav.h -- what HarfBuzz as Hira-V builds it asks of the program it is built into,
 * and offers it (docs/Fonts.md 4.1, "Purity").
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * This HarfBuzz has nothing writable of its own (hirav/harfbuzz-hirav.cc), so one copy of it can serve every process.
 * What it must remember for a process -- the Unicode and OpenType function tables it makes on first use, the language
 * list, its scratch ("crap") pool -- it keeps in one block of that process's memory, which the embedder provides.
 */
#ifndef HB_HIRAV_H
#define HB_HIRAV_H

#ifdef __cplusplus
extern "C" {
#endif

/* THE EMBEDDER DEFINES THIS: the calling process's block for `key` (an address of HarfBuzz's own, the same in
 * every process), `bytes` long -- made the first time a process asks (zeroed, then init run on it), the same
 * block every time after, for as long as the process lives. Null when there is no memory for it. On Hira-V it is
 * libu's u::proc_local (lib/font/rt_c.cpp); on a host, a static block (one process). */
void *hirav_hb_process_state (const void *key, unsigned bytes, void (*init) (void *));

/* Makes this process's block now, if it is not made yet: false when there is no memory for it. Call it before any
 * other HarfBuzz function in a process (font.lib does, in font::create): every later lookup then finds the block,
 * and HarfBuzz never meets a process without one (it would stop there, on a trap). */
int hirav_hb_ready (void);

#ifdef __cplusplus
}
#endif

#endif /* HB_HIRAV_H */
