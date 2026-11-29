# P06: Lifecycle hooks, hardening, and v1.0.0 (0.6.x, 1.0.0)

- **Phase:** PH06
- **Status:** not started (target versions 0.6.0–0.6.2, 1.0.0)
- **Versions:** 0.6.0, 0.6.1, 0.6.2, 1.0.0

## Goal

Hooks, backup, and a security review, so tam-ring can be trusted for
daily use.

## Versions

Each row below is its own version, landed in the order shown.

- **0.6.0 — lifecycle hooks:**
  - Hooks through `tam_exec`, each with a 10 second deadline
    (ideas/pizauth.md): `auth_notify_cmd` when an account needs a new
    login, `token_event_cmd` when tokens are obtained, refreshed or
    removed. The account and URL go in `TAM_RING_ACCOUNT` and
    `TAM_RING_URL`, never on a shell command line built from them.
  - Hooks run after the token is printed, so a slow hook cannot stall
    access.
- **0.6.1 — wiping audit:**
  - An audit that every secret buffer is wiped (wiping itself starts in
    P01), with B1 and B2 fixed or recorded as bugs.
  - The full sanitizer and fake-provider suite runs over the audit.
- **0.6.2 — review and manual:**
  - Decide `revoke <account>` and `error_notify_cmd` (ideas/pizauth.md,
    "consider").
  - A security review recorded in `reviews/`, and a man page.
- **1.0.0 — backup and acceptance:**
  - `tam-ring dump` and `tam-ring restore` for backup pipelines; a
    failed restore reports an error.
  - Fred accepts daily use.

## Acceptance

- `0.6.0`: both hooks fire with their deadline, and the account and URL
  reach them through the environment, not a shell command line.
- `0.6.1`: the wiping audit finds no uncaught secret buffer and the full
  suite passes under `make sanitize`.
- `0.6.2`: the review's findings are fixed or recorded as bugs, and the
  man page covers every command.
- `1.0.0`: round trip through `dump` and `restore` works, a failed
  restore reports an error, and Fred accepts daily use.

## Dependencies

libtam (static) and POSIX libc; runtime programs as earlier phases.

## Risks

- A hook blocking token access: the deadline, and hooks run after the
  token is printed.

## Open points

- None.
