# Ideas from docker-credential-osxkeychain

Checked against the source: docker-credential-helpers master,
commit 6fdeb3b (pushed 2026-12-14), read 2026-12-19. Examined as
part of that repository; there is no separate repo or release
line for this helper alone in what was fetched.

## What it is

- **Project:** `docker-credential-osxkeychain`, one of the
  helpers in Docker's `docker-credential-helpers` suite,
  <https://github.com/docker/docker-credential-helpers>.
- **Language and license:** Go with cgo (Security/CoreFoundation
  frameworks). `LICENSE` fetched and verified: MIT
  (Copyright 2016 David Calavera). Resolves the CSV's "MIT".
- **Scope:** a `docker-credential-*` helper binary backed by the
  macOS Keychain. Docker calls `docker-credential-osxkeychain
  get|store|erase|list` over stdin/stdout (JSON on stdin for
  store, server URL on stdin for get, JSON credentials out).
  macOS only.
- **Status:** active (repository pushed 2026-12-14).

## Ideas worth taking

- **One tiny stdin/stdout protocol over many native stores.**
  adopt (P05). `credentials/credentials.go` defines actions
  `store`, `get`, `erase`, `list`, `version` and a
  `Credentials{ServerURL, Username, Secret}` record; each helper
  (`osxkeychain/`, `wincred/`, `secretservice/`, `pass/`) is a
  backend behind the same `Serve(helper)` loop. This is exactly
  tam-ring's P05 job in reverse: speak git/docker-style helper
  protocols so existing tools work unchanged, with the store
  behind one internal interface.
- **Errors are values with names, exit 1 with the message on
  stdout.** adopt (P04, P05). `Serve` prints the error and
  `os.Exit(1)`; `isValid()` returns typed missing-field errors
  (`errCredentialsMissingServerURL` etc.). tam-ring's P04 exit
  statuses are the richer version of the same discipline.
- **Label your entries so other entries can be filtered out.**
  consider (P05). `CredsLabel = "Docker Credentials"` is stored
  as the Keychain item label (`SetLabel`) and used to filter
  lookups, so a shared Keychain does not leak other apps'
  secrets into Docker results. tam-ring entries in a shared
  Secret Service store need an equivalent namespacing decision
  (open question: bus ownership).
- **Compatibility shims for your own past bugs, commented.**
  consider (P05 style). `osxkeychain.go` `Add` still sets the
  legacy `"dflt"` authentication type, with a comment citing
  v0.8.2/v0.9 behaviour, "so credentials stored with newer
  versions can be retrieved by older versions". When tam-ring's
  store format versions (P02), shim-and-comment beats flag day.

## Things to avoid

- **macOS Keychain ACL assumptions.** Items are
  `SecClassInternetPassword` with account/label/server parts
  (`splitServer`); access control, prompts ("User interaction
  is not allowed (-25308)") and the login keychain are macOS
  concepts with no Linux meaning. Do not let them shape
  tam-ring's unlock model (Fred's open question).
- **cgo.** `//go:build darwin && cgo` plus
  `-framework Security` ties the helper to the macOS toolchain.
  tam-ring is Linux C17 calling `secret-tool`/`gpg` as programs.
- **Exact/fuzzy server-URL matching heuristics as a model.**
  `registryurl` parsing (exact then approximate match in the
  wincred sibling) exists because Docker server names are
  URLs users spell inconsistently. tam-ring account names are
  config keys (P01); do not add fuzzy matching to token lookup.

## Where to look

- `credentials/credentials.go`: protocol, `Serve`, validation.
- `osxkeychain/osxkeychain.go`: Keychain Add/Get/Delete/List,
  legacy `"dflt"` type, error string mapping.
- `osxkeychain/cmd/main.go`: binary wiring.
- `registryurl/`: server URL splitting/matching.
- `README.md`: build (`make osxkeychain`), `credsStore` config.
  `LICENSE`: verified MIT.
