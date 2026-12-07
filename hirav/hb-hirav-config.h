/* software/ports/harfbuzz/hirav/hb-hirav-config.h -- HarfBuzz as font.lib carries it (docs/Fonts.md "HarfBuzz").
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Included by hb-config.hh after its profiles (HB_CONFIG_OVERRIDE_H), before their closure. The build defines HB_TINY
 * (HB_LEAN + HB_MINI: no thread safety, no AAT, no legacy kern/fallback shaping, no glyph IDs past 64K, no subsetting
 * hooks, no getenv/setlocale/atexit/errno, size-optimised tables); this gives back what font.lib needs of it:
 *
 *   draw    hb_font_draw_glyph: outlines for the rasteriser (glyf, CFF, CFF2) -- HB_LEAN takes it out with no
 *           rasteriser backend configured
 *   var     variable fonts: hb_font_set_variations (fvar/gvar/HVAR/avar...)
 *   name    the name table: a face's family and style for the programs that list fonts
 *
 * And keeps out what it does not need: colour (COLR/CPAL, paint), bitmaps (CBDT/sbix), SVG, math, the meta and BASE
 * tables, vertical layout, hinting, buffer serialisation, the font-file opener (font.lib reads files itself).
 */
#undef HB_NO_DRAW
#undef HB_NO_VAR
#undef HB_NO_NAME
#undef HB_NO_OUTLINE

/* NOTHING WRITABLE (docs/Fonts.md 4.1; hirav/hb-hirav-pure.hh, hirav/harfbuzz-hirav.cc): one copy of HarfBuzz serves
 * every process. Two of its globals are named before any header declares them, so these come first:
 *
 *   _hb_CrapPool  the scratch HarfBuzz writes out-of-range stores into (hb-null.hh): each process's own, in its
 *                 block. hb-null.hh's `extern uint64_t _hb_CrapPool[N]` so declares a function returning a pointer
 *                 to the array, which Crap () calls; harfbuzz-hirav.cc defines it (and turns hb-static.cc's
 *                 definition into an unused constant).
 *   endchar_str   a pointer the subsetter alone reads (hb-cff-interp-common.hh, hb-static.cc), never written: a
 *                 function so declared, never defined (nothing this build compiles calls it), and hb-static.cc's
 *                 definition an unused constant. */
#define _hb_CrapPool (*hirav_hb_crap_pool ())
#define endchar_str (*hirav_hb_endchar_str ())
