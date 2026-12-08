# HarfBuzz in Hira-V

HarfBuzz is the text shaping engine font.lib uses (`software/lib/font/`, [docs/Fonts.md](../../../docs/Fonts.md)): it
parses TrueType and OpenType fonts (glyf, CFF, CFF2, variable fonts), shapes text (GSUB, GPOS, the complex-script
shapers: Arabic, Indic, Khmer, Myanmar, Thai, Hangul, the Universal Shaping Engine), and gives glyph outlines through
its draw API. font.lib rasterises those outlines itself. No FreeType.

| | |
|---|---|
| Upstream | https://github.com/harfbuzz/harfbuzz |
| Version | **15.2.0** (released 2026-11-19), `harfbuzz-15.2.0.tar.xz` from its GitHub release |
| SHA-256 of the tarball | `e2ec49090744383cdbe7df808c1cedaafba06a97be8dc4211fe546ba585f12cb` |
| Licence | "Old MIT" (`COPYING`); Unicode data tables under the Unicode License; [LICENSE.txt](LICENSE.txt) |

## What was taken

Not the whole tree (112 MB with its tests): `src/` cut to exactly the files `hirav/harfbuzz-hirav.cc` includes with
Hira-V's configuration -- 295 files, 4.8 MB, found by the compiler (`g++ -MM`, paths normalised) -- plus `COPYING`,
`AUTHORS` and `README.md`. **No upstream file is changed.** To move to a new release: unpack it, run the same `-MM`
over `hirav/harfbuzz-hirav.cc`, copy that list over `src/`, and check the unity file's list against the new
`src/harfbuzz.cc`.

## Hira-V's files (`hirav/`, MPL-2.0)

- `harfbuzz-hirav.cc`: HarfBuzz's own unity build (`src/harfbuzz.cc`) cut to what font.lib compiles: the OpenType
  shaper and its shapers, the OpenType font functions, draw, variations, name, metrics and the face builder (the
  font functions call those two). Left out: the platform backends (CoreText, DirectWrite, GDI, Uniscribe, FreeType,
  GLib, Graphite, wasm, Cairo), colour and paint, math, meta, style, AAT, buffer serialisation, subsetting.
- `hb-hirav-config.h`: the configuration, on top of `HB_TINY` (`HB_CONFIG_OVERRIDE_H`): draw, variations and the name
  table given back. `HB_TINY` is `HB_LEAN` + `HB_MINI`: no thread safety (`HB_NO_MT` -- a font object is used by one
  thread at a time), no AAT, no legacy `kern`-table or fallback shaping, glyph IDs below 64K, no getenv, setlocale,
  atexit or errno, size-optimised tables. And two globals renamed before any header declares them (`_hb_CrapPool`,
  `endchar_str`: see "Pure" below).
- `hb-hirav-pure.hh`: what makes HarfBuzz pure without changing its files -- the static lazy loaders kept per
  process, the caches turned off.
- `hb-hirav.h`: what the program HarfBuzz is built into provides (`hirav_hb_process_state`: a block of memory a
  process) and is offered (`hirav_hb_ready`).

## How it is built

`software/Makefile` (font.lib): `hirav/harfbuzz-hirav.cc` as one object, hosted C++17 against newlib's and libstdc++'s
headers (no libstdc++ linked), `-Os`, no exceptions or RTTI, `-fvisibility=hidden` (nothing of HarfBuzz is exported
from font.lib; its API is font.lib's own), `-DHB_TINY -DHB_CONFIG_OVERRIDE_H="hb-hirav-config.h"`. The C library it
needs beyond libu (`strlen`, `strcmp`, `strncmp`, `strchr`, `strstr`, `qsort`, `snprintf`) is `software/lib/font/rt_c.cpp`;
its maths is umath's. The emulator's host test builds the same unity file with the host's compiler
(`emu/Makefile`, `hosttests/font_shape_test`).

**Pure** (docs/Fonts.md 4.1): nothing writable, so one copy of font.lib serves every process -- `src/` unchanged.
What HarfBuzz keeps in writable globals is either the process's, in one block of its memory (the embedder's
`hirav_hb_process_state`; on Hira-V libu's `u::proc_local`), or constant:

| HarfBuzz's | Here |
|---|---|
| the static lazy loaders: the default Unicode functions, the OpenType font functions, the draw-extents, outline-recording and transforming pens, the shaper list and the two name lists (8) | in the block, one a Subclass: `hb-hirav-pure.hh` specialises `hb_lazy_loader_t` for the static kind (`Data` void, `WheresData` 0) with no members, every call passed to upstream's loader (the primary template, under another `Data` tag) kept in the block -- each behaves as upstream's, per process |
| the language list (`hb-common.cc`'s `langs`, `last_found_lang`) | in the block: the names, macros around that one include, call the block's |
| `_hb_CrapPool` (out-of-range stores land there) | in the block: `hb-hirav-config.h` names it `(*hirav_hb_crap_pool ())` before `hb-null.hh` declares it -- a function returning a pointer to the array, which `Crap ()` calls |
| `hb_ot_tags_from_language`'s three last indices, `hb_language_get_default`'s answer | caches, turned off: `hirav_hb_hint_t`, a constant that is always empty and forgets what it is told |
| `endchar_str` | read by the subsetter alone (not built): a function so declared, never defined |
| the Null objects and the default font and draw functions | constants already, but their types have `mutable` members (reference counts an inert object never writes), so C++ puts them in writable sections: the build moves them to read-only ones (`software/Makefile` `HB_RO_SECTIONS`, objcopy) |

`tools/hvlink --pure` checks it on every build: a new HarfBuzz that brings something writable is refused, named.

## A repository of its own

Like the ports (software/ports/README.md), this folder is meant to become a repository of its own and a submodule
here -- 5 MB of someone else's source is better outside Hira-V's history. Its shape is ready for that: upstream's files
as they were, Hira-V's under `hirav/`, this README and the licence.
