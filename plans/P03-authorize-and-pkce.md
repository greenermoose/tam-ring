# P03: Interactive authorization and PKCE

- **Phase:** PH03
- **Status:** not started (target version 0.3.0)
- **Versions:** 0.3.0

## Goal

`tam-ring authorize <account>`: a browser login with PKCE and a checked
`state`, ending with the first tokens in the store.

## Versions

- **0.3.0:**
  - PKCE `S256`: a verifier from `/dev/urandom` (or `getrandom`), its
    challenge with `tam_sha256` and URL-safe base64 (`tam_b64`).
  - A 32-byte random `state`, compared in constant time on the callback
    (ideas/pizauth.md).
  - A one-shot loopback listener: bind 127.0.0.1 port 0 (or
    `http_listen`, for `ssh -L`) and keep that socket until the callback
    arrives, so no other program can take the port (ideas/oama.md). A
    deadline ends the wait; the socket closes after one request.
  - The authorization URL with `scopes`, `redirect_uri` and
    `login_hint` (left out with `--nohint`), printed for the user to
    open: on a text console it is copied to another device.
  - A plain callback page saying the window can be closed.
  - The code exchange through the P02 pieces (curl, the reader, the
    record, the store under the account lock), and `client_id_cmd` and
    `client_secret_cmd` run through `tam_exec` with a deadline: the
    exchange needs them, so they move here from P05 (2026-11-28).

## Acceptance

- PKCE test vectors (RFC 7636 appendix B), a `state` mismatch rejected,
  the listener deadline, and a full authorize against a fake provider
  and fake curl pass under `make sanitize`.

## Dependencies

POSIX sockets; no new runtime programs.

## Risks

- A stalled browser: the listener deadline.
- A request that is not the callback (a browser's favicon request): answer
  it and keep waiting until the deadline.

## Open points

- None.
