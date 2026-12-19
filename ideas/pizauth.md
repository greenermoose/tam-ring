# Ideas from pizauth

Checked against the source: pizauth 1.1.1, commit 37be603 (2026-10-22),
read 2026-11-28; re-verified 2026-12-19 at the same commit (clone HEAD
unchanged; cited constants and files spot-checked). Earlier starter
notes were replaced by this file.

## What it is

- **Project:** pizauth, by Laurence Tratt
  (<https://github.com/ltratt/pizauth>).
- **Language and license:** Rust, Apache-2.0 or MIT.
- **Scope:** a resident daemon (`pizauth server`) that holds OAuth2
  tokens in memory and refreshes them on a schedule, plus a client
  (`show`, `refresh`, `revoke`, `info`, `status`, `dump`, `restore`,
  `reload`, `shutdown`) that talks to it over a socket.

## Ideas worth taking

- **`refresh_before_expiry`, default 90 seconds.** adopt (P01, P04).
  `REFRESH_BEFORE_EXPIRY_DEFAULT` in `src/config.rs`; global with a
  per-account override.
- **`http_listen` for a fixed callback address.** adopt (P01 validates,
  P03 uses). It makes `ssh -L` authorization predictable.
- **Per-account `scopes`, `login_hint` and `redirect_uri`.** adopt (P01
  config, P03 use).
- **`auth_uri_fields`: extra query fields for the authorization URL.**
  adopt (P04), carried by the presets (for example Google's
  `access_type=offline`). pizauth refuses keys that would clash with the
  ones it sets itself; tam-ring does the same.
- **No URI fragments in endpoints.** adopt (P01). `src/config.rs` rejects
  `#...`, which the OAuth standard forbids.
- **32-byte `state`.** adopt (P03). `STATE_LEN = 32` in
  `src/server/mod.rs`, raised in 1.1.0 to make guessing harder.
- **Each setting given once.** adopt (P01). pizauth's parser errors on a
  repeated key ("Mustn't specify ... more than once").
- **Transient versus permanent errors.** adopt (P04). pizauth retries on
  network failure and HTTP 408, 429, 500, 502, 503 and 504
  (`src/server/refresher.rs`) and asks for a new login otherwise.
  tam-ring has no retry loop, so it reports the two with different exit
  statuses and leaves retrying to the caller.
- **`auth_notify_cmd` and `token_event_cmd` with a 10 second deadline.**
  adopt (P06). `AUTH_NOTIFY_CMD_TIMEOUT` and `TOKEN_EVENT_CMD_TIMEOUT`
  in `src/server/notifier.rs` and `src/server/eventer.rs`.
- **`dump` and `restore`, and `info -j` with a version field.** adopt
  (P05 for `show --json`, P06 for dump and restore). pizauth 1.1.0 made a
  failed restore report an error; tam-ring does too.
- **`revoke <account>`: forget an account's tokens.** consider (P06).
  Cheap for tam-ring (remove the state file under the lock).
- **`error_notify_cmd`.** consider (P06). For tam-ring the exit status
  and stderr may be enough; decide when hooks are built.
- **Verify HTTPS with the system trust store.** adopt (P02). pizauth 1.1.1
  switched to it; curl does it by default, so tam-ring must not pass
  options that weaken it.

## Things to avoid

- **A resident daemon.** Supervision, a socket and a process that runs
  all day for a few mail checks. tam-ring takes a lock file instead.
- **Daemon-only settings:** `refresh_at_least`, `refresh_retry`,
  `auth_notify_interval`, `startup_cmd`, `reload` and `shutdown` exist
  to schedule work in a long-running process. Rejected for tam-ring.
- **`https_listen` with a self-signed certificate.** It needs TLS inside
  the program. Rejected; the loopback callback stays plain HTTP on
  127.0.0.1, as the OAuth native-app guidance allows.
- **Tokens kept only in memory.** They vanish at reboot unless the user
  runs `dump`. tam-ring stores them encrypted on disk.
- **The Rust toolchain and its crate tree.**

## Where to look

- `src/config.rs`: settings, defaults, validation (fragments, repeats).
- `src/server/refresher.rs`: refresh and error classification.
- `src/server/request_token.rs`, `src/server/http_server.rs`: PKCE,
  `state`, the callback.
- `src/server/notifier.rs`, `src/server/eventer.rs`: hooks and deadlines.
- `pizauth.conf.5`, `pizauth.1`, `CHANGES.md`: the documented interface.
