# P05: Device code flow, secret commands, and keyring (0.5.x)

- **Phase:** PH05
- **Status:** not started (target versions 0.5.0–0.5.2)
- **Versions:** 0.5.0, 0.5.1, 0.5.2

## Goal

Log in from a text console or a machine with no browser, and keep app
credentials and tokens in external secret stores.

## Versions

Each row below is its own version, landed in the order shown.

- **0.5.0 — device authorization:**
  - RFC 8628 device authorization (`tam-ring authorize <account>
    --device`): print the code and URL, poll at the given interval,
    slow down on `slow_down`, stop at `expires_in`.
  - (`client_id_cmd` and `client_secret_cmd` moved to P03, which is
    the first to need them.)
- **0.5.1 — Secret Service backend:**
  - A Secret Service backend through `secret-tool`, record on stdin.
  - This reads from a store; it does not provide one. Providing one is
    not planned (`P10-password-store.md`).
- **0.5.2 — status output:**
  - `tam-ring show <account> [--json]`: expiry and state, tokens hidden,
    JSON with a format version field (`tam_str_cat_json`).

## Acceptance

- `0.5.0`: device polling (pending, `slow_down`, expired, denied) passes
  under `make sanitize`; `expires_in` is a hard stop.
- `0.5.1`: the secret commands and the keyring round trip pass where
  `secret-tool` is installed; the record stays on stdin.
- `0.5.2`: the JSON schema passes and tokens never appear in the output.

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
