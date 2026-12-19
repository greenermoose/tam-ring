# Ideas from docker-credential-pass

Checked against the source: docker/docker-credential-helpers main,
commit 6fdeb3b, files `pass/pass.go` and
`credentials/credentials.go`, read 2026-12-19.

## What it is

- **Project:** docker-credential-pass, part of Docker's
  docker-credential-helpers (<https://github.com/docker/docker-credential-helpers>).
- **Language and license:** Go. MIT (LICENSE verified: "Copyright
  (c) 2016 David Calavera", MIT grant), resolving the CSV licence.
- **Scope:** an implementation of the Docker credential-helper
  protocol (`store`/`get`/`erase`/`list`/`version`, JSON on stdin/
  stdout) backed by `pass` (the standard Unix password store, GPG-
  encrypted files under `~/.password-store`). Docker/Podman select
  it per-registry with `credHelpers` in `config.json`/`auth.json`.

## Ideas worth taking

- **One protocol, many backends; tam-ring speaks the protocol.**
  consider (P05). The whole helpers repo is backends (pass,
  secretservice, osxkeychain, wincred) behind `credentials.Serve` /
  `HandleCommand`. If tam-ring implements `docker-credential-tamring`
  (store/get/erase/list over stdin JSON), Docker, Podman, Buildah,
  Skopeo and Helm inherit it unchanged — the cheapest interop win in
  the research file. Which account/store tam-ring resolves a
  registry URL to depends on Fred's open storage questions, hence
  "consider".
- **Secrets travel on stdin, never argv.** adopt (in shape; P05
  backend work). `Store` reads a JSON `Credentials{ServerURL,
  Username, Secret}` from stdin; `Get` writes JSON to stdout. This
  is the same channel discipline as tam-ring's `secret-tool` backend
  (record on stdin, P05.1) and gpg piping (P02): no secret ever
  appears in a process list.
- **Validate before touching the store.** consider (P05).
  `Credentials.isValid()` rejects a missing server URL or username
  with named errors (`errCredentialsMissingServerURL` /
  `...MissingUsername`) before any backend call. tam-ring helpers
  should likewise refuse incomplete records rather than storing
  unfindable secrets.
- **A distinct "not found" error.** consider (P04/P06). Backends
  return `NewErrCredentialsNotFound()` separately from real failures,
  so callers can distinguish "nothing stored, prompt the user" from
  "store broken". Maps to tam-ring's two error classes (P04):
  absence is not a transient failure and must not be retried as one.
- **Encoding hostile characters out of a path-shaped store.**
  consider (P05). pass stores by file path, so the server URL is
  base64-url-encoded (`encodeServerURL`) — a `/` would otherwise
  become directories. Any tam-ring backend that maps names onto
  filesystem paths needs the same explicit encoding, documented, not
  ad-hoc escaping.

## Things to avoid

- **Shelling out to `pass` per operation as tam-ring's own store.**
  reject as native design. `runPassHelper` execs `pass insert/show/
  rm/ls` and parses around pass's unicode tree output by reading the
  directory directly instead. Delegating to pass is a legitimate
  *interop* backend; tam-ring's native store is its own encrypted
  records (P02), not a subprocess symphony.
- **Silent global state.** The package-level `passInitialized` cache
  ("all Pass instances share the same configuration") is a wart the
  authors flag themselves. tam-ring keeps state on disk under a lock,
  not in process globals.
- **Go/cgo weight for a helper.** The helper binaries also drag in
  the full Docker-oriented module. tam-ring would implement the same
  stdin/JSON protocol in C17; the protocol, not the codebase, is the
  takeaway.

## Where to look

- `credentials/credentials.go`: `Serve`, `HandleCommand`, `Store`,
  `Get`, `isValid`, the not-found error.
- `pass/pass.go`: `PASS_FOLDER`, `encodeServerURL`, `runPassHelper`,
  directory-listing for `List`.
- Docker docs on `credHelpers`/`credsStore` in `config.json`:
  how callers select the helper per registry.
