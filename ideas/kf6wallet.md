# Ideas from KF6Wallet (KWallet framework)

Checked against the source: invent.kde.org/frameworks/kwallet
`master` commit 9aee338 (2026-12-16), KF 6.34.0, read 2026-12-19.

## What it is

- **Project:** KWallet framework (KF6Wallet client API), KDE
  (<https://invent.kde.org/frameworks/kwallet>).
- **Language and license:** C++ (Qt6/KF6). Per-file SPDX: the
  client header `src/api/KWallet/kwallet.h` is
  `LGPL-2.0-or-later`; the repo `LICENSES/` directory also holds
  BSD-3-Clause, CC0-1.0, LGPL-2.0-only/or-later, LGPL-2.1-or-later
  and LGPL-3.0-or-later texts. So the CSV's "LGPL-2.1-or-later"
  is carried unresolved as a blanket label — check SPDX per file;
  the public client header is LGPL-2.0-or-later, verified.
- **Scope:** one repo, three parts (README.md): the `KWallet`
  client library (`src/api/KWallet/`), `kwalletd` (legacy
  `org.kde.kwalletd` D-Bus API, now a shim proxying to Secret
  Service), and `ksecretd` (a Secret Service provider, the old
  kwalletd codebase re-exposed). Library builds alone with
  `BUILD_KSECRETD=OFF`/`BUILD_KWALLETD=OFF`. Active (KF 6.34.0).
- **Principal developer:** KDE project (header copyright from
  2002 George Staikos; no single maintainer claimed).

## Ideas worth taking

- **Legacy API as a shim over Secret Service.** consider (P05).
  README: "kwalletd exposes the KWallet API and proxies it to
  Secret Service, it can use ksecretd or any other Secret Service
  provider", configurable in `kwalletrc` (`[KSecretD] Enabled=false`).
  This is the compat-shim lesson: tam-ring, if it provides
  Secret Service, should expect KDE apps still calling
  `org.kde.kwalletd6`/`org.kde.kwalletd` and plan a shim or a
  documented non-goal — not discover it later. (Bus ownership is
  Fred's open question; honouring the legacy API surface is the
  dependent, hence consider.)
- **One-way migration, explicitly switched.** consider (P05/P06).
  `[Migration] MigrateTo3rdParty=true` makes kwalletd, on first
  encounter, export all wallet entries into the new Secret
  Service provider. tam-ring needs an equally explicit,
  one-time, user-visible migration path for gnome-keyring/
  KWallet/keytar-era entries (research lesson 10) — config-gated,
  never silent, never both-ways.
- **Provider replaceability stated in the README.** consider (P05).
  "ksecretd … can be replaced with any other Secret Service
  provider." tam-ring should document its provider slot the same
  way: what owns `org.freedesktop.secrets`, how to swap it, how
  tam-ring detects/coexists rather than fighting for the name.
- **Wallet/folder/entry model as a client expectation.** consider
  (P04). `kwallet.h`: `Wallet::openWallet(name, WId, OpenType)`
  (Synchronous/Asynchronous/Path), `PasswordFolder()`/
  `FormDataFolder()` conventions ("automatically created … user
  may still delete it"), `readPassword`/`writePassword(key)` in a
  current folder, `EntryType` Password/Stream/Map. KDE apps on
  Tamlinux will ask for folders and binary/map entries; tam-ring
  conformance tests should include a KF6Wallet client, and any
  tam-ring store design must answer the folder question.
- **GPG-wallet caveat is documented, not hidden.** consider (P06).
  README "Known Issues": GPG wallets under ksecretd need
  `no-allow-external-cache` in `~/.gnupg/gpg-agent.conf`
  (BUG: 458085). tam-ring's gpg-agent interaction (P02) needs
  the same public known-issues treatment for its cache/lock model.

## Things to avoid

- **Qt/KF6 weight and the wallet-file format as tam-ring's own.**
  KWallet's file/GPG unlock options are KDE's to carry. tam-ring
  must not adopt the kwallet file format or require Qt.
- **Deprecated API carried forever.** `kwallet.h` keeps
  `KWALLET_DEPRECATED_VERSION(6,30)` entries (`sync()`, old
  lock) and `CMakeLists.txt` sets `EXCLUDE_DEPRECATED_BEFORE_AND_AT 0`
  because "deprecated part of the public DBus API … used by older
  applications". tam-ring should version its interface (P06
  `show --json`) instead of accumulating undead methods.
- **Assuming the daemon split is stable.** kwalletd/ksecretd
  roles inverted within one framework generation. tam-ring must
  not hard-couple to KDE's internal names (`org.kde.kwalletd6`
  paths) beyond the published D-Bus interfaces.
- **Blanket licence assumptions.** Mixed SPDX in one repo:
  reuse nothing without per-file checks.

## Where to look

- `README.md`: three components, migration config, GPG known issue.
- `src/api/KWallet/kwallet.h`: `Wallet` class, `OpenType`,
  `EntryType`, folder constants, deprecated markers (LGPL-2.0-or-later).
- `src/api/KWallet/kwallet.cpp`: D-Bus calls (`open`, `isOpen`,
  `hasFolder`, `readPassword`, `writePassword`).
- `src/api/KWallet/org.kde.KWallet.xml` and
  `org.freedesktop.Secrets.*.xml`: both wire surfaces.
- `CMakeLists.txt`: KF 6.34.0, `BUILD_KSECRETD`/`BUILD_KWALLETD`.
- `LICENSES/`: per-licence texts present in tree.
