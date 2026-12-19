# Ideas from the dbus-secret-service crate

Checked against the source: dbus-secret-service 4.2.1, commit
00d202cb (2026-12-12), read 2026-12-19. Source:
github.com/open-source-cooperative/dbus-secret-service (the
CSV's brotskydotcom path now lives under the cooperative;
`Cargo.toml` authors still credit Daniel Brotsky).

## What it is

- **Project:** open-source-cooperative/dbus-secret-service,
  originated by Dan Brotsky (brotskydotcom).
- **Language and licence:** Rust over libdbus (the `dbus` crate
  0.9); `Cargo.toml` declares `MIT OR Apache-2.0`, LICENSE-MIT
  and LICENSE-APACHE both present. Resolved, including the CSV's
  partial flag on the repo path.
- **Scope:** synchronous clone of the zbus-based secret-service
  crate: connect (plain or encrypted session), collections,
  items, search, get/set secret. Explicitly built so synchronous
  Rust apps (e.g. keyring-rs clients) need no async runtime.
  Edition 2024, rust-version 1.85.

## Ideas worth taking

- **API parity with the async crate, minus the runtime.**
  adopt (P06 conformance testing). The README states the
  contract plainly: "meant to work the same as the blocking APIs
  in the zbus-based crate. If they don't, please file a bug."
  Two independent clients (zbus and libdbus) implementing one
  API is exactly the cross-check tam-ring wants if it ever
  provides `org.freedesktop.secrets`: run both, plus libsecret,
  plus SecretStorage, and treat disagreement as a bug in the
  provider.
- **Timeouts as connect parameters.** consider (P05, P06).
  `connect_with_max_prompt_timeout` and
  `connect_with_connection_timeout` in `src/lib.rs` name the two
  waits that hang in practice: prompt dismissal and connection
  setup. tam-ring's P05 secret commands already plan a deadline
  for hanging helpers; these two knobs are the checklist.
- **No default features; crypto is opt-in but recommended.**
  consider (P05). "This crate has no default features… If you
  want your secrets encrypted on their way to and from the
  secret service (highly recommended), then add one of the
  crypto features" (`crypto-rust`, `crypto-openssl`). Same
  lesson as the secret-service crate, from the other direction:
  make the secure path a conscious, visible choice.
- **Vendored static linking as a deployment option.** consider
  (P06). The `vendored` feature statically links libdbus (and
  OpenSSL with `crypto-openssl`), removing the runtime
  dependency floor. Noted for the old-hardware question: a
  single static client binary is a viable probe on machines
  where package installs are not.

## Things to avoid

- **Two D-Bus stacks as a product decision.** zbus vs libdbus is
  a footprint argument (async runtime vs system library), not a
  feature difference. tam-ring stays C17 + `secret-tool` (P05);
  do not relitigate the stack through this crate.
- **Plain sessions.** Encryption is opt-in here, so a careless
  consumer gets plaintext secrets on the session bus. Probe
  clients must enable a crypto feature, explicitly.
- **Building against system dbus headers casually.** The README
  warns the dev machine needs libdbus/OpenSSL headers; on
  Tamlinux that is a deliberate rootstock choice, not a
  footgun to fall into.

## Where to look

- `README.md`: parity contract, feature list, vendoring notes.
- `Cargo.toml`: `crypto-rust`/`crypto-openssl`/`vendored`
  features, dependency floor.
- `src/lib.rs`: `SecretService::connect`,
  `connect_with_max_prompt_timeout`,
  `connect_with_connection_timeout`, collections/items/search.
- `examples/example.rs`: the minimal synchronous caller.
- `CHANGELOG.md`: release pace and API stability signals.
