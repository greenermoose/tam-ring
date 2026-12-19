# Ideas from Vaultwarden

Checked against the source: Vaultwarden master, commit fdf3f9d
(pushed 2026-12-18), latest release 1.37.5, read 2026-12-19.

## What it is

- **Project:** Vaultwarden, by Daniel García (dani-garcia) and
  contributors, <https://github.com/dani-garcia/vaultwarden>.
- **Language and license:** Rust. `LICENSE.txt` fetched and
  verified: GNU Affero GPL v3.0 (AGPL-3.0). The file is named
  `LICENSE.txt`, not `LICENSE` — the CSV's plain "AGPL-3.0" is
  correct. GitHub's licence API also reports AGPL-3.0.
- **Scope:** an unofficial, lightweight reimplementation of the
  Bitwarden client/server API, "perfect for self-hosted
  deployment where running the official resource-heavy service
  might not be ideal" (README). One Rust binary, SQLite by
  default (also MySQL/PostgreSQL under `migrations/`), official
  Bitwarden clients connect to it unchanged. The server never
  sees plaintext vault keys: clients encrypt cipher data.
- **Status:** active (pushed 2026-12-18, not archived).

## Ideas worth taking

- **Self-hosted sync via a compatible server, not a vendor
  cloud.** consider (P06). Vaultwarden exists so users can run
  the sync half themselves against unmodified clients. If
  tam-ring ever syncs, "point at your own server / your own file
  storage" is the credible shape; tam-ring running a server is
  not (see avoid). Sync itself is Fred's open question.
- **Honest federation limits in the README.** adopt (P01 style).
  Vaultwarden labels itself "unofficial" and "alternative
  implementation" up front, and maintains a disclaimer section.
  tam-ring docs should be as plain about what it is not
  (no daemon, no cloud account) when that boundary is drawn.
- **Secrets masked in config dumps.** adopt (P01, P06).
  `src/config.rs`'s `make_config!` macro maps password-typed
  settings to `"***"` in support output (`Pass` arms). tam-ring's
  `printenv`/`show` must likewise never echo a secret-bearing
  setting, even one the user put in config by mistake.
- **One binary, SQLite-friendly, env-or-file config.**
  consider (P02). `CONFIG_FILE` defaults to `data/config.json`,
  overridable by env (`src/config.rs`). The lesson is deployment
  weight (one file of state beats a service mesh), not the
  format: tam-ring's P01 ini config already follows it.
- **Server-side password hashing is separate from vault
  encryption.** consider (P02). `src/crypto.rs` uses
  PBKDF2-HMAC-SHA256 (`hash_password`/`verify_password_hash`)
  for account login, while cipher keys are client-derived.
  tam-ring has no accounts, but the separation — authenticate
  the user, encrypt the data, never conflate — is worth naming
  when P02 storage is designed.

## Things to avoid

- **Running a Bitwarden-compatible server as tam-ring.** That is
  a server product (auth, organizations, sharing, billing-shaped
  APIs under `src/db/models/`: cipher, collection, device,
  emergency_access, group...). Out of scope for a per-user C17
  token tool; at most tam-ring *points at* such a server.
- **AGPL-3.0 code reuse.** Any copied code would carry AGPL
  obligations. Ideas only; nothing is taken (record in
  UPSTREAM.md if that ever changes).
- **Crypto agility by migration sprawl.** `migrations/*/2026-10-09_user_crypto_v2`
  shows three database dialects × crypto version migrations.
  tam-ring's single-file store (P02) should version its format
  once, in one place.

## Where to look

- `README.md`: positioning, disclaimer, client compatibility.
- `LICENSE.txt`: verified AGPL-3.0.
- `src/config.rs`: config file/env layering, secret masking.
- `src/crypto.rs`: PBKDF2-HMAC-SHA256, random helpers.
- `src/auth.rs`, `src/db/models/cipher.rs`: server-side auth vs
  client-encrypted ciphers.
