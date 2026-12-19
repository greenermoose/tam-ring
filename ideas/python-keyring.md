# Ideas from python-keyring

Checked against the source: jaraco/keyring `main` commit 99f7ed9
(2026-10-29), read 2026-12-19. No `LICENSE` file in the tree;
licence is declared in `pyproject.toml`.

## What it is

- **Project:** keyring (Python), by jaraco and contributors
  (<https://github.com/jaraco/keyring>).
- **Language and license:** Python; MIT, verified in `pyproject.toml`
  (`license = "MIT"`, build via `coherent.licensed`). The CSV also
  noted a PSF mention from PyPI text; that conflict is not present in
  the current `pyproject.toml` — treat MIT as resolved, PSF as stale
  PyPI metadata. Size is a small library plus CLI.
- **Scope:** `get_password`/`set_password`/`delete_password(service,
  username)` over pluggable backends discovered by entry point. On
  Linux the recommended backend is Secret Service via the separate
  SecretStorage package (`keyring/backends/SecretService.py`);
  `keyring/backends/kwallet.py` and macOS/Windows backends sit
  beside it. Active (25.x-era packaging in the CSV).
- **Principal developer:** jaraco (project handle, as in the CSV).

## Ideas worth taking

- **Fail loudly when no backend exists.** consider (P05). The default
  fallback is `keyring/backends/fail.py:Keyring`, priority 0, which
  raises `NoKeyringError` on every operation. tam-ring as a Secret
  Service *client* should inherit this: if tam-ring provides or
  delegates `org.freedesktop.secrets`, a Python tool must get an
  error naming the missing store, not a silent plaintext file. (Which
  store tam-ring owns is Fred's open question; the fail-loud shape
  does not depend on it.)
- **Backend selection order is explicit and inspectable.** consider
  (P01, P05). `keyring/core.py:_detect_backend` tries, in order:
  `PYTHON_KEYRING_BACKEND` env var (`load_env`), then `keyringrc.cfg`
  `[backend] default-keyring` (`load_config`), then the
  highest-`priority` viable backend among entry-point backends.
  tam-ring diagnostics (`printenv`, P01) should be able to say which
  backend a Python caller will pick and why — env override beats
  config beats auto-detect.
- **Viability is probed, not assumed.** consider (P05).
  `SecretService.Keyring.priority` (classproperty) imports
  `secretstorage >= 3.2`, opens a D-Bus connection and calls
  `check_service_availability`; failure raises `RuntimeError` and
  the backend drops out of contention. tam-ring conformance checks
  should probe the same way: a bus name existing is not the same as
  a usable, unlockable collection.
- **Unlock dismissal is a distinct error.** consider (P06).
  `get_preferred_collection()` unlocks the collection and, if it is
  still locked (user dismissed the prompt), raises `KeyringLocked`;
  `unlock(item)` does the same per item. tam-ring should keep
  "locked/dismissed" distinct from "no entry" and "no backend" —
  pizauth's transient/permanent split applied to storage.
- **A labelled, attributable item.** consider (P05).
  `SecretService.set_password` stores attributes
  `{service, username, application='Python keyring library'}` and
  label `Password for '<username>' on '<service>'`, with
  `replace=True`. tam-ring, if it ever provides Secret Service,
  should preserve the caller-supplied application attribute and a
  human label; it is what makes a collection browsable in Seahorse.
- **CLI parity with the library.** adopt (P01). The `keyring` command
  (`keyring set/get/delete system username`, prompting on stdin)
  mirrors the API. tam-ring already plans this shape (`printenv`,
  `access`); keep every library operation reachable from the CLI.

## Things to avoid

- **Python in the store path.** No Python in Tamlinux repositories
  (Plan 68). SecretStorage/jeepney are acceptable *clients* on
  Tamlinux, never implementation parts of tam-ring.
- **`keyringrc.cfg` `keyring-path` code loading.** `core.py`
  `_load_keyring_path` inserts a config-supplied directory at
  `sys.path[0]` so a config file can nominate arbitrary backend
  code. Convenient for power users; unacceptable as tam-ring
  config semantics — a config file must not become code execution.
- **Priority-number contests between backends.** Auto-detection by
  numeric priority makes the effective store depend on what happens
  to be installed. tam-ring must name its actual store in docs and
  diagnostics (research §Credential libraries), not inherit this.
- **Third-party backend sprawl.** Entry-point backends (file,
  keyring.alt, cloud stores) can silently relocate a secret. The
  library makes that easy; tam-ring's migration story must not.

## Where to look

- `keyring/core.py`: `_detect_backend`, `load_env`, `load_config`,
  `load_keyring`, `disable()` (writes null-backend config, refusing
  to overwrite).
- `keyring/backends/fail.py`: the priority-0 raising backend.
- `keyring/backends/SecretService.py`: `priority` probe,
  `get_preferred_collection`, `unlock`, `_query`, `appid`.
- `keyring/backend.py`: `KeyringBackend` ABC, `by_priority`.
- `pyproject.toml`: `license = "MIT"`, Linux deps
  (`SecretStorage>=3.2`, `jeepney>=0.4.2`).
- `README.rst`: backend matrix, CLI usage.
