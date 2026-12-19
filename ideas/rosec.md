# Ideas from rosec

Checked against the source: rosec v0.2.4 (Cargo.toml version 0.2.4;
tag v0.2.4), commit 0afd70e (2026-12-17), read 2026-12-19.

## What it is

- **Project:** John Mylchreest (jmylchreest)
  (<https://github.com/jmylchreest/rosec>).
- **Language and license:** Rust, MIT (LICENSE, Copyright (c) 2025
  John Mylchreest) — verified; the CSV's GPL-3.0-or-later AUR listing
  was not found in the upstream tree and is unresolved downstream.
- **Scope:** a multi-provider secrets daemon (rosecd): local encrypted
  vault plus Bitwarden PM/SM, Proton Pass (experimental), KeePassXC
  .kdbx, and read-only GNOME Keyring migration providers, unified
  behind org.freedesktop.secrets, plus an SSH agent, live TOTP files,
  FIDO2 passkeys (opt-in uhid broker), XDG portal backend, PAM unlock,
  and sandboxed WASM (Extism) providers. 502 tracked files.
- **Status:** new and active in 2026; AUR/nixpkgs presence; docs site
  at jmylchreest.github.io/rosec. Provider claims are README claims,
  not run-tested here.

## Ideas worth taking

- **Provider trait with one write target** (`rosec-core/src/config.rs`
  ProviderEntry/ProviderClass; one provider designated for writes,
  others read/migration sources). consider (P02, P05). The transferable
  seed for tam-ring: many readable backends, exactly one writable
  store, named in config. Sync/multi-vault scope stays Fred's question.
- **Local vault crypto done carefully** (`rosec-vault/src/crypto.rs`:
  PBKDF2-SHA256 wrapping key, HKDF-SHA256 domain-separated MAC key
  ("rosec-vault-mac-v1"), AES-256-CBC + HMAC, Zeroizing keys; versioned
  payload codecs V2/V3/V5 in format.rs with deny_unknown_fields).
  consider (P02). Domain-separated MAC key and strict-versioned format
  are the takeaways, not the ciphers.
- **WASM-sandboxed providers with per-file allow-listing**
  (`rosec-wasm/src/lib.rs` WasmProvider over Extism; host_file/host_http
  capabilities). consider (P05, P06): a plugin that cannot read files
  it was not authorised for is the right shape if tam-ring ever loads
  provider definitions from scripts (Lua seam in the research file).
- **PAM unlock with provider classes and enrolment**
  (`rosec-core/src/config.rs` pam_allowed_providers defaulting to
  NativeVault+Enrolled; `contrib/pam/pam_rosec.c`, rosec-enroll).
  consider (P08). Cached remote credentials unlock at login only for
  enrolled providers — a useful consent gate for any cloud provider.
- **SSH agent + FUSE exposure of public material only**
  (`rosecd/src/ssh.rs`, `rosec-fuse`): public keys, generated ssh_config
  snippets, allowed_signers — never private keys on the FUSE tree.
  consider (P05) only as a boundary lesson: derived views expose
  public artifacts, secrets stay behind the agent protocol.

## Things to avoid

- **Scope aggregation as default**: five vault kinds + SSH + TOTP +
  passkeys + portal + PAM behind one bus name is the scope warning in
  the CSV. tam-ring is an on-demand OAuth token command first; borrow
  the provider seam, reject the surface.
- **Cloud-synced providers in the core path** (Bitwarden/Proton):
  network trust, account recovery and sync conflict policy are
  unresolved Fred questions for tam-ring (research open questions 2, 6).
- **Provisional format versions shipped in production code**
  (format.rs VaultVersion::ProvisionalHardwareV4 read-compat): format
  experiments must not reach users' vaults.
- **Rust workspace + Extism + uhid broker**: far beyond tam-ring's
  C17/libtam footprint.

## Where to look

- `README.md` feature table: the full scope in one screen.
- `rosec-core/src/config.rs`, `router.rs`, `provider_options.rs`: provider model.
- `rosec-vault/src/crypto.rs`, `format.rs`, `storage.rs`: local vault.
- `rosec-wasm/src/lib.rs`, `host_file.rs`: sandbox plugin host.
- `contrib/pam/pam_rosec.c`: PAM unlock integration.
- `doc/manual/`: the rendered docs source.
