# Ideas from git-credential-oauth

Checked against the source: hickford/git-credential-oauth `main`
branch, commit 3c9f66b (2026-10-22), read 2026-12-19. Licence
resolved: Apache-2.0, per the licence header of `main.go`
(Copyright 2022 Google LLC, Apache-2.0) and the repository licence
record; a raw `LICENSE` fetch on `main` returned 404 in this pass,
so the finding rests on the source header plus the repo record.

## What it is

- **Project:** git-credential-oauth, by M Hickford
  (<https://github.com/hickford/git-credential-oauth>).
- **Language and license:** Go, Apache-2.0.
- **Scope:** a Git credential helper (`get`/`store`/`erase` on
  stdin/stdout) that authenticates to GitHub, GitLab, Bitbucket,
  Gerrit and others via browser OAuth, with device flow where the
  host supports it. It obtains an OAuth access token, stores it
  through a paired storage helper, and hands git a username/token
  pair. Single-purpose, small, and packaged by several distros
  (Arch 0.18.0 per the CSV).
- **Status:** active; last commit 2026-10-22 at read time.

## Ideas worth taking

- **Speak the credential-helper protocol; invent nothing git-shaped.**
  adopt (P05). Git asks, the helper answers `username=`/`password=`
  lines; git then uses the token over HTTPS. tam-ring serving git
  this way costs one small helper and gets every git transport
  feature for free, instead of tam-ring-specific git code.
- **Storage delegated, deliberately.** adopt (P02, P05). The
  helper pairs with a storage backend (the README's setup uses
  git's own credential store / pass-style helpers) and keeps its
  own on-disk state minimal. tam-ring is itself a store, so the
  lesson runs the other way: the OAuth half and the storage half
  should be separable, with the protocol between them.
- **Host table as data: client, endpoints, scopes, device-flow
  support per host.** adopt (P04, P05). `configByHost` in
  `main.go` lists each host's client ID, endpoint and scopes;
  the README feature matrix records which hosts support device
  flow and which do not (Bitbucket: no; Gitea/Forgejo: not yet,
  with upstream issue links). That matrix-as-documentation is
  exactly the honesty tam-ring's presets (P04) need.
- **Public-client secret handled as public.** adopt (P03). The
  GitHub entry embeds a client "secret" with a comment quoting
  RFC 6749: native-app credentials can be extracted, so they are
  not confidential. tam-ring's client registration answer (Fred's
  open question) should start from that honesty, not from
  pretending an embedded secret protects anything.
- **Device flow where the host allows, browser otherwise.**
  adopt (P05). The README's per-host table says which is which;
  the helper chooses per host, not per user guesswork.

## Things to avoid

- **Storing tokens through git-credential-store (plaintext).**
  The motivating README section rails against plaintext advice
  on StackOverflow, yet the easiest documented setup path still
  lands tokens in a plaintext file via git's store helper.
  tam-ring must not reproduce that bottom rung silently; if a
  plaintext rung exists at all, it is labelled and loud.
- **One static binary pattern per host forever.** The host table
  is compiled in, which is fine at this scale, but tam-ring's
  presets are config (P01/P04) so new hosts are a user edit, not
  a release.
- **QR codes in the terminal as a primary path.** Present in the
  dependencies (`rsc.io/qr`) for device codes; harmless, but
  tam-ring's device flow (P05) should print the code and URL
  plainly first.

## Where to look

- `main.go`: `configByHost`, the public-client comment, the
  get/store/erase protocol handling, loopback listener, QR use.
- `README.md`: motivation table (OAuth vs PAT vs SSH), per-host
  feature matrix with upstream issue links, storage setup.
- `go.mod`: the dependency list (golang.org/x/oauth2, qr) —
  the whole OAuth surface is small.
