# Principles

The rules every tam-ring change follows. A change that breaks one
changes this file first.

## Run when called, then exit

tam-ring is a command, not a service. A mail tool runs
`tam-ring access <account>`, gets a token on stdout and tam-ring exits.
Nothing stays in memory between calls. Where pizauth needs a daemon to
serialize refreshes, tam-ring uses a lock file
(`pizauth-evaluation.md`).

## C17 and libtam, nothing else linked

The binary links libc dynamically and libtam statically; `make test`
checks that. HTTPS goes through `curl` and encryption through `gpg`,
`age` or `secret-tool`, each run as a child program. No TLS, crypto,
D-Bus or JSON library is linked.

## Secrets never on a command line

A token, refresh token or client secret is passed to a child on stdin
(curl's `--config -`, gpg's input), never in argv or the environment,
where other users and `ps` can see it.

## Secrets never printed, never left behind

- Output and error messages name keys, never values. `printenv` shows a
  `client_secret` as `(set, hidden)`.
- Memory that held a secret is wiped with `explicit_bzero` before it is
  freed (`src/secret.c`), from the first code that holds one.
- A config file holding a `client_secret` must be closed to group and
  others, or tam-ring refuses it.

## Strict input

The config is checked fully: an unknown section or key, a repeated key,
an empty value, a control character, an endpoint that is not `https://`
or that has a fragment are errors that name the line and the key.
Nothing is silently ignored, so a typo cannot turn a setting off.

## No surprise writes

tam-ring writes only what a command is for. `printenv` creates nothing;
there is no starter config written on first run. State files are made
0600 in a 0700 directory, and replaced atomically.

## Plain output for consoles and scripts

Output is plain text that reads on a Linux console. Where a program will
read it, a `--json` form with a version field is added (P05).
