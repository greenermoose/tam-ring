# Ideas from AuthPass

Checked against the source: AuthPass 1.9.13+167
(`authpass/pubspec.yaml`), commit 22c0818 (2026-12-17),
read 2026-12-19.

## What it is

- **Project:** AuthPass, by Herbert Poul (CSV; `LICENSE` and repo
  agree) (<https://github.com/authpass/authpass>).
- **Language and licence (verified):** Dart/Flutter, GPL-3.0
  (top-level `LICENSE` is the GPLv3 text). Resolves the CSV line;
  the "or later" question is not stated in the pubspec.
- **Scope:** one Flutter codebase (Linux/macOS/Windows/Android/iOS)
  over KDBX3/KDBX4 via the `kdbx` Dart package, with cloud storage
  providers (WebDAV, OneDrive, Google Drive, Dropbox) and autofill.

## Ideas worth taking

- **The vault file is the sync unit; cloud is just transport.**
  consider (sync — Fred's open question). `authpass/lib/cloud_storage/`
  providers (e.g. `webdav/webdav_provider.dart`) use conditional
  requests — `If-None-Match` on read, `If-Match` with the returned
  ETag on write (lines 319ff) — so a changed-on-server vault is
  detected instead of silently overwritten. Any tam-ring sync over
  user-chosen storage needs this optimistic-concurrency check or
  better; "copy the file" (KeePass) loses edits.
- **Duplicate-UUID repair as a first-class flow.** consider (P06).
  `lib/ui/widgets/duplicate_uuid_repair.dart` detects UUID collisions
  (a known multi-device KDBX accident) and offers repair instead of
  corrupt-on-save. A tam-ring store merged from two machines needs
  the same "say so, offer repair" behaviour.
- **KDF fingerprint shown in the UI** (`manage_file.dart`: "Kdf:
  Argon2, parallelism: ..., memory: ..., iterations: ...").
  consider (P02). Users can see how expensive their vault's unlock
  is; tam-ring's `show` (P05) should report the store's parameters.
- **Autofill on mobile as a separate module** (`autofill_module/`).
  consider only as evidence that fill is platform-gated work, not a
  CLI flag. Tamlinux has no mobile target.
- **One entry model, KDBX-native fields (TOTP as a KDBX field).**
  consider (P04). TOTP, custom icons and attachments ride inside
  the file format rather than a sidecar database.

## Things to avoid

- **Flutter/Electron-class footprint** for a local vault tool. The
  research file names Flutter and Electron vaults as counter-examples
  for old hardware; AuthPass is the Flutter case. tam-ring stays C17.
- **Cloud accounts as the onboarding path.** AuthPass's strengths
  (provider sign-in) are exactly tam-ring's non-goals: no server, no
  account, user-chosen storage only.
- **Depending on a single-language KDBX library's quirks.** The
  `kdbx` Dart package is external to this repo; format truth lives in
  KeePassXC's readers (keepassxc.md), not in one client.

## Where to look

- `authpass/lib/bloc/kdbx_bloc.dart`, `lib/cloud_storage/`: load/save
  and providers; `webdav/webdav_provider.dart` for ETag handling.
- `authpass/lib/ui/widgets/duplicate_uuid_repair.dart`,
  `lib/ui/screens/manage_file.dart`: repair flow, KDF display.
- `authpass/pubspec.yaml` (version), `LICENSE`.
