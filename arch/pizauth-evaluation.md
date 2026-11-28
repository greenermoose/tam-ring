# pizauth evaluation

How pizauth works, read from its source (1.1.1, commit 37be603), and what
tam-ring takes from it. The verdicts are in `ideas/pizauth.md`.

## How it runs

`pizauth server` is a daemon. It holds every account's tokens in memory,
refreshes each one `refresh_before_expiry` (default 90 seconds) before it
expires, and answers `pizauth show <account>` over a Unix socket. One
process does every refresh, so concurrent mail tools never race on a
rotating refresh token. Tokens are lost at reboot unless the user ran
`pizauth dump` and later `restore`.

## How it handles errors

A failed refresh is transient when the network failed or the provider
answered 408, 429, 500, 502, 503 or 504 (`src/server/refresher.rs`); the
daemon retries after `refresh_retry`. Any other failure means the user
must log in again, and `auth_notify_cmd` is run to say so. Hook commands
have a 10 second deadline (`src/server/notifier.rs`,
`src/server/eventer.rs`).

## How it is configured

`pizauth.conf` has global settings and one `account` block each, with
`auth_uri`, `token_uri`, `client_id`, `client_secret`, `scopes`,
`redirect_uri`, `login_hint` and `auth_uri_fields`. The parser rejects a
repeated setting and an endpoint with a URI fragment (`src/config.rs`).

## The lock

tam-ring has no daemon, so the file system has to give what pizauth's
single process gives: one refresh at a time per account.

Each account has two files under `$XDG_STATE_HOME/tamlinux/tam-ring/`:

    <account>.lock    empty; only ever locked, never replaced
    <account>.state   the encrypted token record

A call that may refresh:

1. `tam_fs_lock("<account>.lock", timeout)`.
2. Decrypt `<account>.state`.
3. If the token has more than `refresh_before_expiry` left, print it,
   unlock, exit.
4. Otherwise refresh through curl, encrypt the new record (keeping the
   old refresh token when the provider sends none) and write it with
   `tam_fs_write_atomic`.
5. Unlock.

The lock must be a separate file. `tam_fs_write_atomic` writes a new file
and renames it over the old one, so a lock held on `<account>.state`
would stay on the replaced file, and a caller waiting for it would then
read a record that is no longer current.

## What tam-ring does differently

- No daemon; the lock above replaces the single process.
- Tokens encrypted on disk, so they survive a reboot.
- No retry loop: transient and permanent failures leave with different
  exit statuses, and the caller (mbsync, msmtp, tam-clif) retries on its
  own schedule.
- No `https_listen`; the callback is plain HTTP on 127.0.0.1.
