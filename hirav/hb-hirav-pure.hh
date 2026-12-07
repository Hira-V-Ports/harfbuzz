/* software/ports/harfbuzz/hirav/hb-hirav-pure.hh -- HarfBuzz with nothing writable of its own (docs/Fonts.md 4.1).
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Included by harfbuzz-hirav.cc after hb.hh and hb-machinery.hh, before any of HarfBuzz's sources: what turns
 * HarfBuzz's writable globals into per-process state or constants, its own files unchanged. Each kind:
 *
 *   static lazy loaders   (the OpenType and Unicode function tables, the draw pens, the shaper lists): a partial
 *                         specialisation of hb_lazy_loader_t for the static kind (Data void, WheresData 0) that has
 *                         no member at all -- so the static object costs nothing -- and keeps the loader HarfBuzz
 *                         wrote (the primary template, under another Data tag) in the process's block, one a
 *                         Subclass. Every loader behaves as upstream's, per process.
 *   caches                (hb_ot_tags_from_language's last indices, hb_language_get_default's answer): hints, turned
 *                         off -- hirav_hb_hint_t, a constant that is always empty and forgets what it is told.
 *   the language list     and the crap pool: in the block (harfbuzz-hirav.cc, by name).
 *
 * The block is the embedder's (hb-hirav.h): hirav_hb_process_state.
 */
#ifndef HB_HIRAV_PURE_HH
#define HB_HIRAV_PURE_HH

#include "hb-hirav.h"

/* A slot of the process's block for one static loader: `bytes` of it, `init` run on it the first time. Defined in
 * harfbuzz-hirav.cc, where the block is. */
static void *hirav_hb_static_slot (const void *key, unsigned bytes, void (*init) (void *));

/* A key a type: the address of a constant of its own. */
template <typename T> struct hirav_hb_key_t { static constexpr char key = 0; };

/* A cache turned off: constant and empty (a `static const` of it takes no storage), it reads as nothing cached
 * and forgets whatever it is told -- what an hb_atomic_t used as a hint becomes. */
template <typename T>
struct hirav_hb_hint_t
{
  constexpr hirav_hb_hint_t (T = T ()) {}
  operator T () const { return T (); }
  const hirav_hb_hint_t &operator = (T) const { return *this; }
  bool cmpexch (T, T) const { return true; }
  T get_relaxed () const { return T (); }
  T get_acquire () const { return T (); }
  void set_relaxed (T) const {}
  void set_release (T) const {}
};

/* hb-common.cc's hb_atomic_t: the language list's two stay atomics (kept in the block), the default language's cache
 * is turned off. */
template <typename T>
using hirav_hb_common_atomic_t = typename std::conditional<std::is_same<T, hb_language_t>::value,
							   const hirav_hb_hint_t<T>, hb_atomic_t<T>>::type;

/* The Data of the loaders kept in the block: the static kind's behaviour (nothing to be inert for; create without an
 * argument) under its own name, so that hb_lazy_loader_t<..., hirav_hb_static_t, 0, ...> is the primary template --
 * upstream's loader, with its `instance` -- and not the specialisation below. */
struct hirav_hb_static_t;
template <>
struct hb_data_wrapper_t<hirav_hb_static_t, 0>
{
  bool is_inert () const { return false; }

  template <typename Stored, typename Funcs>
  Stored * call_create () const { return Funcs::create (); }
};

/* The static loaders: no members (so `static struct ... } static_ucd_funcs;` is nothing in memory), every call
 * passed to this process's upstream loader of the same Subclass. */
template <typename Returned, typename Subclass, typename Stored>
struct hb_lazy_loader_t<Returned, Subclass, void, 0, Stored> : hb_data_wrapper_t<void, 0>
{
  typedef hb_lazy_loader_t<Returned, Subclass, hirav_hb_static_t, 0, Stored> Impl;
  typedef typename Impl::Funcs Funcs;

  hb_lazy_loader_t () = default;
  hb_lazy_loader_t (const hb_lazy_loader_t &other) = delete;

  /* This process's loader; null only when the process has no block (hirav_hb_ready was never called and there was
   * no memory): then it is as if create () had failed. */
  static Impl *impl ()
  {
    return (Impl *) hirav_hb_static_slot (&hirav_hb_key_t<Impl>::key, sizeof (Impl),
					   [] (void *m) { new (m) Impl (); });
  }
  static Stored *null_stored () { return const_cast<Stored *> (Funcs::get_null ()); }

  void init0 () {}
  void init () { if (Impl *i = impl ()) i->init (); }
  void fini () { if (Impl *i = impl ()) i->fini (); }
  void free_instance () { if (Impl *i = impl ()) i->free_instance (); }

  const Returned * operator -> () const { return get (); }
  template <typename U = Returned, hb_enable_if (!hb_is_same (U, void))>
  const U & operator * () const  { return *get (); }
  explicit operator bool () const { Impl *i = impl (); return i && (bool) *i; }
  template <typename C> operator const C * () const { return get (); }

  Stored * get_stored () const { Impl *i = impl (); return i ? i->get_stored () : null_stored (); }
  Stored * get_stored_relaxed () const { Impl *i = impl (); return i ? i->get_stored_relaxed () : null_stored (); }
  bool cmpexch (Stored *current, Stored *value) const { Impl *i = impl (); return i && i->cmpexch (current, value); }

  const Returned * get () const { return Funcs::convert (get_stored ()); }
  const Returned * get_relaxed () const { return Funcs::convert (get_stored_relaxed ()); }
  Returned * get_unconst () const { return const_cast<Returned *> (Funcs::convert (get_stored ())); }

  /* The defaults a Subclass may override, as upstream's (Impl calls them through Funcs, i.e. the Subclass). */
  static Returned* convert (Stored *p) { return p; }
  static const Stored* get_null () { return &Null (Stored); }
  static constexpr bool tag_null = false;
  static Stored *create () { return Impl::create (); }
  static void destroy (Stored *p) { Impl::destroy (p); }
};

#endif /* HB_HIRAV_PURE_HH */
