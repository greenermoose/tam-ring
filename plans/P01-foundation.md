# P01: Foundation and configuration (0.1.x)

- **Phase:** PH01
- **Status:** done (0.1.x, shipped as 0.1.0, commit 914731e; Fred tried it
  2026-11-28)
- **Versions:** 0.1.0, 0.1.1, 0.1.2

## Goal

Build system, tests, the `tam-ring.ini` configuration model and
`tam-ring printenv`, so every later phase has a checked config to read.

## Versions

The three rows below describe slices of the single shipped version
`0.1.0`; only that version got a commit, a `VERSION` bump and Fred's try.

- **0.1.0 — build harness and CLI:**
  - `Makefile`: `all`, `test`, `sanitize` (ASan and UBSan), `install`,
    `uninstall`, `clean`; `PREFIX` defaults to `$HOME/.local`; C17 with
    `-Wall -Wextra -Wpedantic -Werror`; libtam 0.15.0 or later found
    through pkg-config and linked statically.
  - `tam-ring --version`, `--help`, `-c`/`--config FILE`, `printenv`.
    The startup guard (`tam_install_guard`) runs first, as in every
    Tamlinux command.
- **0.1.1 — strict configuration:**
  - Config at `$XDG_CONFIG_HOME/tamlinux/tam-ring/tam-ring.ini`
    (`tam_xdg_path`); state directory
    `$XDG_STATE_HOME/tamlinux/tam-ring/`. Neither is created.
  - The schema, read with `tam_ini` and checked strictly:

        [storage]
        backend = gpg | age | secret-tool     (checked, used from 0.2.0)

        [general]
        refresh_before_expiry = 90            (seconds; 90s, 2m, 1h)
        http_listen = 127.0.0.1:8765          (host:port)

        [account.<name>]                      (name: A-Z a-z 0-9 @ . _ + -)
        auth_uri = https://...                (required)
        token_uri = https://...               (required)
        client_id = ...  or  client_id_cmd = ...      (one required)
        client_secret = ...  or  client_secret_cmd = ...  (optional)
        scopes = scope1 scope2
        redirect_uri = http://127.0.0.1:8765/ (localhost or 127.0.0.1)
        login_hint = user@example.com
        refresh_before_expiry = 5m            (overrides [general])

    An unknown section or key, a key given twice, a value and its
    `_cmd` form together, an endpoint that is not `https://` or has a
    `#fragment` (ideas/pizauth.md), and a `client_secret` in a file that
    group or others can read are all errors that name what is wrong.
- **0.1.2 — `printenv` and secret hygiene:**
  - `printenv` prints the version, the config path (and whether it was
    found), the state directory and every setting. A `client_secret`
    prints as `(set, hidden)`. A missing config is not an error.
  - A `client_secret` is wiped with `explicit_bzero` when the config is
    freed: secrets are wiped from the first code that holds them.
  - `sandbox/tam-ring.ini`, an example to try and to copy.
  - `arch/principles.md`, `arch/data-structures.md`,
    `arch/dependencies.md`.

## Acceptance

- `0.1.0`: `make`, `make test` and `make sanitize` pass with no warnings;
  `tests/cli.sh` checks `--version` against `VERSION`.
- `0.1.1`: `tests/test_config.c` covers a valid config and each error
  class; `tests/cli.sh` checks that a readable secret config is refused.
- `0.1.2`: `tests/cli.sh` checks `printenv` with temporary XDG
  directories, that a secret never appears in the output, and that
  `readelf -d` lists only libc. Fred has run
  `build/tam-ring -c sandbox/tam-ring.ini printenv`.

## Dependencies

libtam 0.15.0 or later (static) and POSIX libc. No runtime programs yet.

## Risks

- Secrets leaking in diagnostics. `printenv` hides `client_secret`;
  error messages name keys, never values.
- A schema that later phases have to break. Unknown keys are errors now,
  so adding a key later is safe and nothing is silently ignored.

## Open points

- None.
