# Ideas from Proton Pass

Checked against the source: protonpass/proton-pass-common main, commit
c566d8e (workspace version 2.5.0 in `Cargo.toml`), read 2026-12-19.
This repo is the shared core (Android/iOS/web), not the desktop clients;
per-client languages beyond it were not verified.

## What it is

- **Project:** Proton Pass common core, by Proton AG
  (<https://github.com/protonpass/proton-pass-common>).
- **Language and license:** Rust (edition 2024). Licence resolved:
  `LICENSE` is GPL-3.0 text. CSV's "GPL-3.0-or-later (published
  client/common code; service terms separate)" is right for this repo;
  the hosted service remains under Proton terms.
- **Scope:** pure-Rust core crate plus UniFFI (mobile) and wasm-pack (web)
  glue; Authenticator (TOTP) sub-crate and CXF/export code included.
  `proton-pass-derive` is only FFI macros — the name misleads.
- **Security model, honestly:** end-to-end encrypted vaults synced to
  Proton's cloud; the open core lets clients be audited, but the sync
  server and account recovery are Proton's. Local-first use is not the
  product's centre.

## Ideas worth taking

- **One tested core, thin per-platform glue.** consider (P01-P09 layout).
  `proton-pass-common` holds all logic "with tests and everything"; mobile
  and web crates only export it (`README.md` structure, UniFFI annotations).
  tam-ring is a single C program, but the discipline transfers: keep
  config/crypto in libtam-shaped code, keep platform prompts (P07/P08/P09)
  as thin edges.
- **Importers for rivals' exports, kept as fixtures.** adopt (P06-adjacent:
  migration honesty). `proton-authenticator/test_data/` carries LastPass
  and generic pass-export fixtures. tam-ring should ship/test importers
  with the same fixture discipline if it ever offers migration.
- **Export code inside the core, not the UI.** consider (P06). CXF export
  lives in `proton-pass-common/src/cxf/export.rs` beside the crypto, so
  format changes are tested headlessly.
- **TOTP as a data type in the vault, not a separate app.** consider (P05).
  `proton-pass-totp/src/algorithm.rs` + Authenticator entry exporter show
  seeds stored encrypted with the item; tam-ring could carry otpauth
  fields in its store instead of a second tool.
- **Markdown rendered in Rust, links classified before display.**
  consider (P09). Shared renderer flags unsafe links in the core so no
  platform client renders them raw — same instinct as tam-ring refusing
  config it cannot validate (P01).

## Things to avoid

- **Reading the crate name as key derivation.** `proton-pass-derive` is
  proc-macros; the actual KDF lives in the common crate/tests.
- **Cloud-first vault shape.** Behavioural sync, aliases (SimpleLogin),
  and account recovery are Proton products; tam-ring sync is open.
- **Bazel + cargo-release chain.** Heavyweight release plumbing for a
  one-binary C project; `Makefile` + pinned clones suffice.
- **wasm/UniFFI surface as the design centre.** tam-ring has one Linux
  surface (CLI + Secret Service + prompts), not three.

## Where to look

- `README.md`: three-module structure, "only the common crate contains tests".
- `Cargo.toml`: workspace members, version 2.5.0, UniFFI/wasm deps.
- `proton-pass-common/src/cxf/export.rs`; `proton-authenticator/src/entry/exporter.rs`.
- `proton-pass-totp/src/algorithm.rs`: TOTP algorithm surface.
- `proton-pass-derive/README.md`: FFI macros (not key derivation).
