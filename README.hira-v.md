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
  atexit or errno, size-optimised tables.

## How it is built

`software/Makefile` (font.lib): `hirav/harfbuzz-hirav.cc` as one object, hosted C++17 against newlib's and libstdc++'s
headers (no libstdc++ linked), `-Os`, no exceptions or RTTI, `-fvisibility=hidden` (nothing of HarfBuzz is exported
from font.lib; its API is font.lib's own), `-DHB_TINY -DHB_CONFIG_OVERRIDE_H="hb-hirav-config.h"`. The C library it
needs beyond libu (`strlen`, `strcmp`, `strncmp`, `strchr`, `strstr`, `qsort`, `snprintf`) is `software/lib/font/rt_c.cpp`;
its maths is umath's. The emulator's host test builds the same unity file with the host's compiler
(`emu/Makefile`, `hosttests/font_shape_test`).

**Not pure.** HarfBuzz keeps about 25 lazily made objects in writable globals (the default Unicode and font
functions, the shaper list, the language list, the Null objects -- 896 bytes of data, 696 of bss on RV32), so font.lib
is a private library (`PRIVATE_LIBS`): each process that uses it loads its own copy. docs/Fonts.md "Purity" lists them
and the way to make them read only.

## A repository of its own

Like the ports (software/ports/README.md), this folder is meant to become a repository of its own and a submodule
here -- 5 MB of someone else's source is better outside Hira-V's history. Its shape is ready for that: upstream's files
as they were, Hira-V's under `hirav/`, this README and the licence.
