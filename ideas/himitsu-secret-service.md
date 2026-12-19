# Ideas from himitsu-secret-service

Checked against the source: himitsu-secret-service 0.1 (pyproject.toml),
commit 38f1ae1 (2025-07-05), read 2026-12-19.

## What it is

- **Project:** himitsu-secret-service by Armin Preiml (~apreiml)
  (<https://git.sr.ht/~apreiml/himitsu-secret-service>), based on
  Mantas Mikulenas's secretsd (credits in README).
- **Language and license:** Python, MIT (LICENSE; pyproject.toml
  license = "MIT") — verified, resolving the CSV partial flag.
- **Scope:** a Secret Service daemon (`hisecrets-agent`) that forwards
  every operation to a Himitsu secret store through py-himitsu; the
  daemon owns no encryption of its own. 22 tracked files, most shared
  in shape with secretsd (collection/item/service/session/database).
- **Status:** small; Alpine/AUR packaged at 0.1.

## Ideas worth taking

- **Delegate lock/unlock/disclosure to the store's own agent.**
  consider (P05, P09). README Security section: secret values are marked
  secret in Himitsu, so "the user will be prompted on disclosure or
  deletion" by Himitsu, not by this daemon; Lock/Unlock D-Bus calls are
  explicitly unsupported. This is the cleanest bridge pattern in the
  set: tam-ring-as-router needs no unlock model of its own. Whether
  tam-ring is bridge-first or vault-first is Fred's open question.
- **One query namespace for everything** (`himitsu_secretsd/database.py`:
  every query prefixed `proto=secret-service`, collections and items
  distinguished by a `type` key, timestamps as ISO-8601 strings converted
  at the boundary). consider (P02). A single flat store with a type tag
  is simpler than a directory-per-collection tree (contrast mdellweg).
- **Reconnect-on-drop inside the database wrapper** (`__conn()` checks
  `client.status()` and reconnects on ConnectionError). adopt (P05) as
  a pattern for any tam-ring backend that talks to a long-lived agent
  (gpg-agent, a future keyring): fail/reconnect at the wrapper, not at
  every call site.
- **Punycode handling for labels/attributes** (`himitsu_secretsd/punycode.py`).
  consider (P01). Attribute values in Himitsu queries are restricted;
  tam-ring's own config already restricts account names to
  A-Z a-z 0-9 @ . _ + -, the same defensive instinct.

## Things to avoid

- **Claiming Lock/Unlock support that does nothing.** The daemon reports
  Locked=False always (item.py PROPERTIES). Honest in docs, but a client
  that calls Unlock and proceeds is misled; tam-ring must fail loudly.
- **Forking secretsd's whole D-Bus layer to change the backend.** Most
  files are near-copies of secretsd; the bridge idea is worth taking,
  the copy-paste structure is not.
- **Python + py-himitsu + dbus-python as a Tamlinux runtime.** No Python
  in Tamlinux repositories (Plan 68); the pattern transfers, code doesn't.

## Where to look

- `himitsu_secretsd/database.py`: the entire bridge idea in one file
  (add/list/update/delete via Himitsu queries).
- `himitsu_secretsd/item.py`, `collection.py`: D-Bus objects over the store.
- `README.md` Security section: the honest unlock statement to emulate.
- `docs/himitsu-secret-service.7.scd`: man page source.
