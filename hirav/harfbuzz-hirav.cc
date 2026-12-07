// software/ports/harfbuzz/hirav/harfbuzz-hirav.cc -- HarfBuzz's own unity build (src/harfbuzz.cc), cut to the sources
// font.lib compiles: the OpenType shaper and its complex-script shapers, the OpenType font functions, draw (outlines
// for glyf, CFF, CFF2 and VARC), variations, the name table. Left out: the platform backends (CoreText, DirectWrite,
// GDI, Uniscribe, FreeType, GLib, Graphite, wasm, Cairo), colour and paint, math, meta, style, AAT, buffer
// serialisation and verification, subsetting. (The face builder and metrics stay: the font functions call them.) Built with HB_TINY and hb-hirav-config.h
// (software/Makefile, docs/Fonts.md "HarfBuzz"); its include path is the port's src/.
//
// NOTHING WRITABLE (docs/Fonts.md 4.1, "Purity"), HarfBuzz's files unchanged: what HarfBuzz keeps in writable globals
// is either the process's -- in one block of its memory (hb-hirav.h: the embedder's hirav_hb_process_state) -- or
// constant:
//   - the static lazy loaders (the Unicode and OpenType function tables, the draw pens, the shaper lists): in the
//     block, one a Subclass (hb-hirav-pure.hh's hb_lazy_loader_t specialisation);
//   - the language list (hb-common.cc's langs and last_found_lang): in the block, by name (the macros below);
//   - the crap pool (hb-null.hh): in the block (hb-hirav-config.h's _hb_CrapPool, defined below);
//   - the caches -- hb_ot_tags_from_language's last indices, hb_language_get_default's answer -- turned off
//     (hirav_hb_hint_t): they are hints;
//   - endchar_str: never written, and only the subsetter (not built) reads it: gone (hb-hirav-config.h);
//   - the Null objects and the default function tables whose types have `mutable` members (reference counts an
//     inert object never writes): constants all the same, moved to read-only sections by the build (software/Makefile,
//     HB_RO_SECTIONS), as C++ cannot place them there itself.
// tools/hvlink --pure checks the result: font.lib links with nothing writable, or not at all.
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#include "hb.hh"
#include "hb-machinery.hh"
#include "hb-hirav-pure.hh"

#include "OT/Var/VARC/VARC.cc"
#include "hb-blob.cc"
#include "hb-buffer.cc"
// the language list in the process's block; the default language's cache off
#define langs (*hirav_hb_langs ())
#define last_found_lang (*hirav_hb_last_found_lang ())
#define hb_atomic_t hirav_hb_common_atomic_t
#include "hb-common.cc"
#undef hb_atomic_t
#undef last_found_lang
#undef langs
#include "hb-draw.cc"
#include "hb-face-builder.cc"
#include "hb-face.cc"
#include "hb-font.cc"
#include "hb-map.cc"
#include "hb-number.cc"
#include "hb-ot-cff1-table.cc"
#include "hb-ot-cff2-table.cc"
#include "hb-ot-face.cc"
#include "hb-ot-font.cc"
#include "hb-ot-layout.cc"
#include "hb-ot-map.cc"
#include "hb-ot-metrics.cc"
#include "hb-ot-name.cc"
#include "hb-ot-shape-fallback.cc"
#include "hb-ot-shape-normalize.cc"
#include "hb-ot-shape.cc"
#include "hb-ot-shaper-arabic.cc"
#include "hb-ot-shaper-default.cc"
#include "hb-ot-shaper-hangul.cc"
#include "hb-ot-shaper-hebrew.cc"
#include "hb-ot-shaper-indic-table.cc"
#include "hb-ot-shaper-indic.cc"
#include "hb-ot-shaper-khmer.cc"
#include "hb-ot-shaper-myanmar.cc"
#include "hb-ot-shaper-syllabic.cc"
#include "hb-ot-shaper-thai.cc"
#include "hb-ot-shaper-use.cc"
#include "hb-ot-shaper-vowel-constraints.cc"
// hb_ot_tags_from_language's three last-index caches off
#define hb_atomic_t const hirav_hb_hint_t
#include "hb-ot-tag.cc"
#undef hb_atomic_t
#include "hb-ot-var.cc"
#include "hb-outline.cc"
#include "hb-set.cc"
#include "hb-shape-plan.cc"
#include "hb-shape.cc"
#include "hb-shaper.cc"
// its _hb_CrapPool and endchar_str definitions unused constants (the pool is the process's: hirav_hb_crap_pool below)
#pragma push_macro ("_hb_CrapPool")
#pragma push_macro ("endchar_str")
#undef _hb_CrapPool
#undef endchar_str
#define _hb_CrapPool const hirav_hb_crap_pool_unused
#define endchar_str const hirav_hb_endchar_str_unused
#include "hb-static.cc"
#pragma pop_macro ("endchar_str")
#pragma pop_macro ("_hb_CrapPool")
#include "hb-ucd.cc"
#include "hb-unicode.cc"

// ---- The process's block ----------------------------------------------------------------------------------------------

namespace {

constexpr unsigned kStatics = 16;           // static loaders a process may have (font.lib's build makes 8)

struct hirav_hb_state_t
{
  uint64_t crap[(HB_NULL_POOL_SIZE + sizeof (uint64_t) - 1) / sizeof (uint64_t)];
  hb_atomic_t<hb_language_item_t *> langs;
  hb_atomic_t<hb_language_item_t *> last_found_lang;
  struct { const void *key; alignas (void *) unsigned char obj[2 * sizeof (void *)]; } statics[kStatics];
};

constexpr char kStateKey = 0;               // the block's key: an address of this module's, the same in every process

hirav_hb_state_t *state_or_null ()
{
  return (hirav_hb_state_t *) hirav_hb_process_state (&kStateKey, sizeof (hirav_hb_state_t),
						      [] (void *m) { new (m) hirav_hb_state_t (); });
}

// The block, which hirav_hb_ready made: without it there is nowhere to write, and HarfBuzz stops here.
hirav_hb_state_t *state ()
{
  hirav_hb_state_t *s = state_or_null ();
  if (unlikely (!s)) __builtin_trap ();
  return s;
}

}  // namespace

extern "C" int hirav_hb_ready (void) { return state_or_null () != nullptr; }

uint64_t (*hirav_hb_crap_pool ())[(HB_NULL_POOL_SIZE + sizeof (uint64_t) - 1) / sizeof (uint64_t)]
{
  return &state ()->crap;
}

static hb_atomic_t<hb_language_item_t *> *hirav_hb_langs () { return &state ()->langs; }
static hb_atomic_t<hb_language_item_t *> *hirav_hb_last_found_lang () { return &state ()->last_found_lang; }

// One static loader's slot (hb-hirav-pure.hh): found by its key, or claimed and made. One process's threads use
// HarfBuzz one at a time (it is built without thread safety), so the table needs no lock.
static void *hirav_hb_static_slot (const void *key, unsigned bytes, void (*init) (void *))
{
  hirav_hb_state_t *s = state_or_null ();
  if (unlikely (!s || bytes > sizeof (s->statics[0].obj))) return nullptr;
  for (auto &e : s->statics)
  {
    if (e.key == key) return e.obj;
    if (!e.key)
    {
      init (e.obj);
      e.key = key;
      return e.obj;
    }
  }
  return nullptr;                           // more static loaders than kStatics: as if each failed to create
}
