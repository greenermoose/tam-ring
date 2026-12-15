# P03: Interactive authorization and PKCE (0.3.x)

- **Phase:** PH03
- **Status:** built through 0.3.5; waiting for Fred to try it (0.3.3 is a
  `tam-ring-polkit` unit fix from P07)
  (target versions 0.3.0–0.3.5)
- **Versions:** 0.3.0, 0.3.1, 0.3.2, 0.3.4, 0.3.5

## Goal

`tam-ring authorize <account>`: a browser login with PKCE and a checked
`state`, ending with the first tokens in the store.

## Versions

Each row below is its own version, landed in the order shown.

- **0.3.0 — PKCE and `state`:**
  - PKCE `S256`: a verifier from `/dev/urandom` (or `getrandom`), its
    challenge with `tam_sha256` and URL-safe base64 (`tam_b64`).
  - A 32-byte random `state`, compared in constant time on the callback
    (ideas/pizauth.md).
- **0.3.1 — one-shot listener:**
  - Bind 127.0.0.1 port 0 (or `http_listen`, for `ssh -L`) and keep that
    socket until the callback arrives, so no other program can take the
    port (ideas/oama.md). A deadline ends the wait; the socket closes
    after one request.
  - A plain callback page saying the window can be closed.
- **0.3.2 — authorization URL:**
  - The URL with `scopes`, `redirect_uri` and `login_hint` (left out
    with `--nohint`), printed for the user to open: on a text console
    it is copied to another device.
- **0.3.4 — code exchange:**
  - The code exchange through the P02 pieces (curl, the reader, the
    record, the store under the account lock), and `client_id_cmd` and
    `client_secret_cmd` run through `tam_exec` with a deadline: the
    exchange needs them, so they move here from P05 (2026-11-28).
- **0.3.5 — end-to-end checks:**
  - A full authorize against a fake provider and fake curl, including a
    rejected `state` mismatch and the listener deadline.

## Acceptance

- `0.3.0`: PKCE test vectors (RFC 7636 appendix B) pass under
  `make sanitize`; a `state` mismatch is rejected.
- `0.3.1`: the listener deadline ends the wait and unrelated requests
  (for example a favicon) are answered without ending the flow.
- `0.3.2`: the printed URL carries the configured fields, and omits
  `login_hint` with `--nohint`; `tests/test_authorize.c` and
  `tests/cli.sh` check both, plus the listener port and the callback
  outcomes.
- `0.3.4`: the exchanged tokens land in the store under the account
  lock, with `client_*_cmd` results wiped after use.
- `0.3.5`: a full authorize against a fake provider and fake curl passes
  under `make sanitize`.

## Dependencies

POSIX sockets; no new runtime programs.

## Risks

- A stalled browser: the listener deadline.
- A request that is not the callback (a browser's favicon request): answer
  it and keep waiting until the deadline.

## Open points

- None.
