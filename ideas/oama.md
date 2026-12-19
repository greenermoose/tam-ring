# Ideas from oama

Checked against the source: oama 0.22.0, commit e419ef1 (2025-08-29),
read 2026-11-28; re-verified 2026-12-19 at the same commit (clone HEAD
unchanged; cited files and functions spot-checked). Earlier starter
notes were replaced by this file.

## What it is

- **Project:** oama, "OAuth credential MAnager", by Peter Dobsan
  (<https://github.com/pdobsan/oama>).
- **Language and license:** Haskell, BSD-3-Clause.
- **Scope:** an on-demand command (`authorize`, `access`, `renew`, `show`,
  `printenv`) that mail tools call from `PassCmd` or `passwordeval`. It
  stores each account's tokens in a GnuPG-encrypted file or a Secret
  Service keyring, and refreshes the access token when it is used.

## Ideas worth taking

- **No daemon; run when called.** adopt (P01-P04). Each call reads the
  config, decrypts, refreshes if needed, writes back and exits. This is
  tam-ring's model.
- **PKCE with `S256` and a random `state`.** adopt (P03). Both are in
  `lib/OAMa/PKCE.hs` and `lib/OAMa/Authorization.hs`.
- **Random free loopback port by default.** adopt (P03).
  `getRandomFreePort` binds 127.0.0.1 port 0, reads the port and closes
  the socket before the listener reopens it. tam-ring keeps the socket
  open instead, so nothing can take the port in between.
- **`login_hint` from the account, with `--nohint` to leave it out.**
  adopt (P03). oama sends the email address so the provider preselects
  the account.
- **Secrets to gpg on stdin.** adopt (P02). oama pipes the record into
  `gpg --encrypt --recipient <key>` and reads `gpg --decrypt` output;
  nothing secret is on the command line.
- **`client_id_cmd` and `client_secret_cmd`.** adopt (P05). They keep
  app credentials in a password manager. When both a value and its
  `_cmd` are set oama silently prefers the command; tam-ring refuses the
  config instead (P01), so there is no hidden precedence.
- **Device code flow (RFC 8628), `authorize --device`.** adopt (P05).
  It is the path for a text console with no local browser.
- **`google` and `microsoft` presets (with `tenant`).** adopt (P04).
- **Remote use over `ssh -L` with a fixed `redirect_uri` port.** adopt
  (P03), as `http_listen`, the same idea pizauth names.
- **Log each token event to syslog.** consider (P04). oama logs through
  `syslog(3)` (`lib/OAMa/Logging.hs`), so `journalctl` shows refreshes
  next to msmtp and fdm. libc's `syslog` adds no dependency.

## Things to avoid

- **No lock around refresh.** oama writes every new record to the fixed
  name `<email>.oama.tmp` and renames it over `<email>.oama`
  (`lib/Crypto/Manager.hs`, `encryptFile`). Two callers refreshing at once
  (mbsync and msmtp) write the same temporary file, and a rotated refresh
  token can be lost. tam-ring takes a lock first (P02, P04).
- **A fixed 300 second margin.** The refresh lead time is hard-coded
  (`expires_in - 300` in `lib/OAMa/Authorization.hs`). tam-ring makes it
  `refresh_before_expiry` (P01, P04).
- **Writing a starter config on first run.** oama creates `config.yaml`
  when it finds none. tam-ring never writes a file the user did not ask
  for; `printenv` says where the config is expected, and
  `sandbox/tam-ring.ini` is an example to copy.
- **The Haskell toolchain, YAML, and optional libsecret and gpgme
  bindings.** tam-ring is C17 with libtam and calls `gpg` and
  `secret-tool` as programs.

## Where to look

- `lib/OAMa/Authorization.hs`: authorize, access, renew, the callback
  listener, token expiry.
- `lib/OAMa/PKCE.hs`: verifier and challenge.
- `lib/Crypto/Manager.hs`: gpg and Secret Service storage.
- `lib/OAMa/Environment.hs`: config fields and built-in services.
- `README.md`: provider setup, remote use, logging.
