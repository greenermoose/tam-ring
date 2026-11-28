# P04: Transparent access, renewal, and provider presets

- **Phase:** PH04
- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0

## Goal

Make `tam-ring access <account>` rock-solid for daily mail sync.

## Versions

- **0.4.0:**
  - `tam-ring access <account>`: acquires `tam_fs_lock`, checks
    `expires_at` against `refresh_before_expiry` (default 90s), refreshes
    if needed (preserving rotated refresh tokens), and prints the access
    token.
  - `tam-ring renew <account>` to force immediate refresh.
  - Built-in endpoint presets for `google`, `microsoft` (with `tenant`),
    and `custom` OIDC endpoints.

## Acceptance

- Token expiry, proactive refresh, rotated-token preservation, and
  provider preset tests pass against a mock token server.

## Dependencies

`libtam` (static); external `curl` via `tam_exec`.

## Risks

- Losing a newly rotated refresh token on crash; write atomically before
  releasing lock.

## Open points

- None.
