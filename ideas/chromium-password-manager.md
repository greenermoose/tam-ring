# Ideas from Chromium Password Manager

Checked against the source: Chromium HEAD, directory id
6a610a612310c54a841a7945451f9a533da2162 (read 2026-12-19; HEAD
date not retrieved — Chromium is a rolling tree, not a release).

## What it is

- **Project:** Chromium password manager
  (`components/password_manager/`), Chromium project (Google and
  contributors), <https://chromium.googlesource.com/chromium/src>.
- **Language and license:** C++. Tree `LICENSE` fetched and
  verified: BSD-style three-clause ("Redistribution and use in
  source and binary forms... Neither the name of Google LLC nor
  the names of its contributors..."). Resolves the CSV's
  "BSD-style (partial)" to BSD-3-Clause-style (Chromium's own
  wording, not an SPDX claim by the project).
- **Scope:** form parsing and classification, save/update prompts,
  password generation, `PasswordStore` backends, `LoginDatabase`
  (SQLite), OS-crypt key providers per platform, sync via Google
  account in Chrome.
- **Status:** active; rolling HEAD, dozens of releases a year.

## Ideas worth taking

- **Delegate the encryption key to the OS secret store on Linux.**
  consider (P02, P05). `components/os_crypt/async/browser/` has
  `freedesktop_secret_key_provider.cc`, `secret_portal_key_provider.cc`,
  `posix_key_provider.cc`, `keychain_key_provider.mm` (macOS) and
  `dpapi_key_provider.cc` (Windows) behind one `key_provider.h`.
  Chromium encrypts its SQLite `LoginDatabase` with a random key
  fetched from the platform store — on Linux, that store is the
  slot tam-ring would fill. Whether tam-ring owns
  `org.freedesktop.secrets` or delegates to it is Fred's open
  question, hence consider, not adopt.
- **A storage backend interface with test doubles.**
  adopt (P02). `password_store/` holds `fake_password_store_backend`
  and `mock_password_store_backend` beside `login_database.cc`.
  tam-ring's conformance tests should similarly run against a fake
  backend, not only the real encrypted store.
- **Form classification separated from storage.**
  consider. `password_form.cc`, `password_form_cache_impl.cc` and
  `password_form_filling.cc` are distinct from the store: heuristics
  decide what is a username/password field; the store only keeps
  `(origin, username, password)`. If tam-ring ever fronts a browser
  fill, keep detection and holding apart the same way.
- **Migration treated as a first-class path.**
  consider (P06). `http_password_store_migrator.cc` and
  `os_crypt_async_migrator.cc` exist because backends change under
  users. tam-ring needs a named migration story (gnome-keyring /
  KWallet / plaintext helpers) rather than a silent rename.

## Things to avoid

- **SQLite login database encrypted with a key from a per-app
  secret-service entry, as the model for tam-ring.** It works for a
  browser that must not prompt at OS login; it also means any
  same-user process that can ask the secret service for the
  "Chrome Safe Storage" key can decrypt the database offline.
  tam-ring's unlock model is an open question — do not import
  Chromium's answer by default.
- **Google-account sync as the lock-in path.** Sync is a Chrome
  feature, not a store property. tam-ring sync stays an open
  question (local file / self-hosted first).
- **The Chromium tree as a dependency.** Enormous, fast-moving,
  BSD-licensed but impractical to vendor into a C17 + libtam
  program. Read for shape, take nothing wholesale.

## Where to look

- `components/password_manager/core/browser/password_store/login_database.cc`:
  SQLite schema and async helper.
- `components/password_manager/core/browser/password_form.cc`,
  `password_form_filling.cc`: classification and fill.
- `components/os_crypt/async/browser/freedesktop_secret_key_provider.cc`
  and `secret_portal_key_provider.cc`: Linux key fetching.
- `LICENSE` at tree root: verified BSD-style terms.
