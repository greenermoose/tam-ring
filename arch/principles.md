# Principles

The rules every tam-ring change follows. A change that breaks one
changes this file first.

## Run when called (CLI) vs session agents (Polkit)

`tam-ring` (the OAuth2/app-password CLI) is a command, not a service. A
mail tool runs `tam-ring access <account>`, gets a token on stdout and
`tam-ring` exits. Nothing stays in memory between calls. Where pizauth
needs a daemon to serialize refreshes, `tam-ring` uses a lock file
(`pizauth-evaluation.md`).

Interactive system authorization protocols that require a registered
session listener — such as PolicyKit (`tam-ring-polkit`) — live in
dedicated sibling binaries supervised by `systemd --user`
(`tam-pane-session.target`), keeping the `tam-ring` CLI path completely
free of daemon, D-Bus, and Wayland overhead.

## Lean C17 linking — zero GTK, zero GLib, zero GNOME

- `tam-ring` (CLI) links only `libc` dynamically and `libtam.a`
  statically; `make test` checks that. HTTPS goes through `curl` and
  encryption through `gpg` or `secret-tool`, each run as a child
  program.
- `tam-ring-polkit` (graphical PolicyKit agent) links only `libc`,
  `libm`, and `libdbus-1` dynamically, plus `libtam.a`,
  `libtam-dbus.a`, and `libatom.a` (`tam-atom`) statically; `make test`
  checks that. No GTK, GLib, GIO, Qt, or GNOME library is ever linked.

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
