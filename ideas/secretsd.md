# Ideas from secretsd

Checked against the source: secretsd 1.0 (setup.py version="1.0"),
commit 1ed5d6e (2026-11-08), read 2026-12-19.

## What it is

- **Project:** Mantas Mikulenas (grawity)
  (<https://github.com/grawity/secretsd>).
- **Language and license:** Python, MIT (LICENSE: "MIT License (also
  available at <https://spdx.org/licenses/MIT>)", (c) 2010-2016 Mantas
  Mikulenas; setup.py license="MIT") — verified, resolving the CSV
  "Not verified" flag.
- **Scope:** a generic Secret Service backend aimed at headless/minimal
  systems: SQLite storage, session-bus D-Bus only, no DE/X11/Wayland
  dependency. 20 tracked files (secretsd/{database,encryption,
  external_keys,collection,item,service,session,crypto_backend}.py).
- **Status:** small, ongoing; README badge jokes "tests pass: lol what
  tests" — accurate, see below.

## Ideas worth taking

- **SQLite + explicit schema versioning with in-place upgrades**
  (`secretsd/database.py`: version/sequence/parameters/collections/
  aliases/items/attributes/secrets tables; _upgrade_v0_to_v1,
  _v1_to_v4, _v2_to_v4, _v3_to_v4 re-encrypting on cipher change).
  consider (P02). A versioned local format with transactional upgrades
  is the right discipline for tam-ring's record store, whatever format
  Fred picks.
- **External key sources by specifier** (`secretsd/external_keys.py`
  load_ext_key/store_ext_key: `file:`, `env:`, `exec:"pass Apps/secretsd"`,
  `exec:"tpm_unseal ..."`, `kwallet:`). consider (P02, P09). Naming the
  key source in config — and refusing a bare filename ambiguity
  ("key location must be specified as 'type:rest'") — is exactly
  tam-ring's P01 strictness applied to keys.
- **Honest security section as the model to copy** (README): item names
  and attributes are cleartext in SQLite; passwords AES-CFB ("in
  hindsight, maybe not a very good choice"); all collections share one
  key and are always unlocked; any same-user program can read any
  secret. adopt (P01, P02) as documentation stance: tam-ring's docs
  should state its same-user trust model this plainly.
- **On-demand start instead of prompted unlock**: D-Bus activation after
  the key source is unlocked elsewhere (README Security, last paragraph).
  consider (P05, P08): a headless floor where the daemon never prompts
  and never shows UI — matches tam-ring on VT/SSH (P08).

## Things to avoid

- **AES-CFB8 storage cipher, later CFB128, now AES-CBC** (database.py
  upgrade comments call each choice poorly chosen in turn). Unauthenticated
  modes for stored secrets; tam-ring must use AEAD or encrypt-then-MAC
  from the first version, not upgrade into it.
- **Always-unlocked, Lock/Unlock unsupported** while reporting
  Locked=False: clients that lock() then read are silently unprotected.
- **No tests** (README badge): a credential store without tests is a
  liability; himitsu-secret-service inherited this code and its gaps.
- **Python runtime** (dbus-python, PyGObject, python-cryptography):
  excluded by Plan 68. Patterns transfer; code does not.

## Where to look

- `README.md`: dependencies, security section, key-source examples.
- `secretsd/database.py`: schema, key wrap/unwrap, upgrade chain.
- `secretsd/external_keys.py`: file/env/exec/kwallet key specifiers.
- `secretsd/encryption.py`, `crypto_backend.py`: AES-CBC/CFB + DH session.
- `secretsd/service.py`, `session.py`: D-Bus service and session crypto.
- `systemd/secretsd.service`, `dbus/org.freedesktop.secrets.service`: activation.
