# Ideas from GNOME Authenticator

Checked against the source: Authenticator 4.6.2 (`version:` in
`meson.build`), commit cc71140 (2026-12-06), read 2026-12-19.

## What it is

- **Project:** GNOME Authenticator, Bilal Elmoussaoui / GNOME
  World (<https://gitlab.gnome.org/World/Authenticator>).
- **Language and licence (verified):** Rust (GTK4/libadwaita);
  GPL-3.0-or-later (`LICENSE` is GPLv3; `meson.build` declares
  `license: 'GPL-3.0-or-later'`). Resolves the CSV licence.
- **Scope:** a desktop two-factor code generator: TOTP, HOTP and
  Steam methods; SHA-1/256/512; QR enrolment from camera or
  screenshot; an optional application lock password; a GNOME
  Shell search provider; and backup/restore converters for
  FreeOTP+, Aegis, andOTP, Google Authenticator and others.
- **Status:** active (HEAD 2026-12-06).

## Ideas worth taking

- **Delegate secret storage to the Secret Service.** consider
  (P05). Tokens are stored as items in `org.freedesktop.secrets`
  through the oo7 crate (`src/models/keyring.rs`: `store()`
  creates an item with `token_attributes()`), not in the app's
  own encrypted file. SQLite (`src/models/database.rs`, diesel
  migrations) holds accounts/metadata; the secret lives in the
  keyring. This is the coexistence answer research lesson 1
  asks tam-ring to make explicit — but bus ownership is Fred's
  open question 2, so consider, not adopt.
- **otpauth URI as the one interchange shape.** consider (P04,
  P05). `src/models/otp_uri.rs` parses/generates the standard
  `otpauth://` form with a `ZeroizeOnDrop` secret field, and the
  backup converters (`src/backup/`: `aegis.rs`, `andotp.rs`,
  `freeotp.rs`, `google.rs`, `bitwarden.rs`, `raivootp.rs`,
  `yandex.rs`) all funnel through restorable items. tam-ring
  TOTP import should accept the same URI, whatever stores it.
- **Steam as just another OTP method.** consider (P04). `OTP`
  in `src/models/otp.rs` carries `from_str_steam`/`steam()`
  beside `hotp()`/`totp()`; the method enum, not a fork, absorbs
  the variant. Cheap to mirror if tam-ring ever generates codes.
- **Import/export breadth as a trust feature.** consider (P05,
  P06). Encrypted and plain Aegis backups, andOTP, FreeOTP JSON
  are all first-class (`README.md` feature list). Revelation
  teaches the same lesson from the other direction. An exit
  ramp tam-ring users can actually use matters more than the
  navel-gazing format choice.
- **Zeroizing secret wrappers.** consider (P06). `OTPUri` derives
  `Zeroize`/`ZeroizeOnDrop` on the secret field; the crate
  choice is a Rust detail, the habit — clear secrets on drop —
  transfers to any tam-ring prompt/output code.

Honest security model: the optional lock password gates the UI.
`keyring.rs` stores an Argon2id-style hash of the entered
password (random 128-bit salt in the source; `encode_argon2`)
in the Secret Service and compares on unlock; the OTP secrets
themselves are protected by whatever the Secret Service
provider does, not by that password. That is a defensible
model, but tam-ring must describe it as delegation, not as
"the password encrypts your tokens".

## Things to avoid

- **A GNOME/GTK4 application as the design centre.** Tamlinux
  is terminal-first; a search provider and camera QR window do
  not transfer. Take the URI and import ideas, leave the shell.
- **SQLite as a second store to keep in sync.** Metadata in
  SQLite plus secrets in the keyring works here, but every
  added store is a consistency bug waiting. If tam-ring holds
  TOTP at all (open question 7), keep one home for the secret.
- **Plain-text backup as a silent default.** Converters handle
  unencrypted exports because users need migration; tam-ring
  should name plain-text export plainly when it offers it
  (research lesson 5).
- **The token hash as a lookup key without saying so.**
  `store()` derives `token_id` by Argon2-hashing the token
  itself and uses it as the keyring attribute. Clever, but
  anyone reading the database learns a verifier for each
  secret. Document such choices; do not copy silently.

## Where to look

- `src/models/keyring.rs`: Secret Service storage and the lock
  password hash.
- `src/models/database.rs`, `src/models/account.rs`,
  `src/models/accounts.rs`: SQLite metadata and migrations.
- `src/models/otp.rs`, `src/models/otp_uri.rs`,
  `src/models/algorithm.rs`: code generation and URI handling.
- `src/backup/mod.rs` and siblings: import/export converters.
