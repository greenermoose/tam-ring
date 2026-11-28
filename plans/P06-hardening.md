# P06: Lifecycle hooks, dump/restore, and v1.0.0 hardening

- **Phase:** PH06
- **Status:** not started (target version 1.0.0)
- **Versions:** 1.0.0

## Goal

Hooks, backup, and a security review, so tam-ring can be trusted for
daily use.

## Versions

- **1.0.0:**
  - Hooks through `tam_exec`, each with a 10 second deadline
    (ideas/pizauth.md): `auth_notify_cmd` when an account needs a new
    login, `token_event_cmd` when tokens are obtained, refreshed or
    removed. The account and URL go in `TAM_RING_ACCOUNT` and
    `TAM_RING_URL`, never on a shell command line built from them.
  - `tam-ring dump` and `tam-ring restore` for backup pipelines; a
    failed restore reports an error.
  - Decide `revoke <account>` and `error_notify_cmd` (ideas/pizauth.md,
    "consider").
  - An audit that every secret buffer is wiped (wiping itself starts in
    P01), full sanitizer and fake-provider suite, a security review
    recorded in `reviews/`, and a man page.

## Acceptance

- The full suite passes under `make sanitize`, the review's findings are
  fixed or recorded as bugs, and Fred accepts daily use.

## Dependencies

libtam (static) and POSIX libc; runtime programs as earlier phases.

## Risks

- A hook blocking token access: the deadline, and hooks run after the
  token is printed.

## Open points

- None.
