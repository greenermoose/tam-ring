# Ideas from KWallet (ksecretd / kwalletd6)

Checked against the source: KDE Frameworks kwallet, KF_VERSION 6.34.0
(CMakeLists.txt, pre-release), commit 9aee338 (2026-12-16), read 2026-12-19.

## What it is

- **Project:** KDE (<https://invent.kde.org/frameworks/kwallet>).
- **Language and license:** C++. Sampled runtime files carry
  SPDX-License-Identifier: LGPL-2.0-or-later (ksecretd.cpp,
  kwalletbackend.cc); the LICENSES/ directory also ships LGPL-2.1-or-later,
  LGPL-3.0-or-later, BSD-3-Clause and CC0 texts for other files.
- **Scope:** three pieces: kwalletd6 (legacy org.kde.kwalletd API,
  now a proxy), ksecretd (org.freedesktop.secrets provider, the former
  kwalletd codebase), and kwalletbackend (the on-disk wallet format:
  Blowfish-CBC wallets or GnuPG-backed wallets via GPGME++). 308 files.
- **Status:** active in KDE Frameworks 6.

## Ideas worth taking

- **One store, two APIs: serve Secret Service natively in ksecretd and
  keep the legacy KDE API alive as a shim in front of it.** consider
  (P05). README states kwalletd "proxies it to Secret Service, it can
  use ksecretd or any other Secret Service provider". This is the
  compat-shim lesson: tam-ring need not choose between client
  generations if a shim is cheap — but only if tam-ring owns a bus
  name at all (Fred's open question).
- **Provider replaceable by config, no code change** (`[KSecretD]
  Enabled=false` in kwalletrc: kwalletd then talks to any system
  Secret Service provider). consider (P01, P05). tam-ring's P01 config
  should likewise name its backend (gpg/age/secret-tool) without
  recompiling — it already does; keep that property.
- **One-shot migration to a third-party provider, gated by an explicit
  config flag** (`[Migration] MigrateTo3rdParty=true`: first encounter
  exports all wallets into the new provider, README). adopt (P05) as a
  migration pattern: opt-in, runs once, names the destination. Directly
  relevant to the research file's gnome-keyring/KWallet exit-ramp point.
- **Wallet encryption scheme is a backend property, not hard-coded:**
  Blowfish wallet files (kwalletbackend/blowfish.cc, cbc.cc, sha1.cc) or
  GPG-backed unlock (HAVE_GPGMEPP paths in kwalletbackend.cc). consider
  (P02). tam-ring made the same choice explicitly (gpg vs age); KWallet
  shows the cost of carrying a legacy cipher for wallet compatibility.
- **Portal backend alongside the session service**
  (ksecretd/kwalletportalsecrets.*). consider (P05): sandboxed apps get
  per-app secrets through org.freedesktop.impl.portal.Secret rather
  than the session bus name.

## Things to avoid

- **Blowfish-CBC + SHA1 wallet format** for anything new
  (kwalletbackend/blowfish.cc, blowfishtables.h, sha1.cc). Compatibility
  only; never a model for tam-ring storage.
- **Two daemons where one would do.** ksecretd + kwalletd6 exist for
  KDE API history; tam-ring has no legacy API to protect.
- **The GPG-wallet/gpg-agent interaction bug** documented in the README
  (needs `no-allow-external-cache` in gpg-agent.conf, BUG 458085):
  prompt caching layers fighting each other is a standing hazard for
  tam-ring's P09 pinentry work too.

## Where to look

- `README.md`: component split, migration config, GPG known issue.
- `src/runtime/ksecretd/kwalletfreedesktop*.{h,cpp}`: Secret Service impl.
- `src/runtime/kwalletd/kwalletd.cpp`, `secretserviceclient.*`: the shim.
- `src/runtime/kwalletbackend/kwalletbackend.cc`: wallet format choices.
- `LICENSES/`: per-file licence texts; headers carry the SPDX identifier.
