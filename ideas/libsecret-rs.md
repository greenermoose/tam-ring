# Ideas from libsecret-rs

Checked against the source: libsecret-rs 0.9.0, commit 7e6720f8
(2026-03-17, "Release 0.9.0"), read 2026-12-19. Source:
gitlab.gnome.org/World/Rust/libsecret-rs, raw `main`.

## What it is

- **Project:** libsecret-rs, GNOME World Rust contributors
  (<https://gitlab.gnome.org/World/Rust/libsecret-rs>).
- **Language and licence:** Rust; `LICENSE` is MIT (Copyright
  2022 GNOME Community) and `libsecret/Cargo.toml` says
  `license = 'MIT'`. Resolved — note this covers the bindings
  only; the C libsecret they wrap stays LGPL-2.1-or-later.
- **Scope:** safe Rust bindings (`libsecret` crate) plus FFI
  (`libsecret-sys` crate, workspace in root `Cargo.toml`,
  shared-version releases, signed tags). Code-generated from
  `Secret-1.gir` (`generator.py`, `libsecret/src/auto/*`).
- **Status:** maintenance-only, in its own README's words: "we
  will keep it up to date with the gtk-core-rs crates, but do not
  expect new development or bugfixes."

## Ideas worth taking

- **The schema-first API, shown in its lib doc.** consider (P05).
  `libsecret/src/lib.rs` documents the whole contract in one
  example: define a `Schema` once globally (`Schema::new(
  "com.example.app", …)` with typed `SchemaAttributeType`s), then
  `password_store_sync` / `password_lookup_future`. "If multiple
  passwords match the lookup attributes, then the one stored most
  recently is returned." That most-recent-wins rule is what a
  tam-ring provider must reproduce if Rust GNOME apps are to work.
- **Sync and async spellings of the same call.** consider (P05).
  The doc explicitly steers GUI apps to the `*_future` forms so
  the UI never blocks. For tam-ring it is a conformance hint:
  Rust clients arrive in both shapes; a provider must tolerate
  long-lived async calls and cancellations.
- **Attributes are not encrypted — said out loud.** adopt (P05
  docs, P06). The stored-password example warns: "The attributes
  should not contain secrets, as they are not stored in an
  encrypted fashion." tam-ring's user docs should carry the same
  sentence for any Secret Service interop.
- **Generated bindings from the C library's GIR, `-sys` split.**
  consider (P02). The workspace pattern (`libsecret` safe crate +
  `libsecret/sys` FFI crate, generated `auto/` modules, hand-written
  `collection.rs`/`item.rs`/`schema.rs` shims) is a tidy model if
  tam-ring ever wraps a C library for Lua or Rust consumers. No
  immediate place; recorded so the pattern is known.

## Things to avoid

- **Depending on it for new Tamlinux Rust code.** Maintenance-only
  by its own README, and it drags in system libsecret + gtk-rs
  core (glib/gio, rust-version 1.92). The research file's steer
  stands: new Rust clients should use oo7 or the secret-service
  crates.
- **Treating the bindings as an independent implementation.**
  Every behaviour (prompts, portal file fallback, schema matching)
  is libsecret's; bugs and semantics come from the C library.
  Test against libsecret itself, not this wrapper.
- **The Rust toolchain in tam-ring.** tam-ring is C17 with libtam
  and calls `secret-tool` as a program (P05).

## Where to look

- `README.md`: maintenance-only statement, doc links.
- `libsecret/src/lib.rs`: schema/store/lookup examples, sync vs
  async guidance, the unencrypted-attributes warning.
- `libsecret/src/auto/{service,collection,item,prompt,schema}.rs`:
  generated surface — a map of what apps can call.
- `libsecret/src/{collection,item,schema,function}.rs` (hand-written
  shims) and `libsecret/sys/`: the FFI layer.
- `Cargo.toml` (workspace): shared-version, signed-tag release setup.
