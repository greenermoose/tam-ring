# Ideas from libsecret

Checked against the source: libsecret 0.21.8.2 (meson version), main
commit da839436 (2026-12-03, translation commit), read 2026-12-19.
Source fetched from gitlab.gnome.org/GNOME/libsecret raw `main`.

## What it is

- **Project:** libsecret, GNOME project
  (<https://gitlab.gnome.org/GNOME/libsecret>). C/GObject client
  library plus the `secret-tool` CLI.
- **Language and licence:** C; `COPYING` is LGPL-2.1. `meson.build`
  declares `LGPL-2.1-or-later AND GPL-2.0-or-later AND Apache-2.0`
  (tool/egg parts GPL/Apache), so the library proper is
  LGPL-2.1-or-later, licence resolved.
- **Scope:** the canonical C client for the freedesktop Secret
  Service. Two backends behind one `SecretBackend`: the D-Bus
  service, or an encrypted file keyed by a master secret from the
  `org.freedesktop.portal.Secret` portal. Async-first GObject API
  with `*_sync` wrappers (`secret_service_get_sync` etc.).
- **Size/status:** `secret-service.c` alone is ~2,000 lines;
  `secret-collection.c` and `secret-item.c` ~2,200 and ~2,100.
  Active; Arch core package.

## Ideas worth taking

- **One backend interface, backend chosen by environment.** consider
  (P05). `_secret_backend_ensure_extension_point` in
  `libsecret/secret-backend.c` picks the `file` extension when
  `/.flatpak-info` exists or `SNAP_NAME` is set and the portal
  version checks out, else the D-Bus service. The shape — tam-ring
  as a client of a Secret Service, a file, or a portal-keyed file,
  chosen in one place — is the right seam; which backends tam-ring
  ships is Fred's open question, so not adopt.
- **Schemas: named attribute sets with typed values.** consider
  (P05). `secret_schema_newv` in `libsecret/secret-schema.c` fixes
  attribute names and types (string/integer/boolean, stored as
  strings on the wire); a schema is itself stored as an attribute
  and lookups match on it unless `SECRET_SCHEMA_DONT_MATCH_NAME`.
  This is the de facto app-password contract (`application`,
  `account`, … in `secret-tool`). If tam-ring ever acts as a
  provider or a probing client, schema-shaped search is what real
  apps send. libsecret-rs's doc note is the honest warning: the
  attributes are "not stored in an encrypted fashion".
- **File fallback encrypted per item, key derived from a portal
  secret.** consider (P02, P05; format is Fred's open question).
  `secret-file-collection.c` derives the key with
  `egg_keyring1_derive_key(password, …)` (with libgcrypt when
  `WITH_GCRYPT`) and encrypts each item with PKCS#7 padding via
  `egg_keyring1_encrypt`; `_secret_file_item_decrypt` reads a
  `(a{say}@ay)` variant. Per-item encryption means one corrupt item
  does not lose the whole file — worth copying whatever format
  Fred picks.
- **Async API with sync wrappers, cancellation everywhere.** consider
  (P05). Every store/lookup/search/clear has `_async`/`_finish`/
  `_sync` forms taking a `GCancellable`. tam-ring is C17 sync
  one-shot commands, so the shape matters mainly when tam-ring
  *calls* libsecret-backed tools: expect prompt/cancel semantics,
  not instant returns.
- **`secret-tool` as the reference probing CLI.** adopt (P05, P06).
  tam-ring's P05 Secret Service backend goes through `secret-tool`
  with the record on stdin; using the same tool to test against
  gnome-keyring and oo7 gives one conformance client for free.
- **Prompt is a first-class D-Bus object, not a side channel.**
  consider (P09). `secret_service_real_prompt_sync/_async` in
  `secret-service.c` drives `org.freedesktop.Secret.Prompt`
  (`Prompt`/`Dismiss`/`WindowID`). Any provider tam-ring ships
  must implement prompt dismissal and window-ID parenting or apps
  hang silently; the pinentry work in P09 is a different protocol
  and does not cover this.

## Things to avoid

- **GObject/GLib/GIO as a dependency.** No tam-ring binary may link
  GLib (P09 states this for pinentry/askpass; P05 already depends
  only on optional `secret-tool`).
- **The silent backend switch.** A sandboxed app that asked for the
  Secret Service quietly gets a local encrypted file instead. For
  tam-ring's own store, where a secret lives must be named in
  output/docs (research lesson 5), never switched by environment
  detection alone.
- **Attributes in plaintext.** Schemas and attributes travel and
  sit unencrypted; only the secret value is protected. tam-ring
  must not put account-scoping secrets in attribute-like fields.
- **The egg/crypto code as a library to reuse by copying.** It is
  GPL-2.0-or-later territory in places (see `meson.build` licence
  expression); read for ideas, do not lift code without recording
  it in UPSTREAM.md/COPYRIGHT.

## Where to look

- `libsecret/secret-backend.c`: backend selection (flatpak/snap
  detection, portal version check), `secret_backend_get`.
- `libsecret/secret-service.c`: D-Bus client, prompt handling,
  `secret_service_get_sync`, ensure-for-flags.
- `libsecret/secret-file-collection.c`: key derivation
  (`egg_keyring1_derive_key`), per-item encrypt/decrypt.
- `libsecret/secret-schema.c`: typed attribute schemas, match flags.
- `libsecret/secret-tool.c`: the CLI tam-ring P05 calls.
- `README.md`: the two-backend contract in one paragraph.
