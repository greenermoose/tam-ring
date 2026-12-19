# Ideas from andOTP

Checked against the source: andOTP master, commit 6c54b88
(last pushed 2022-06-14; repository archived), read 2026-12-19.

## What it is

- **Project:** andOTP, by Jakob Nixdorf (org `andOTP`; original
  fork credit to Bruno Bierbaumer's OTP Authenticator),
  <https://github.com/andOTP/andOTP>.
- **Language and license:** Java (Android 5.1+). `LICENSE.txt`
  verified via the GitHub licence API: MIT. (Direct raw fetch
  of `LICENSE` 404s; the file is `LICENSE.txt`.)
- **Scope:** a TOTP (RFC 6238) / HOTP (RFC 4226) authenticator:
  QR/manual enrolment, encrypted on-device storage, and — the
  boundary interest — three backup flavours: plaintext,
  password-protected, and OpenPGP-encrypted.
- **Status:** **unmaintained/archived upstream.** README states
  "This repository is currently unmaintained"; GitHub API:
  `archived: true`, last push 2022-06-14. Do not recommend the
  app; study only its backup/import shape.

## Ideas worth taking

- **Backup format as a first-class feature, in three tiers.**
  consider (P06). README: "Plain-text / Password-protected /
  OpenPGP-encrypted" backups, implemented as separate tasks
  (`PlainTextBackupTask.java`, `EncryptedBackupTask.java`,
  `PGPBackupTask.java` over `GenericBackupTask`,
  `Activities/BackupActivity.java`). tam-ring's dump/restore
  (adopted from pizauth) could offer the same tiering: readable
  export for migration, encrypted export for storage. Export
  format choice interacts with P02's open format question.
- **Seeds importable/exportable without the app.**
  consider (P06). andOTP's plaintext backup is a JSON entry
  list (`Database/Entry.java`, `EntryList.java`) that other
  authenticators (Aegis et al.) import. The lesson for any
  tam-ring TOTP scope (open question 7): emit `otpauth://`
  URIs and JSON plainly, or users are locked to tam-ring.
- **Two storage backends, user-chosen.** consider (P02).
  "Encrypted storage with two backends: Android KeyStore;
  Password/PIN" (README). Platform-key vs passphrase is exactly
  the P02/P09 choice tam-ring faces (Secret Service/keyring vs
  own passphrase vs hardware key); andOTP shows both offered
  side by side rather than one imposed.
- **Minimal permissions as a stated feature.** adopt (P01
  style). README advertises camera + storage only. tam-ring
  should state its own footprint as plainly in `printenv`/docs:
  which files, which helper programs (`gpg`, `secret-tool`,
  `curl`), nothing else.

## Things to avoid

- **Recommending or shipping an unmaintained authenticator.**
  Archived since 2022; no security fixes. Mobile boundary only.
- **Plaintext backup as a default or silent path.** andOTP
  offers it as an explicit choice; tam-ring dump must require
  the user to ask for plaintext by name (pizauth restore-error
  discipline, P06).
- **Android KeyStore / Android UI assumptions.** KeyStore
  key attestation, `BackupBroadcastReceiver` /
  `EncryptedBackupBroadcastReceiver` flows and Material themes
  do not transfer to a C17 CLI on old laptops.
- **Fork-of-a-fork drift.** andOTP began as a fork of the
  inactive OTP Authenticator and was "detached upon user
  request" (README). Provenance clarity (UPSTREAM.md) exists
  precisely for this; tam-ring takes ideas, not code, here.

## Where to look

- `README.md`: unmaintained notice, features, backup tiers,
  RFC 4226/6238 support.
- `app/src/main/java/org/shadowice/flocke/andotp/Database/Entry.java`,
  `EntryList.java`: entry/backup record shape.
- `.../Tasks/PlainTextBackupTask.java`,
  `EncryptedBackupTask.java`, `PGPBackupTask.java`: the three
  export paths over `GenericBackupTask`.
- `.../Activities/BackupActivity.java`: export UI flow.
- `LICENSE.txt`: verified MIT (via licence API; raw `LICENSE`
  does not exist).
