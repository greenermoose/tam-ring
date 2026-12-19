# Ideas from go-keyring (Zalando)

Checked against the source: zalando/go-keyring `master`, commit
e6c6f127 (2026-12-14), read 2026-12-19. No release version is
declared in the repo root files read (`go.mod` carries no
version); the commit is the version examined.

## What it is

- **Project:** go-keyring, Zalando SE
  (<https://github.com/zalando/go-keyring>).
- **Language and licence:** Go; `LICENSE` is MIT (Copyright
  2016 Zalando SE) and `go.mod` licensing matches. Resolved.
- **Scope:** a tiny OS-agnostic `Set/Get/Delete/DeleteAll/
  ListUsers(service, user, password)` API (`keyring.go`). Linux
  and BSD go through the Secret Service over D-Bus
  (`keyring_unix.go`, `secret_service/secret_service.go`, godbus
  v5); macOS Keychain and Windows Credential Manager on their
  platforms; a mock provider for tests.

## Ideas worth taking

- **service+user is the de facto key.** adopt (P05 conformance,
  P06 docs). Go CLIs that store tokens on a Tamlinux host will
  arrive through this shape: `service` + `user` mapped to
  Secret Service attributes, label from user+service. If
  tam-ring provides a store, that pair must round-trip exactly;
  if tam-ring stores via `secret-tool` (P05), service/account
  naming should follow the same convention so entries are
  recognizable in Seahorse/go-keyring alike.
- **A deliberately small error set.** consider (P05, P06).
  `ErrNotFound` and `ErrSetDataTooBig` (with per-platform size
  notes: macOS ~3000 bytes combined, Windows 32KiB/2560, Linux
  "big values >100KiB perform badly") are the whole vocabulary.
  tam-ring's exit-status classes (adopted from pizauth) should
  stay this legible; size limits belong in docs, not surprises.
- **`DeleteAll` refuses the empty service.** adopt (P06 pattern,
  applied to any tam-ring removal command). In
  `keyring_unix.go::DeleteAll`: "if service is empty, do nothing
  otherwise it might accidentally delete all secrets" — returns
  `ErrNotFound` instead. Cheap guard, real footgun prevented;
  the same thinking belongs in `tam-ring revoke`/dump tooling.
- **Mock provider swapped in via `MockInit`.** consider (P06).
  `keyring_mock.go` replaces the platform provider in tests
  (`restoreProvider` kept so the real one can come back). A
  test-double seam at exactly the storage boundary is the
  pattern tam-ring's P05/P06 tests need for the `secret-tool`
  backend (fake `secret-tool` on PATH, or equivalent).
- **Prompt handling inside the client.** consider (P05).
  `secret_service.go::handlePrompt` waits on the Prompt object's
  `Completed` signal after an operation returns a prompt path.
  Clients like this hang forever if a provider never completes
  or dismisses a prompt — more evidence for prompt timeouts
  (P05 secret-command deadline).

## Things to avoid

- **Plain sessions, silently.** `OpenSession` in
  `secret_service/secret_service.go` opens algorithm `"plain"`
  unconditionally. This library is a conformance *target* to
  test against, never a pattern for tam-ring's own client code:
  encrypted sessions where offered, plain only by name.
- **Opening a fresh session per call as a design.** Each of
  Set/Get/Delete constructs a new Secret Service client and
  session. Harmless here because a process is short-lived;
  do not generalize into a daemon shape.
- **The fallback provider as a silent store.** `keyring_fallback.go`
  exists so unsupported platforms fail soft at init. tam-ring
  must never store a secret in a fallback location without
  naming it (research lesson 5).

## Where to look

- `keyring.go`: the provider interface, error set, MockInit seam.
- `keyring_unix.go`: service/user → attributes mapping, the
  `DeleteAll` empty-service guard.
- `secret_service/secret_service.go`: `OpenSession`, `Unlock`,
  `handlePrompt`, `CreateItem`, `SearchItems`, `GetSecret`.
- `keyring_mock.go`, `keyring_test.go`: test-double pattern.
- `README.md`, `SECURITY.md`: platform matrix and disclosure notes.
