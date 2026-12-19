# Ideas from docker-credential-wincred

Checked against the source: docker-credential-helpers master,
commit 6fdeb3b (pushed 2026-12-14), read 2026-12-19. Examined as
part of that repository, with its vendored `wincred` library.

## What it is

- **Project:** `docker-credential-wincred`, one of the helpers
  in Docker's `docker-credential-helpers` suite,
  <https://github.com/docker/docker-credential-helpers>.
- **Language and license:** Go (Windows only,
  `//go:build windows`), using the vendored
  `github.com/danieljoos/wincred` library. Repository `LICENSE`
  fetched and verified: MIT (Copyright 2016 David Calavera).
  Resolves the CSV's "MIT" for the helper; the vendored
  library's own `LICENSE` sits at
  `vendor/github.com/danieljoos/wincred/LICENSE` and was not
  separately read (see unresolved).
- **Scope:** the same `docker-credential-*` stdin/stdout helper
  protocol as its siblings, backed by Windows Credential
  Manager generic credentials (`PersistLocalMachine`).
- **Status:** active (repository pushed 2026-12-14).

## Ideas worth taking

- **The protocol is the product; the store is a plug.**
  adopt (P05). `wincred/wincred.go` implements only
  `Add`/`Delete`/`Get`/`List` against the `credentials.Helper`
  interface in `credentials/credentials.go`; the identical
  `Serve` loop drives osxkeychain, secretservice, pass and
  wincred. Confirms the P05 direction from a second platform:
  tam-ring should implement helper protocols (git today,
  docker-style tomorrow) over one store interface.
- **Filter by your label, fail as not-found, never as empty
  success.** consider (P05). `Get` scans credential attributes
  for `label == CredsLabel` ("Docker Credentials") and returns
  `NewErrCredentialsNotFound()` when nothing matches;
  `Delete` of a missing credential is a no-op success
  (`if g == nil { return nil }`). tam-ring `access` on a missing
  account should error distinctly (P04), while an idempotent
  erase/forget succeeding is a reasonable mirror.
- **Target resolution: exact match first, approximate second.**
  consider only as a boundary lesson (P05). `getTarget` lists
  labelled credentials, tries `exactMatch`, then
  `approximateMatch` on the parsed registry URL. Useful for
  Docker's messy server names; tam-ring account keys are exact
  config names, so take the two-tier *idea* (strict, then
  reported-loose) but not URL fuzzing for token lookup.
- **Vendored platform library, isolated behind build tags.**
  consider (P01 style). All Windows API surface lives in
  `vendor/.../wincred` (`sys.go`, `types.go`, `wincred.go`)
  behind `//go:build windows`. tam-ring's equivalent is
  calling `secret-tool`/`gpg` as programs (no bindings), but
  the isolation principle — one file owns the platform API —
  carries over.

## Things to avoid

- **Windows Credential Manager semantics.** `PersistLocalMachine`,
  credential blobs, target-name-as-server-URL and attribute
  keywords (`label`) are Win32 concepts. Nothing transfers to
  Linux except the protocol shape.
- **List-everything-to-find-one lookups at scale.** `getTarget`
  enumerates all labelled credentials per `get`. Fine for
  Docker's handful of registries; tam-ring's store (P02) should
  key accounts directly.
- **Assuming the vendored library's licence from the repo's.**
  `danieljoos/wincred` is a separate project vendored under
  `vendor/`; its licence was not verified in this pass. Do not
  copy from either tree without recording both in UPSTREAM.md.

## Where to look

- `credentials/credentials.go`: shared protocol and `Helper`
  interface (`Serve`, actions, `Credentials` record).
- `wincred/wincred.go`: Add/Delete/Get, label filter,
  `getTarget` exact/approximate matching.
- `wincred/cmd/main.go`: binary wiring.
- `vendor/github.com/danieljoos/wincred/`: Win32 credential API
  wrapper (`wincred.go`, `sys.go`, `types.go`, own `LICENSE`).
- `README.md`: building and `credsStore` usage. Repo `LICENSE`:
  verified MIT.
