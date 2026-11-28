# P01: Foundation and configuration

- **Phase:** PH01
- **Status:** not started (target version 0.1.0)
- **Versions:** 0.1.0

## Goal

Establish the build system, sanitizer harness, and INI configuration model
for `tam-ring`.

## Versions

- **0.1.0:**
  - `Makefile` with strict C17 flags (`-std=c17 -Wall -Wextra -Werror`)
    and `make test` under ASan/UBSan.
  - `tam-ring.ini` parser using `tam_ini` and `tam_xdg_path` (`[storage]`
    backend selection and `[account.<name>]` sections).
  - `tam-ring printenv` to inspect resolved paths and parsed accounts
    while redacting secrets.

## Acceptance

- `make` and `make test` pass cleanly under ASan/UBSan; `printenv`
  redacts secrets; `readelf -d` lists libc only.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Accidental secret leakage in diagnostics; redact all secret fields by
  default.

## Open points

- None.
