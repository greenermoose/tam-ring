# oama evaluation

How oama works, read from its source (0.22.0, commit e419ef1), and what
tam-ring takes from it. The verdicts are in `ideas/oama.md`.

## How one call runs

`oama access <email>` reads `config.yaml`, decrypts the account record,
and if the access token has less than 300 seconds left it posts the
refresh token to the provider's token endpoint. It writes the new record
back and prints the access token. Nothing stays running.

The record is a small JSON object (`access_token`, `refresh_token`,
`expires_in`, the computed expiry time, and so on). With the GPG backend
it lives in `$XDG_STATE_HOME/oama/<email>.oama`; with the keyring
backend it is stored through `secret-tool`.

## How it writes the record

`encryptFile` (`lib/Crypto/Manager.hs`) pipes the JSON into
`gpg --encrypt --recipient <key> -o <file>.tmp` and renames the
temporary file over the record. There is no lock and the temporary name
is fixed, so two callers refreshing at once write the same `.tmp` file.
With providers that rotate refresh tokens, one caller can store a token
the provider has already replaced.

tam-ring keeps the same shape (decrypt, check, refresh, encrypt, rename)
and adds a lock file around it. See `pizauth-evaluation.md`, "The lock".

## How it authorizes

- PKCE `S256` verifier and challenge (`lib/OAMa/PKCE.hs`) and a random
  `state` checked on the callback.
- A loopback listener on 127.0.0.1. `getRandomFreePort` binds port 0,
  reads the port, then closes the socket and reopens it later; another
  program could take the port in between. tam-ring binds once and keeps
  the socket.
- With `redirect_uri: http://localhost:<port>` the port is fixed, for
  `ssh -L` from another machine.
- `login_hint` is the email address unless `--nohint`.
- `--device` runs the RFC 8628 device flow instead.

## What tam-ring does differently

- C17 and libtam, no runtime; an INI file read by `tam_ini` instead of
  YAML.
- `gpg`, `age` and `secret-tool` run as child programs with secrets on
  stdin, never on the command line, as oama already does for gpg.
- Configurable `refresh_before_expiry` (default 90 seconds) instead of
  the fixed 300.
- A strict config: a value and its `_cmd` form together are an error,
  where oama silently prefers the command.
- No starter config written on first run.
