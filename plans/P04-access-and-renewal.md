# P04: Transparent access, renewal, provider presets, and app passwords

- **Phase:** PH04
- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0, 0.4.1

## Goal

Make `tam-ring access <account>` reliable for daily mail sync, for
OAuth2 accounts and app-password accounts alike.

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
- **0.4.1 (password accounts, decided 2026-11-29):**
  - `kind = oauth2 | password` in `[account.<name>]`, default `oauth2`,
    so existing files keep working. A password account refuses every
    OAuth2 key (`auth_uri`, `token_uri`, `client_*`, `scopes`,
    `redirect_uri`, `login_hint`, `provider`).
  - `tam-ring password <account>` reads the app password from the
    terminal with echo off (or from stdin when it is not a terminal),
    asks twice on a terminal, and writes it gpg-encrypted to
    `<account>.state` under the account lock, as P02's store does for
    tokens. Never from `argv` or the environment.
  - `tam-ring access <account>` prints the stored password and exits 0;
    with none stored it exits with the needs-a-new-login status, so
    callers tell the user to run `tam-ring password <account>`.
  - `renew` and `authorize` on a password account are usage errors.
    `printenv` (and later `show`) say whether a password is stored,
    never what it is.
  - The password is wiped from memory like a token (`ring_wipe`).

## Acceptance

- Expiry, early refresh, kept refresh token, both error classes and the
  presets pass against fake curl under `make sanitize`.
- Password accounts: store, replace, access, missing password, OAuth2
  keys refused, and no password in `argv`, stderr or `printenv` output,
  under `make sanitize` with a throwaway gpg key.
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
- Whether 0.4.1 should come before PH03, since password accounts need
  no browser login and would make Yahoo and Zoho work sooner.
