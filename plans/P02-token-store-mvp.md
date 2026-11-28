# P02: Token store and HTTPS exchange MVP

- **Phase:** PH02
- **Status:** not started (target version 0.2.0)
- **Versions:** 0.2.0

## Goal

Safely persist encrypted token records and exchange/refresh tokens over
HTTPS via `curl`.

## Versions

- **0.2.0:**
  - Encrypted state store under `$XDG_STATE_HOME/tamlinux/tam-ring/`
    with `tam_fs_lock` concurrency protection, `0600` atomic updates via
    `tam_fs_write_atomic`, and pluggable encryption (`age`/`gpg` via
    `tam_exec`).
  - `tam_exec` wrapper around `curl` (strict timeouts, TLS verification,
    secrets via stdin/`--config -`, never argv).
  - Minimal strict JSON token-response parser in C17.

## Acceptance

- Lock contention, encrypted round-trip, and mock-HTTP token parsing
  tests pass under ASan/UBSan.

## Dependencies

`libtam` (static); external `curl` and `age`/`gpg` via `tam_exec`.

## Risks

- Concurrent `mbsync`/`msmtp` refresh-token races; guard every token
  rotation with `tam_fs_lock`.

## Open points

- None.
