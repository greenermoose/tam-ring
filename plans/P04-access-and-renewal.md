# P04: Transparent access, renewal, provider presets, and app passwords (0.4.x)

- **Phase:** PH04
- **Status:** in progress. 0.4.0, 0.4.6 and 0.4.7 built; none has been tried
  with a real account.
- **Versions:** 0.4.0, 0.4.6 and 0.4.7. Maintenance used 0.4.1–0.4.5. Future versions are
  unassigned.

## Goal

Make `tam-ring access <account>` reliable for daily mail sync, for
OAuth2 accounts and app-password accounts alike.

## Versions

Each row below is its own version, landed in the order shown.

- **0.4.0 — access, renew and error classes:**
  - `tam-ring access <account>`: under the account lock, refresh when
    less than `refresh_before_expiry` (default 90 seconds) is left,
    keep the old refresh token when the provider sends none, and print
    the access token.
  - `tam-ring renew <account>`: refresh now.
  - Errors in two classes with different exit statuses: transient
    (network failure, HTTP 408, 429, 500, 502, 503, 504) and needs a new
    login (`invalid_grant` and other refusals). Callers retry the first
    and tell the user about the second (ideas/pizauth.md).
- **0.4.6 — password accounts (decided 2026-11-29, built 2026-12-26):**
  - `kind = oauth2 | password` in `[account.<name>]`, default `oauth2`,
    so existing files keep working. A password account refuses every
    OAuth2 key (`auth_uri`, `token_uri`, `client_*`, `scopes`,
    `redirect_uri`, `login_hint`, `provider`) and
    `refresh_before_expiry`.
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
- **0.4.7 — Gmail and Yahoo presets (built 2026-12-26):**
  - `provider = google` fills in `auth_uri`, `token_uri` and, unless the
    account gives its own, `scopes`. The default kind is `oauth2`;
    `kind = password` is for a Google app password.
  - `provider = yahoo` makes a password account. `kind = oauth2` is
    refused, because Yahoo offers its mail scopes only to approved apps.
  - A preset account may not set `auth_uri` or `token_uri`, so a mistake
    cannot send a secret to another host.
  - `auth_uri_fields` was planned here and is not needed: Google always
    gives desktop apps a refresh token, so `access_type=offline` is not
    sent.
  - This changes 0.4.6: a password account may now name a `provider`.
  - The values and the pages they came from are in `src/config.c` and
    `README`.
- **Microsoft preset (no version yet):**
  - `provider = microsoft`, with `tenant`. Decide then whether it needs
    `auth_uri_fields`; it may not set a field tam-ring sets itself.
- **daily use:**
  - Fred uses `access` from `mbsync` or `msmtp` for one account; the lock
    wait ends before the mail tool's own wait, so a slow refresh cannot
    stall a sync.

## Acceptance

- `0.4.0`: expiry, early refresh, kept refresh token and both error
  classes pass against fake curl under `make sanitize`.
- password accounts store, replace and print; a missing
  password and OAuth2 keys are refused; no password appears in `argv`,
  stderr or `printenv` output — under `make sanitize` with a throwaway
  gpg key.
- each preset fills the expected fields, in any line order, and refuses
  what it does not allow.
- Fred uses `access` from `mbsync` or `msmtp` for one account.

## Dependencies

Runtime `curl`, as P02.

## Risks

- A rotated refresh token lost on a crash: written before unlocking.
- A long refresh holding the lock while another caller waits: the lock
  wait has a deadline shorter than the mail tool's own.

## Open points

- Whether to log refreshes with `syslog(3)` as oama does
  (ideas/oama.md, "consider").
