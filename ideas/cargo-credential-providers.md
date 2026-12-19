# Ideas from Cargo credential providers

Checked against the source: rust-lang/cargo master, commit 90c04b8,
`doc/book/src/reference/registry-authentication.md` and
`credential-provider-protocol.md` (the Cargo Book), read 2026-12-19.

## What it is

- **Project:** Cargo's credential-provider system, Rust project
  (<https://github.com/rust-lang/cargo>).
- **Language and license:** Rust. MIT OR Apache-2.0 (the standard
  Rust dual licence; `LICENSE-MIT` verified at the repo root),
  resolving the CSV's partial flag.
- **Scope:** pluggable token storage for crate registries. Config
  names an ordered provider list (`global-credential-providers`,
  plus per-registry providers): built-ins `cargo:token` (plaintext
  file / `CARGO_REGISTRIES_<NAME>_TOKEN` env), `cargo:libsecret`,
  `cargo:macos-keychain`, `cargo:wincred`,
  `cargo:token-from-stdout <command>`, and external
  `cargo-credential-*` executables speaking a versioned JSON-line
  protocol on stdin/stdout.

## Ideas worth taking

- **Read vs publish as distinct operations.** consider (P04/P05).
  The external protocol's `get` request carries
  `"operation":"read"` (fetch crates) or `"operation":"publish"`
  (with crate name/version/checksum), so a provider can hand out a
  read-only token for reading and require a stronger one for
  publishing. tam-ring has the raw material — OAuth scopes per
  account (P01) — and a provider/helper layer should preserve this
  split rather than one token for everything; which grants exist is
  Fred's scope question, hence "consider".
- **Ordered provider chain, later wins, named plainly.** consider
  (P01/P05). `"later entries have higher precedence"` in
  `global-credential-providers`, and the plaintext step is literally
  named `cargo:token`. Honest naming: a user reading the config can
  see exactly where a token will come from. If tam-ring ever layers
  sources (env, file, keyring), the layering must be this visible —
  and P01's refuse-unknown/duplicate discipline applies to the list
  itself.
- **Versioned hello handshake.** consider (P06). An external provider
  opens with `{"v":[1]}`; Cargo errors and shuts it down if no
  offered version is supported. Protocol versioning at connect time,
  failing closed, is the shape any tam-ring helper protocol (git/
  docker/cargo-style) needs before it accretes fields.
- **A provider may be a command that prints a token.**
  `cargo:token-from-stdout` runs a subprocess inheriting stdin/
  stderr, trims newlines, requires exit 0, and passes registry
  context in env vars (`CARGO_REGISTRY_INDEX_URL`…) — but `login`/
  `logout` return an error through it. consider (P05). This is
  tam-ring's `client_id_cmd`/`*_cmd` instinct (P03) generalised:
  a fetch command is a fine read path; it is not a store, and saying
  so in the contract prevents magical thinking.
- **Authenticated private registries require a provider.** adopt
  (in spirit; P01/P02). Cargo's rule — alternative authenticated
  registries *must* configure a credential provider "to avoid
  unknowingly storing unencrypted credentials on disk" (the
  `cargo:token` default survives only for the historical public
  registry) — is exactly tam-ring's no-silent-plaintext-fallback
  rule. Borrow the forcing function, not just the advice.

## Things to avoid

- **Silent plaintext default, even a historical one.** reject.
  `cargo:token` as the implicit provider is the cautionary half of
  the design; Cargo itself now requires explicit configuration for
  private registries because of it. tam-ring must never default to
  a plaintext store when no backend is configured (P02 decides the
  backend explicitly in config).
- **Env-var tokens gated by list membership.** `*_TOKEN` env vars
  work only if `cargo:token` is in the provider list — a subtle,
  easy-to-miss coupling. If tam-ring supports env fallback, the
  coupling must be documented at the error site, not discovered by
  absence.
- **Per-registry config split across two keys.** Global plus
  per-registry provider lists are powerful and confusing in equal
  measure. tam-ring's single `[account.<name>]` table (P01) should
  stay the one place a source is named.

## Where to look

- `doc/book/src/reference/registry-authentication.md`: provider
  list, built-ins, `token-from-stdout`.
- `doc/book/src/reference/credential-provider-protocol.md`: hello
  handshake, login/get(read)/get(publish) messages, cache policy
  fields in responses.
- `crates/cargo-credential-libsecret/` in the same repo: the
  built-in libsecret provider implementation.
