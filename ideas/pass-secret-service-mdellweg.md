# Ideas from pass_secret_service (mdellweg)

Checked against the source: pass_secret_service, commit 4ba0f4b
(2026-07-15, "Merge pull request #44 ... python-3.14-eventloop-fix"),
read 2026-12-19. No version number in pyproject.toml (black config only);
cite the commit.

## What it is

- **Project:** Matthias Dellweg (mdellweg)
  (<https://github.com/mdellweg/pass_secret_service>).
- **Language and license:** Python. LICENSE is the GPLv3 text; setup.py
  passes the LICENSE file text as the licence string and no
  only/or-later grant or SPDX identifier was found. CSV's
  "GPL-3.0-only" is **unresolved** from primary sources.
- **Scope:** the earlier Python Secret Service provider over pass,
  via pypass (PasswordStore). Collections are directories under
  <store>/secret_service/, items are `<uuid>.gpg` files plus a sibling
  `<uuid>.properties` JSON (common/pass_store.py). 39 tracked files.
- **Status:** low activity upstream (2026 commit is a Python 3.14
  event-loop fix from a contributor); still packaged downstream.

## Ideas worth taking

- **pass layout as backend, with pypass doing the GPG work**
  (PassStore.set_item_password/get_item_password delegating to
  pypass insert/get_decrypted_password). consider (P02) — same lesson
  as grimsteel, earlier and simpler: the store the user already syncs
  becomes the keyring. Superseded by grimsteel's maintained version.
- **Properties sidecar files** (`<item>.properties`, `.aliases` JSON,
  collection `.properties` in pass_store.py) keep D-Bus metadata next
  to the encrypted value without a database.
  consider (P01, P02): tam-ring's record format should likewise keep
  non-secret metadata inspectable; but JSON sidecars written
  non-atomically are a hazard (see avoid).
- **Tests ship with the provider** (test/test_service.py,
  test_collection.py, test_items.py, test_session.py, test_tools.py
  with a fixture GPG key). adopt (P09) as expectation: a provider
  without tests for session/prompt edges is not done. tam-ring's
  `make sanitize` culture already assumes this.

## Things to avoid

- **Prompt interface left as an unshipped stub**: interfaces/prompt.py_tilt
  is never imported (note the .py_tilt suffix), and service/collection/
  item return prompt = "/" everywhere. Unlock() therefore cannot prompt;
  pass's own GPG pinentry becomes the de facto prompter. This is the
  cautionary tale for P09: either implement Prompt or refuse Unlock
  loudly — never return a root-path prompt and hope.
- **Non-atomic JSON writes** (save_aliases, save_item_properties open
  and dump directly): a crash mid-write corrupts aliases/properties.
  tam-ring writes via temp-file + rename under lock (oama.md records
  the race that motivates this).
- **Bare `except Exception: aliases = {}`** in get_aliases /
  get_collection_properties: corrupt state silently becomes empty state.
  tam-ring's P01 stance is the opposite: refuse the config, name the error.
- **Python + pypass + dbus-python runtime**: excluded by Plan 68
  (no Python in Tamlinux repos), and the pypass typo workaround at the
  top of pass_store.py (`get_decypted_password`) shows the dependency risk.

## Where to look

- `pass_secret_service/common/pass_store.py`: the whole storage model.
- `pass_secret_service/interfaces/service.py`: prompt="/" stubs.
- `pass_secret_service/interfaces/prompt.py_tilt`: the unfinished Prompt.
- `test/`: fixture-key tests worth mirroring as scenarios, not code.
- `systemd/`: D-Bus activation units (dbus-org.freedesktop.secrets.service).
