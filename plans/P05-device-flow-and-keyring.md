# P05: Device code flow, secret commands, and keyring

- **Phase:** PH05
- **Status:** not started (target version 0.5.0)
- **Versions:** 0.5.0

## Goal

Log in from a text console or a machine with no browser, and keep app
credentials and tokens in external secret stores.

## Versions

- **0.5.0:**
  - RFC 8628 device authorization (`tam-ring authorize <account>
    --device`): print the code and URL, poll at the given interval,
    slow down on `slow_down`, stop at `expires_in`.
  - `client_id_cmd` and `client_secret_cmd` run through `tam_exec`, so
    app credentials can stay out of `tam-ring.ini` (P01 already accepts
    and checks the keys).
  - A Secret Service backend through `secret-tool`, record on stdin.
  - `tam-ring show <account> [--json]`: expiry and state, tokens hidden,
    JSON with a format version field (`tam_str_cat_json`).

## Acceptance

- Device polling (pending, slow_down, expired, denied), the secret
  commands, the keyring round trip where `secret-tool` is installed,
  and the JSON schema pass under `make sanitize`.

## Dependencies

Optional runtime `secret-tool`. Update `arch/dependencies.md`.

## Risks

- A polling loop that never ends: `expires_in` is a hard stop.
- A secret command that hangs: a deadline, as for hooks in P06.

## Open points

- None.

## Decided

- 2026-11-28, Fred left the choice to Claude: the device flow stays in
  PH05, after the browser flow in PH03. Google's device flow does not
  grant Gmail scopes, so Gmail needs the browser flow, which works from
  a text console too by opening the URL on another machine over
  `ssh -L` and `http_listen`. Microsoft prefers the device flow (oama's
  README), and PH05 brings it.
