# P04: Transparent access, renewal, and provider presets

- **Phase:** PH04
- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0

## Goal

Make `tam-ring access <account>` reliable for daily mail sync.

## Versions

- **0.4.0:**
  - `tam-ring access <account>`: under the account lock, refresh when
    less than `refresh_before_expiry` (default 90 seconds) is left,
    keep the old refresh token when the provider sends none, and print
    the access token.
  - `tam-ring renew <account>`: refresh now.
  - Errors in two classes with different exit statuses: transient
    (network failure, HTTP 408, 429, 500, 502, 503, 504) and needs a new
    login (`invalid_grant` and other refusals). Callers retry the first
    and tell the user about the second (ideas/pizauth.md).
  - `provider = google | microsoft` presets filling `auth_uri`,
    `token_uri`, default `scopes` and `auth_uri_fields` (for example
    Google's `access_type=offline`), with `tenant` for Microsoft.
    `auth_uri_fields` may not set a field tam-ring sets itself.

## Acceptance

- Expiry, early refresh, kept refresh token, both error classes and the
  presets pass against fake curl under `make sanitize`.
- Fred uses `access` from mbsync or msmtp for one account.

## Dependencies

Runtime `curl`, as P02.

## Risks

- A rotated refresh token lost on a crash: written before unlocking.
- A long refresh holding the lock while another caller waits: the lock
  wait has a deadline shorter than the mail tool's own.

## Open points

- Whether to log refreshes with `syslog(3)` as oama does
  (ideas/oama.md, "consider").
- Whether tam-ring also stores app passwords (for Fred to decide). Yahoo,
  Zoho, Fastmail, iCloud and most providers other than Google and
  Microsoft sign IMAP and SMTP in with an app password, not OAuth2. A
  `kind = password` account would keep the password gpg-encrypted in the
  same store, and `tam-ring access <account>` would print it, so
  `mbsync` and `msmtp` use one credential command for every account
  (tam-clif `arch/accounts-and-sync.md`). Without it, those accounts use
  a separate password command such as `gpg --decrypt`.
