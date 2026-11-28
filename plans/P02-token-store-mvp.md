# P02: Token store and HTTPS exchange MVP

- **Phase:** PH02
- **Status:** not started (target version 0.2.0)
- **Versions:** 0.2.0

## Goal

Store each account's tokens encrypted on disk, safe against concurrent
callers, and exchange or refresh tokens over HTTPS through `curl`.

## Versions

- **0.2.0:**
  - Per account, `<account>.lock` and `<account>.state` under
    `$XDG_STATE_HOME/tamlinux/tam-ring/` (made 0700). Every read that may
    lead to a write holds `tam_fs_lock` on the lock file; the state file
    is replaced with `tam_fs_write_atomic` (0600). The lock is a separate
    file because the atomic write renames a new file over the state file
    (`arch/pizauth-evaluation.md`, "The lock").
  - Encryption through `gpg` (recipient from `[storage]`) or `age`
    (recipient and identity file) run by `tam_exec`, with the record on
    stdin and stdout, never on the command line.
  - A `curl` wrapper: request body and secrets through `--config -` on
    stdin, `--proto =https`, `--max-time`, the system trust store, no
    option that weakens verification. The curl program can be replaced
    by setting `TAM_RING_CURL`, so tests run a fake curl that returns
    canned token responses.
  - A strict, small JSON reader for token responses (`access_token`,
    `refresh_token`, `expires_in`, `token_type`, `scope`, `error`,
    `error_description`).
  - Token and secret buffers wiped with `explicit_bzero`.

## Acceptance

- Lock contention (two processes, one refresh), an encrypted round trip
  with each backend that is installed, and token-response parsing
  (good, error, malformed, oversized) pass under `make sanitize`.

## Dependencies

Runtime: `curl`, and `gpg` or `age`. Update `arch/dependencies.md`.

## Risks

- Refresh-token races between mbsync and msmtp: the lock file above.
- A crash between refresh and write losing a rotated refresh token: the
  new record is written before the lock is released, and a response
  without a new refresh token keeps the old one.
- A backend that cannot decrypt unattended. `age` has no agent, so an
  `access` call from mbsync can only decrypt with an unprotected
  identity file. `gpg` decrypts through gpg-agent once unlocked.
  `secret-tool` (P05) needs an unlocked keyring.

## Open points

- Which backend is the default, and whether `age` is offered at all
  given the risk above. Fred decides. Recommended (2026-11-28): `gpg` as
  the default, because it decrypts unattended through gpg-agent with the
  key still passphrase-protected and needs no desktop keyring
  (`secret-tool` follows in P05 as an option); keep `age` out of 0.2.0
  and revisit it later.
