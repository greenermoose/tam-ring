# Ideas from SecretStorage

Checked against the source: SecretStorage 3.5.0 (pyproject
version), commit ae65d9ed (2026-11-27), read 2026-12-19.
Source: github.com/mitya57/secretstorage, `master`.

## What it is

- **Project:** SecretStorage, by Dmitry Shachnev (mitya57).
- **Language and licence:** Python (>= 3.10); `pyproject.toml`
  declares `BSD-3-Clause` and the `LICENSE` file matches
  (Copyright 2012-2025 Dmitry Shachnev). Resolved.
- **Scope:** direct Python bindings to the Secret Service D-Bus
  API over Jeepney (no GLib): `Item` and `Collection` classes,
  create/edit/delete/lock/unlock, encrypted sessions via
  `python-cryptography`. Two dependencies total.

## Ideas worth taking

- **The dependency-light probing client.** adopt (P05, P06).
  The README's test recipe is the model: run the suite under
  `dbus-run-session --`, with gnome-keyring as reference server,
  and it notes the suite fails if the `default` collection
  exists *locked*, but works against the temporary `session`
  collection when no default exists. tam-ring's conformance
  testing (P06) should use exactly this: a pure-Python client
  with no GNOME libraries, against a throwaway session bus, so
  a provider bug cannot hide behind a shared library.
- **Encrypted session by default, done visibly.** consider
  (P05). `open_session` in `secretstorage/util.py` starts a
  `dh-ietf1024-aes128-cbc-pkcs7` session (DH public key sent as
  `('ay', key.to_bytes(128, 'big'))`), falls back to unencrypted
  only when the server offers no algorithm, and
  `format_secret` AES-CBC-encrypts the secret under the derived
  key, setting `encrypted = False` explicitly on the fallback
  path. The flag exists so callers *can* see plaintext happened.
  tam-ring probing code should keep equivalent visibility.
- **Prompts executed synchronously, result typed.** consider
  (P09). `exec_prompt` in `util.py` calls `Prompt` and waits for
  `Completed(signature, result)`, returning `(dismissed,
  (signature, unlocked))`; `unlock_objects` uses the signature
  (`'ao'` for unlock) to decode the result. This is the client
  side of the prompt protocol any tam-ring provider must serve:
  prompt objects are per-operation, dismissable, and typed.
- **`check_service_availability` before anything else.** consider
  (P05). `secretstorage/__init__.py::check_service_availability`
  probes `org.freedesktop.secrets` ownership up front instead of
  failing deep inside a store call. tam-ring's `secret-tool`
  backend should surface "no Secret Service on the bus" as its
  own error, not as a lookup miss.

## Things to avoid

- **Python in the shipped path.** Tamlinux repositories carry no
  Python (Plan 68); SecretStorage is a laboratory instrument
  and a test client only, never a tam-ring dependency.
- **Jeepney blocking I/O as a model for tam-ring.** Fine for a
  probe; tam-ring's own client path is `secret-tool` subprocess
  calls with deadlines (P05), not a D-Bus library link.
- **Testing against a locked default collection.** The README's
  warning is a trap: tests against a real user keyring are
  flaky and can prompt on the user's desktop. Isolated session
  bus, temporary collections, always.
- **1024-bit DH as anything but spec compliance.** The session
  algorithm is dictated by the Secret Service spec, not chosen
  for strength; do not copy it into any tam-ring-designed
  protocol.

## Where to look

- `secretstorage/util.py`: `open_session`, `format_secret`,
  `exec_prompt`, `unlock_objects` — the whole encrypted-session
  and prompt flow in ~230 lines.
- `secretstorage/__init__.py`: `Item`, `Collection`,
  `check_service_availability`, `dbus_init`.
- `tests/` (`python3 -m unittest discover -s tests`): suite
  shape against a real daemon.
- `README.rst`: requirements, headless test recipe, the locked
  default-collection warning.
