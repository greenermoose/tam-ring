# P06: Lifecycle hooks, dump/restore, and v1.0.0 hardening

- **Phase:** PH06
- **Status:** not started (target version 1.0.0)
- **Versions:** 1.0.0

## Goal

Operational completeness, scriptability, and security hardening for
1.0.0.

## Versions

- **1.0.0:**
  - Lifecycle hooks via `tam_exec`: `auth_notify_cmd` (on missing/revoked
    refresh token) and `token_event_cmd` (on acquisition/refresh).
  - `tam-ring dump` / `tam-ring restore` for composable backup pipelines.
  - `explicit_bzero` on token/secret buffers, full ASan/UBSan + mock-HTTP
    integration suite, security audit, and man page.

## Acceptance

- Full unit, mock-HTTP integration, and security checks pass; Fred
  accepts daily use.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Hook commands blocking token access; enforce strict deadlines on hooks.

## Open points

- None.
