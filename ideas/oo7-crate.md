# Ideas from oo7 (client crate)

Checked against the source: oo7 workspace 0.8.0-alpha, commit
be38822a (2026-12-07), read 2026-12-19. Source:
github.com/linux-credentials/oo7, `client/` crate on `main`.

## What it is

- **Project:** oo7, linux-credentials contributors (Bilal
  Elmoussaoui, Sophie Herold, Maximiliano Sandoval et al. per
  workspace `Cargo.toml` authors); a separate row covers the
  oo7-daemon in the same repo.
- **Language and licence:** Rust (async, zbus + ashpd); `LICENSE`
  is MIT (Copyright 2022 Bilal Elmoussaoui, Sophie Herold,
  Maximiliano Sandoval, Dhanuka Warusadura). Resolved.
- **Scope:** async Rust client library with two backends behind
  one `Keyring` enum (`client/src/keyring.rs`): the Secret
  Service over D-Bus, or a libsecret-compatible encrypted file
  keyed via the `org.freedesktop.portal.Secret` portal. Plus a
  migration API between them. The repo also ships the daemon,
  a `secret-tool` replacement CLI, git/cargo credential helpers,
  the portal implementation, a PAM module, and KWallet import.

## Ideas worth taking

- **Sandbox-aware backend choice, with logged fallback.** consider
  (P05). `Keyring::new()` in `client/src/keyring.rs` uses
  `ashpd::is_sandboxed()` to pick the portal-keyed file backend,
  and if the portal is unavailable it falls back to the D-Bus
  Secret Service while logging (via `tracing`) that
  "org.freedesktop.portal.Secrets is not available, falling back
  to the Secret Service backend". The detection mirrors
  libsecret; the explicit log line is the part worth copying —
  tam-ring must never switch where a secret lives silently.
- **Host-to-sandbox migration as a library function.** consider
  (P05, P06; depends on Fred's bus-ownership question).
  `client/src/migration.rs::migrate(attributes, replace)` moves
  matching items from the host Secret Service into the sandboxed
  file keyring and removes them from the host on success; a
  missing portal is a quiet no-op (`Ok(())`), not an error. If
  tam-ring provides a store that sandboxed apps must reach, an
  equivalent one-shot migration is the humane path.
- **Checked and unchecked loading.** consider (P02). Locked
  keyring loading has `load` (all items must decrypt) and
  `load_unchecked` (unsafe; skips undecryptable items, "for
  recovery scenarios"), plus `load_from_v0` legacy migration in
  `client/src/file/unlocked_keyring.rs`. A recovery path that
  salvages good items from a damaged store — clearly marked
  unsafe — fits tam-ring's dump/restore thinking (P06).
- **Typed attributes via serde.** consider (P05).
  `Item::attributes_as::<T>()` deserializes the attribute map
  into a struct; schemas are the libsecret ones. Same lesson as
  libsecret-rs: attributes are the app-visible, unencrypted
  index — useful, and must carry no secrets.
- **One client crate serving both provider roles.** consider
  (P05). The same workspace builds the client, the
  `org.freedesktop.secrets` daemon, the portal, and helpers
  (`cli/`, `git-credential/`, `cargo-credential/`). Whether
  tam-ring owns the bus name is Fred's open question, but the
  workspace split — provider, client, helpers as separate small
  pieces — is the closest modern template the research found.

## Things to avoid

- **Async-everything for a one-shot C command.** tam-ring calls
  `secret-tool` (P05); an async Rust client with zbus/ashpd is
  the wrong weight on old hardware and outside the C17 rule.
- **Automatic backend switching as a silent default.** `new()`
  decides by sandbox detection; tam-ring's own commands should
  name the backend they used, every time.
- **Unencrypted temporary keyrings without a warning label.**
  `temporary_unencrypted()` exists for tests; the API allows
  `None` secrets throughout `UnlockedKeyring::load`. Fine for a
  library, but tam-ring must never offer an unencrypted mode
  that looks like the normal one.
- **Depending on the portal for the host path.** Sandboxed-apps
  support needs `org.freedesktop.portal.Secret`; on a Tamlinux
  host without xdg-desktop-portal that path is dead code, and
  the fallback must be visible, not accidental.

## Where to look

- `client/src/keyring.rs`: `Keyring::new/host/sandboxed`, backend
  enum, lock/unlock/search surface.
- `client/src/migration.rs`: `migrate()` host→sandbox move.
- `client/src/file/unlocked_keyring.rs`: load/load_unchecked,
  v0 legacy migration, temporary keyrings.
- `client/src/dbus/{service,collection,item,prompt,session}.rs`:
  the D-Bus client, session crypto choice.
- `README.md` (repo root): workspace map — daemon, portal, cli,
  git-credential, cargo-credential, pam, kwallet parser.
