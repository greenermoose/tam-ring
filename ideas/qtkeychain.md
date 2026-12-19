# Ideas from QtKeychain

Checked against the source: frankosterfeld/qtkeychain `main`
commit bf15b9a (2026-11-19), `QTKEYCHAIN_VERSION 0.18.99`, read
2026-12-19.

## What it is

- **Project:** QtKeychain, by Frank Osterfeld
  (<https://github.com/frankosterfeld/qtkeychain>).
- **Language and license:** C++ (Qt 5/6); BSD-3-Clause, verified
  in `COPYING` (three redistribution conditions, "Modified BSD"
  per `ReadMe.md`). Resolves the CSV BSD-2-vs-BSD-3 packaging
  conflict: BSD-3-Clause is what the upstream file says.
- **Scope:** async `Job`-based `setPassword`/`getPassword` over
  platform stores. On Linux (`qtkeychain/keychain_unix.cpp`) it
  detects the desktop environment and picks libsecret/Secret
  Service, GNOME Keyring, or KWallet 4/5/6 (`org.kde.kwalletd6`
  etc.); macOS Keychain, Windows Credential Manager/CryptProtectData,
  Android/iOS stores elsewhere. Active; pushed 2026-11-24.
- **Principal developer:** Frank Osterfeld.

## Ideas worth taking

- **No plaintext unless explicitly requested.** adopt (P02).
  `ReadMe.md`: "It will not store any data unencrypted unless
  explicitly requested (`setInsecureFallback(true)`)." The
  plaintext store (`qtkeychain/plaintextstore.cpp`, QSettings
  `<key>/data` + `<key>/type`) exists but is opt-in. tam-ring
  must adopt this rule absolutely: no silent plaintext fallback,
  ever (research lesson 5).
- **Desktop detection, then a named backend.** consider (P05).
  `keychain_unix.cpp:detectDesktopEnvironment()` reads
  `XDG_CURRENT_DESKTOP`/`DESKTOP_SESSION`/`KDE_SESSION_VERSION`
  (adapted from Chromium's `xdg_util.cc`) and
  `detectKeyringBackend()` then chooses. On Tamlinux (tam-pane,
  no GNOME/KDE session) Qt apps will land on "Other" → libsecret
  or nothing; tam-ring conformance testing must include a
  QtKeychain client in exactly that environment, and its docs
  should say which branch a Tamlinux user gets.
- **Availability probes must not freeze the GUI.** consider (P06).
  `isKwalletAvailable()` in `keychain_unix.cpp` deliberately
  uses `org.freedesktop.DBus.Peer.Ping` instead of an
  application method, because kwalletd stops answering while its
  unlock dialog is up — the old code froze apps for the full
  25-second D-Bus timeout on the GUI thread (measured on Kubuntu
  26.10, quoted in the comment). tam-ring, if it serves prompts,
  must answer cheap liveness probes while a prompt is pending.
- **Rich, named error enum.** consider (P04, P06). `QKeychain`
  distinguishes `KeychainLocked`, access-denied and other errors,
  and `Job::errorString()` was clarified (HEAD commit) to not be
  only for `OtherError`. tam-ring's status/output design should
  publish the same kind of table (cf. keyring-rs Error codes).
- **Mode/accessibility is per-write metadata.** consider (P06).
  `PlainTextStore` persists a job `Mode` beside the data, and
  macOS jobs carry `setAppleKeychainAccessibility()` (e.g.
  `AfterFirstUnlock`) so background jobs fail with
  `KeychainLocked` instead of silently weakening protection.
  tam-ring's locked/unlocked visibility (research lesson 2)
  needs an equivalent per-entry decision, stated plainly.

## Things to avoid

- **Environment-sniffing as backend policy.** DE detection from
  env vars is fragile (nested/SSH/VT sessions lie). tam-ring
  config must name its store (P01); sniffing is only a client
  behaviour to test against, never to copy.
- **Blocking D-Bus probes on the caller's thread.** The
  25-second freeze story above is the warning: never probe a
  prompting store with a blocking application-level call.
- **QSettings as a secret store (when fallback is on).** The
  plaintext store writes secrets to `QSettings` files. That is
  the documented opt-in danger; tam-ring must not grow an
  equivalent "convenient" mode without Fred's explicit word.
- **The Qt/C++ job framework itself.** tam-ring is C17/CLI;
  QtKeychain is a client to interoperate with, not a base.

## Where to look

- `ReadMe.md`: platform matrix, insecure-fallback rule, macOS
  keychain preferences, locked-access notes.
- `qtkeychain/keychain_unix.cpp`: `detectDesktopEnvironment`,
  `detectKeyringBackend`, `isKwalletAvailable` (Peer.Ping).
- `qtkeychain/plaintextstore.cpp`: the opt-in plaintext store.
- `qtkeychain/libsecret.cpp`, `gnomekeyring.cpp`: Linux backends;
  `org.kde.KWallet.xml`: KWallet interface used.
- `COPYING`: BSD-3-Clause, verified. `CMakeLists.txt`: 0.18.99.
