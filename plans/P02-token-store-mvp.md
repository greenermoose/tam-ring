# P02: Token store and HTTPS exchange MVP (0.2.x)

- **Phase:** PH02
- **Status:** in progress (0.2.x built on `dev` as 0.2.0 on 2026-11-28;
  waiting for Fred to try it)
- **Versions:** 0.2.0, 0.2.1, 0.2.2, 0.2.3

## Goal

Store each account's tokens encrypted on disk, safe against concurrent
callers, and exchange or refresh tokens over HTTPS through `curl`.

## Decided

- 2026-11-28, Fred: gpg is the default backend. It decrypts unattended
  through gpg-agent with the key still passphrase-protected, and needs
  no desktop keyring. `age` is left out: it has no agent, so it cannot
  decrypt unattended without an unprotected identity file. A config
  naming `backend = age` is refused with that reason. `secret-tool`
  stays for P05.

## Versions

The four rows below describe slices of the one version `0.2.0`, built on
2026-11-28 (commit 6abf187). Only `0.2.0` got a `VERSION` bump; Fred's try
of the build completes the phase.

- **0.2.0 — state directory and lock:**
  - `src/store.c`: per account, `<account>.lock` and `<account>.state`
    under `$XDG_STATE_HOME/tamlinux/tam-ring/` (made 0700, refused if
    group or others have access). Every read that may lead to a write
    holds `tam_fs_lock` on the lock file; the state file is replaced
    with `tam_fs_write_atomic` (0600). The lock is a separate file
    because the atomic write renames a new file over the state file
    (`arch/pizauth-evaluation.md`, "The lock").
- **0.2.1 — gpg through `tam_exec`:**
  - `src/crypt.c`: gpg through `tam_exec`, encrypting to
    `[storage] gpg_recipient`, with the record on stdin and stdout,
    never on the command line. The store reaches it through
    `struct ring_crypt`, so tests can use their own cipher.
- **0.2.2 — HTTPS client:**
  - `src/http.c`: a `curl` form post with the URL and every field on
    stdin (`--config -`), `--disable` first so `~/.curlrc` is not read,
    `--proto =https`, `--proto-redir =https`, `--max-time`, and the
    system trust store. Results are a response (with its HTTP status),
    a transport failure, or a local failure. `TAM_RING_CURL` names a
    fake curl for tests.
- **0.2.3 — token reader, record and hygiene:**
  - `src/json.c`: a strict reader for token responses (`access_token`,
    `refresh_token`, `expires_in`, `token_type`, `scope`, `error`,
    `error_description`, `interval`), checking the whole text as JSON
    with size and depth limits, refusing repeated members.
  - `src/record.c`: the stored record (`name=value` lines with a
    version) and the merge rule: a response without `refresh_token`
    keeps the old one; only Bearer tokens are accepted.
  - Token and secret buffers wiped with `explicit_bzero`, including the
    output buffers `tam_exec` returns (B2 covers what libtam leaves).
  - `printenv` shows `gpg_recipient` and whether each account has a
    stored record.

## Acceptance

- `0.2.0`: `test_store` covers directory checks, a round trip, file
  modes, a lock timeout, and five processes updating one record under
  the lock with no update lost.
- `0.2.1`: `test_gpg` runs a real gpg round trip with a throwaway key in
  a temporary `GNUPGHOME`.
- `0.2.2`: `test_http` uses fake curl to check that the command line
  holds no secret, the stdin config is quoted correctly, and statuses
  and transport failures are reported.
- `0.2.3`: `test_json` and `test_record` cover good, error, malformed
  and oversized input.
- All of the above pass under `make test` and `make sanitize`; Fred has
  run `make test`.

## Dependencies

Runtime: `curl` and `gpg`. See `arch/dependencies.md`.

## Risks

- Refresh-token races between mbsync and msmtp: the lock file above.
- A crash between refresh and write losing a rotated refresh token: the
  new record is written before the lock is released, and a response
  without a new refresh token keeps the old one.
- gpg asking for a passphrase when nobody is there: the call has a
  60 second deadline, then fails with gpg's message. With gpg-agent
  holding the passphrase, `access` from mbsync does not prompt.
- Copies of secrets in freed memory left by libtam (B1, B2).

## Open points

- None.
