# Ideas from the secret-service crate (Rust)

Checked against the source: secret-service 6.0.0, commit 4f898131
(2026-12-12), read 2026-12-19. Source:
github.com/open-source-cooperative/secret-service-rs (the old
hwchen/secret-service-rs path redirects there; `Cargo.toml`
repository field and API now point at the cooperative).

## What it is

- **Project:** open-source-cooperative/secret-service-rs,
  originally hwchen; now a collective project (LICENSE-MIT:
  "Copyright (c) 2025 secret-service Developers").
- **Language and licence:** Rust on zbus 6; `Cargo.toml` declares
  `MIT OR Apache-2.0`, with both LICENSE-MIT and LICENSE-APACHE
  files present. Resolved — this settles the CSV's "canonical
  repo move not fully verified" note: the crate moved to the
  open-source-cooperative org.
- **Scope:** pure-Rust Secret Service client, no system
  libsecret/glib. Collections, items, search, plain and
  encrypted sessions, in both async (`SecretService::connect`)
  and blocking (`blocking::SecretService`) forms.
  Version 6 tracks zbus 6 (MSRV rustc 1.89).

## Ideas worth taking

- **Encryption is an explicit connect-time choice.** adopt (P05
  conformance testing; P02 as a stated rule). `connect(
  EncryptionType)` in `src/lib.rs` forces the caller to pick a
  plain or encrypted session, and the README says encryption is
  "highly recommended". The crypto backend is also a required
  Cargo feature (`crypto-rust` pure-Rust AES/HKDF/SHA-2, or
  `crypto-openssl`): you cannot silently end up with no session
  encryption because a feature was forgotten. tam-ring should
  hold its calls to `secret-tool`/D-Bus to the same standard:
  encrypted session where the API offers one, plain only by
  explicit, documented choice.
- **Blocking and async APIs over one core.** consider (P05).
  `pub mod blocking` wraps the async implementation for callers
  outside a runtime; the zbus runtime is selectable
  (`rt-default`, `rt-tokio`) without changing the API. Proof
  that a dependency-light Rust client need not link libsecret —
  relevant if a Rust consumer ever probes tam-ring in tests.
- **`get_any_collection` fallback chain.** consider (P05).
  `get_default_collection().or_else(get_any_collection)` encodes
  the real-world mess: providers differ on whether a `login`/
  default alias exists. A tam-ring provider (if Fred chooses
  one) should expect clients to do exactly this.
- **Version matched to the transport crate.** reject as a model,
  note as a warning. Major versions track zbus majors (v5→v6
  migration in README) because the API leaks the transport.
  tam-ring's own interfaces should version on their own terms,
  as `show --json` already plans (P05).
- **Feature-gated crypto backends, `vendored` escape hatch.**
  consider (P06). Same pattern as dbus-secret-service: pure-Rust
  default, OpenSSL optional, static linking possible. For
  tam-ring the analogue is: no crypto library beyond what the
  system store provides; note the choice, don't multiply it.

## Things to avoid

- **zbus + tokio weight in anything tam-ring ships.** This crate
  is a *test/conformance client* candidate, not a dependency.
  tam-ring is C17 one-shot commands (P05 calls `secret-tool`).
- **Plain sessions by default.** The API permits
  `EncryptionType::Plain`; the README recommends against it.
  Any tam-ring probing code must use encrypted sessions and say
  so.
- **Letting the transport version drive your release train.**
  See above; also the MSRV treadmill (rustc 1.89 for v6).

## Where to look

- `src/lib.rs`: `SecretService::connect/connect_with_existing`,
  collection/item/search API, `get_any_collection`.
- `src/blocking.rs` (module): synchronous wrappers.
- `README.md`: feature choice (`crypto-rust`/`crypto-openssl`),
  runtime features, v5→v6 migration notes.
- `Cargo.toml`: zbus 6 with only the `proxy` feature, crypto
  feature definitions.
- `examples/async.rs`, `examples/blocking.rs`: minimal callers,
  handy as conformance probes.
