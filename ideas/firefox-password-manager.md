# Ideas from Firefox Password Manager

Checked against the source: mozilla-central changeset 7c3d57bc1033
(read 2026-12-19; changeset date not retrieved). This is an in-tree
browser feature, not a standalone project with its own repository.

## What it is

- **Project:** Firefox built-in password manager (`about:logins`),
  Mozilla. In-tree in Firefox (`toolkit/components/passwordmgr/`),
  not a separate repo; the CSV row correctly says "no public repo
  found in this pass (in-tree in Firefox)".
- **Language and license:** JavaScript (`.sys.mjs`), C++, some Rust.
  Per-file header verified: `LoginManager.sys.mjs` carries the
  Mozilla Public License v2.0 ("This Source Code Form is subject to
  the terms of the Mozilla Public License, v. 2.0"). The tree-level
  `LICENSE` only points to `toolkit/content/license.html`, so the
  licence is MPL-2.0 per file, resolved from the header, not the
  CSV's "(partial)".
- **Scope:** save/update prompts on form submit, autofill,
  suggested-password generation, `logins.json` encrypted with a key
  held in NSS `key4.db`, optional Primary Password, optional Firefox
  Sync, breach-monitor alerts, CSV/JSON import and export.
- **Status:** active, shipping with Firefox.

## Ideas worth taking

- **OS-authentication gate for reveal, separate from storage
  encryption.** consider (P09). Firefox can require the OS login /
  biometric before showing a saved password in `about:logins`,
  independently of the Primary Password that decrypts the store.
  That two-layer shape maps to tam-ring's P09 pinentry/askpass
  work, but the unlock model itself is Fred's open question, so
  this stays consider until P07-P09 settle it.
- **Default-off master password, stated plainly.** consider (P02,
  P09). Firefox protects `logins.json` with a random key in
  `key4.db` by default and only asks for a Primary Password
  if the user opts in. The honest security model — "your session
  and profile protect these logins unless you add a password" — is
  worth copying in wording even if tam-ring chooses differently.
- **Save/update prompt timing tied to successful form submission,
  not field focus.** consider. `LoginManager.sys.mjs` defines
  `PERMISSION_SAVE_LOGINS = "login-saving"` and runs in the parent
  process only; prompts fire after a submit the browser judged
  successful. For tam-ring's browser-fill slot this is the timing
  lesson, though the fill protocol itself is an open question.
- **CSV import/export as an exit ramp.** consider (P06). Firefox
  users expect a plaintext CSV export (with warnings) and import.
  A dump/restore story that includes the format users already
  know lowers lock-in fear; pizauth's `dump`/`restore` is the
  tam-ring-shaped version already adopted.
- **Breach alerts as a separate, clearly-labelled service.**
  consider (P06). Leak checking is presented as distinct from
  storage, so disabling it does not weaken the vault. tam-ring
  should likewise never bundle a phone-home check into holding
  tokens silently.

## Things to avoid

- **NSS `key4.db` + `logins.json` as a format to reuse.** It is a
  browser-profile-internal pair, entangled with NSS and Sync.
  tam-ring's format is Fred's open question; do not inherit
  Mozilla's by accident.
- **Sync tied to a vendor account as the only multi-device path.**
  Firefox Sync is fine for Firefox; tam-ring sync (none, local
  file, self-hosted) remains an open question in the research file.
- **Shipping the manager only inside a browser.** `about:logins`
  serves no one without Firefox open. tam-ring's CLI-first shape
  (P01 printenv, P04 access) is the corrective.

## Where to look

- `toolkit/components/passwordmgr/LoginManager.sys.mjs`: save
  permission, parent-process rule, storage entry point.
- `toolkit/components/passwordmgr/passwordstorage.sys.mjs`
  (`LoginManagerStorage`): `logins.json` read/write.
- `toolkit/content/license.html` and per-file MPL-2.0 headers.
- Mozilla support docs for `about:logins`, Primary Password, and
  CSV import/export (support.mozilla.org blocked the automated
  fetch on 2026-12-19; statements above rest on the CSV row plus
  the in-tree file header, not the support pages).
