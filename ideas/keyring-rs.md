# Ideas from keyring-rs

Checked against the source: open-source-cooperative/keyring-rs
`main` commit 6725f25 (2026-11-30), read 2026-12-19.

## What it is

- **Project:** keyring crate, originally Walther Chen (hwchen);
  now maintained by Dan Brotsky with the
  open-source-cooperative (<https://github.com/open-source-cooperative/keyring-rs>).
- **Language and license:** Rust; MIT OR Apache-2.0, verified:
  `LICENSE-MIT` (Copyright 2016 keyring Developers) and
  `LICENSE-APACHE` are both in the tree; GitHub detects Apache-2.0.
  Resolves the CSV flag.
- **Scope:** a simple `Entry::new(service, user)` set/get/delete API
  over native stores (Secret Service on Linux, Keychain, Windows).
  Since the v4 restructuring the API lives in `keyring-core` and
  each platform store is its own crate (`dbus-secret-service`,
  `linux-keyutils`, …); the `keyring` crate with default `v1`
  feature is a wrapper re-exporting that shape. A `cli`-feature
  demo binary issues one call per invocation. Active; pushed
  2026-12-10.
- **Principal developer:** Dan Brotsky (maintainer); origin hwchen.

## Ideas worth taking

- **Core API split from store crates.** consider (P05). Applications
  depend on `keyring-core` plus only the stores they want, instead
  of linking every backend (README, "History" section). If tam-ring
  ever grows a provider plugin surface (research lesson: borrow
  rosec's plugin idea, not its scope), this split — stable entry
  API, replaceable store crates — is the shape. Whether tam-ring
  has plugins at all is Fred's open question, hence consider.
- **Pin the store explicitly, forbid silent fallback.** consider
  (P05). The ecosystem's newer builders take a credential-builder
  naming the exact store; the napi binding built on it documents
  that a pinned store throws if unavailable (see napi-rs-keyring.md).
  tam-ring diagnostics should expose the same pin: "which store,
  and fail if it is not there."
- **Machine-readable error taxonomy.** consider (P04, P06).
  `keyring_core::Error` variants (`NoStorageAccess`, `NoEntry`,
  `BadEncoding`, `Ambiguous`, `TooLong`, …) travel through the
  Node binding as a `code` property. tam-ring exit statuses should
  distinguish locked/no-entry/ambiguous/bad-data the same way,
  rather than one generic failure.
- **Binary secrets are first-class.** adopt (P02). The v1 wrapper
  sets/gets "both plain-text and binary secrets"; the binding
  separates `getPassword` (UTF-8, `BadEncoding` otherwise) from
  `getSecret` (raw bytes). tam-ring stores tokens and possibly
  keys, not only passwords — its store API should be bytes, with
  text decoding a caller choice.
- **Sample CLI as documentation.** consider (P01). The `cli` module
  is deliberately one-command-per-invocation and named as sample
  code to copy. tam-ring's own CLI examples should stay runnable
  and copyable, not prose screenshots.

## Things to avoid

- **The wrapper crate's kitchen-sink linking.** README warns
  developers not to link the `cli`-feature crate because "that
  will bring with it a host of credential stores … they don't
  need." tam-ring must not link every fallback store it can name.
- **Rust/crate-tree weight in tam-ring itself.** keyring-rs is a
  reference *client*; tam-ring is C17 with libtam. Adopt shapes,
  not the dependency graph (zbus etc. multiply quickly).
- **One-call-per-process CLI as the real interface.** The README
  itself says the demo CLI is "neither efficient nor convenient
  for scripting" and points scripters at a Python wrapper
  (rust-native-keyring, PyO3). tam-ring's CLI is for Fred and for
  mail tools (`PassCmd`), so it must emit parseable output itself.
- **Assuming the v1 API survived unchanged.** Store behaviour
  (fallback, encoding, ambiguity) changed across the v4 split;
  pin versions when testing conformance against this client.

## Where to look

- `README.md`: v4 split rationale, History, demo applications.
- `keyring/src/lib.rs` (wrapper) and the separate `keyring-core`
  crate: `Error` enum, `Entry`, credential builders.
- `keyring/src/cli*` (`cli` feature): sample store instantiation.
- `LICENSE-MIT`, `LICENSE-APACHE`: dual licence, resolved.
- Wiki "Keyring" page linked from README: ecosystem map.
- Downstream in-repo evidence: napi-rs-keyring `README.md` error
  table mirroring `keyring_core::Error`.
