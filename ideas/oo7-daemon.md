# Ideas from oo7-daemon

Checked against the source: oo7 workspace 0.8.0-alpha (Cargo.toml
[workspace.package]), commit be38822 (2026-12-10), read 2026-12-19.

## What it is

- **Project:** linux-credentials contributors
  (<https://github.com/linux-credentials/oo7>); LICENSE copyrights
  Bilal Elmoussaoui, Sophie Herold, Maximiliano Sandoval, Dhanuka
  Warusadura et al.
- **Language and license:** Rust, MIT (LICENSE) — verified.
- **Scope:** a workspace, not one binary: `server/` (oo7-daemon,
  org.freedesktop.secrets), `client/` (oo7 crate + file backend),
  `cli/` (secret-tool replacement), `portal/` (impl.portal.Secret),
  `pam/`, `cargo-credential/`, `git-credential-oo7/`, and kwallet
  .kwl migration parsers. 236 tracked files. Arch Extra packages it
  as a gnome-keyring replacement.
- **Status:** active; 0.8.0-alpha on main.

## Ideas worth taking

- **Separate pieces, separately shippable: daemon, client library,
  CLI, portal backend, PAM unlock, credential helpers** (README tree).
  consider (P05, P09). tam-ring is one C command today; oo7 shows the
  decomposition if a provider role is ever adopted — the pieces are
  the useful part, not Rust.
- **Per-item encrypted file format compatible with libsecret's file
  backend, with attributes searchable via HMAC without decrypting**
  (client/src/file/mod.rs: PBKDF2-HMAC-SHA256, >=100000 iterations,
  32-byte salt; AES-128-CBC + HMAC-SHA256, FIPS 140-3 choices noted).
  consider (P02). Interop with existing libsecret files is a migration
  asset; the cipher choices are gnome-keyring's legacy, not tam-ring's
  to inherit blindly (format is Fred's open question).
- **Automatic migration of gnome-keyring keyrings (encrypted binary and
  plain) into the new format on the server side** (server/README.md
  Storage; client/src/file/api/legacy_keyring/). adopt (P05) as the
  migration pattern: read the old store, write the new, keep the user
  out of file surgery. Same pattern as KWallet's migration flag.
- **Unlock without a prompted password: systemd credential
  `oo7.keyring-encryption-password` from the user credstore, or `--login`**
  (server/README.md, with an explicit TPM/root decryption warning).
  consider (P06, P08). Honest warning included; tam-ring unlock model
  remains Fred's open question.
- **Pluggable prompters with mock implementations for tests**
  (server/src/gnome/prompter.rs + mock_prompter.rs, plasma/prompter.rs).
  adopt (P09) as a test pattern: a mock prompter lets every D-Bus path
  run headless in CI. tam-ring's P09 pinentry/askpass needs the same.
- **Sandbox-aware client: D-Bus backend vs encrypted-file backend keyed
  through the Secret portal, with migration between them** (client/src/file/).
  consider (P05). Sandboxed apps never touch the session bus name; the
  client chooses. Relevant if tam-ring ever has sandboxed consumers.

## Things to avoid

- **AES-128-CBC + HMAC with one key for both** (client/src/file/mod.rs
  design note): inherited libsecret format, FIPS-approved but dated.
  tam-ring's P02 gpg/age backends are the better starting point.
- **The Rust workspace size as a model**: 236 files, OpenSSL/native
  crypto duality (client/src/crypto/{native,openssl}.rs). tam-ring is
  C17 + libtam; borrow decompositions, not dependencies.
- **Requiring a kill of gnome-keyring-daemon before oo7-daemon can take
  the name** (README Hacking section): name takeover must be explicit
  and reported, as gopass-secret-service's `--replace` does.

## Where to look

- `server/README.md`: storage location, migration, unlock, logging.
- `client/src/file/mod.rs`: the file format, fully documented in-module.
- `server/src/{service,collection,item,prompt,session}.rs`: daemon logic.
- `server/src/migration.rs`, `pam_listener/`, `login.rs`: migration/unlock.
- `portal/`, `cli/`, `git-credential/`, `cargo-credential/`: the side pieces.
