# Ideas from keytar

Checked against the source: atom/node-keytar `master` commit
deae59a (2022-03-02), archived 2022-12-15, read 2026-12-19.
Dead upstream; this report's ceiling is the archived tree plus
its README — there is no active development to follow.

## What it is

- **Project:** keytar (node-keytar), Atom/GitHub
  (<https://github.com/atom/node-keytar>).
- **Language and license:** C++ + JavaScript (Node/Electron native
  addon); MIT, verified in `LICENSE.md` (Copyright 2013 GitHub
  Inc.).
- **Scope:** promise-based `getPassword`/`setPassword`/
  `deletePassword`/`findPassword`/`findCredentials(service,
  account)`. On Linux it is a thin wrapper over libsecret
  (`src/keytar_posix.cc`); macOS Keychain and Windows Credential
  Manager elsewhere. Version 7.9.0 (`package.json`). Archived
  2022-12-15, unmaintained — the influence is in the entry naming
  millions of Electron apps still use.
- **Principal developer:** GitHub Inc. (Atom team), per CSV.

## Ideas worth taking

- **One de-facto entry naming for Electron.** consider (P05).
  `keytar_posix.cc` defines the schema once:
  `org.freedesktop.Secret.Generic` with string attributes
  `service` and `account`, label `"<service>/<account>"`, stored
  in `SECRET_COLLECTION_DEFAULT` via `secret_password_store_sync`.
  Old Electron apps on Tamlinux will look for exactly this.
  tam-ring's migration notes (and any Secret Service provision)
  must interoperate with these attribute names, and its
  conformance tests should include a keytar-shaped lookup.
  (Whether tam-ring provides the service is Fred's open question.)
- **Search-all as the enumeration primitive.** consider (P06).
  `FindCredentials` uses `secret_service_search_sync` with
  `SECRET_SEARCH_ALL | SECRET_SEARCH_UNLOCK |
  SECRET_SEARCH_LOAD_SECRETS` so one call lists every account for
  a service, secrets loaded. Any tam-ring `dump`/inventory
  feature needs the same "list then read" care: unlocking during
  enumeration is a visible act, not a side effect to hide.
- **Null/false for absence, errors only for failure.** adopt (P06).
  `getPassword` yields `null` when absent (`FAIL_NONFATAL`);
  `deletePassword` yields `false`; GError becomes a rejected
  promise. tam-ring CLI exit statuses should keep "not found"
  distinct from "store broken/locked" — callers (mail tools)
  branch on it.
- **Async everywhere.** reject-for-tam-ring, noted for interop:
  every keytar function returns a promise. tam-ring is a
  synchronous CLI; the lesson is only that long unlock prompts
  must not block unrelated callers — tam-ring's lock-file model
  (oama.md) already avoids the daemon-side version of this.

## Things to avoid

- **Building on keytar.** Archived since 2022; prebuilt binaries
  per Node/Electron version are unmaintained. New Tamlinux code
  must not recommend it; the napi-rs binding is its successor.
- **Synchronous libsecret calls with no cancellable.**
  `keytar_posix.cc` passes `NULL` cancellable everywhere; a stuck
  unlock prompt blocks the caller indefinitely. tam-ring must
  bound prompt waits (pizauth's 10-second hook deadline is the
  model) and never let one caller's prompt freeze another's.
- **`strdup` of secrets without clearing.** `FindCredentials`
  copies account/password with `strdup`/`secret_value_get_text`
  and `free`s them unset. Fine for a 2022 addon; tam-ring must
  wipe secret buffers it copies (P02/P06).
- **Label-as-path confusion.** Encoding `service/account` into
  the human label invites parsing display text. tam-ring stores
  structured attributes and treats labels as display only.

## Where to look

- `src/keytar_posix.cc`: schema, `SetPassword`/`GetPassword`/
  `DeletePassword`/`FindPassword`/`FindCredentials`.
- `src/keytar_mac.cc`, `src/keytar_win.cc`: the other two stores
  behind the same API (context only).
- `lib/keytar.js`, `src/main.cc`, `src/async.cc`: promise wrapper.
- `README.md`: API contract (null/false semantics), install notes.
- `LICENSE.md`: MIT, verified. `package.json`: 7.9.0.
