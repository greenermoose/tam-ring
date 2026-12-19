# Ideas from gopass-secret-service

Checked against the source: gopass-secret-service, commit 3aba10f
(2026-12-13), read 2026-12-19. Version is build-time (`var Version =
"dev"` in cmd/gopass-secret/main.go); no git tags in the shallow clone,
so cite the commit, not a release number.

## What it is

- **Project:** gopass-secret-service by nikicat
  (<https://github.com/nikicat/gopass-secret-service>).
- **Language and license:** Go, MIT (LICENSE, Copyright (c) 2026
  Nikolay Bryskin) — verified, resolving the CSV partial flag.
- **Scope:** a Secret Service daemon backed by the goPass password
  store (GPG-encrypted files under ~/.password-store, git-syncable),
  via goPass's Go API rather than shelling out. 73 tracked files:
  cmd/gopass-secret, internal/{config,crypto,dbus,schema,service,store}.
- **Status:** active; README advertises prebuilt static binaries and a
  systemd user unit (`gopass-secret service install`).

## Ideas worth taking

- **Bridge to a store the user already trusts instead of a second
  vault.** consider (P05). Desktop apps write into goPass; CLI and GUI
  share one GPG store, auditable with `gopass ls/show` (README). For
  tam-ring's `secret-tool` backend (P02/P05) the lesson is interop
  posture: detect and coexist, because bus ownership is Fred's open
  question, not decided here.
- **Store interface separated from D-Bus layer** (`internal/store/store.go`:
  List/Get/Set/Remove/Rename/Sync; backends GopassStore, a cache wrapper,
  a multi-store, and an in-memory keyring store for tests). consider
  (P02). tam-ring's gpg/age/secret-tool backends (P01 config already
  names them) map onto the same seam.
- **Schema registry with required attributes** (`internal/schema/schema.go`:
  api-key/token/password each require `url`, `username` optional; generic
  allows arbitrary key=value). consider (P01, P05). tam-ring already
  fixes its own account fields; a named secret-type registry is the
  shape to borrow if generic keyring items ever appear.
- **Metadata cache that never holds secret values, with invalidation on
  write** (`internal/store/gopass.go` metaFor/putMeta/invalidateMeta;
  test assertCacheHasNoSecret). adopt (P02). tam-ring reads one record
  per call, so the cache is mostly unnecessary, but the rule — cache
  labels/attributes, never secrets — is right.
- **`--replace` flag to take over org.freedesktop.secrets from a running
  provider** (cmd/gopass-secret/service.go, cfg.Replace). consider (P05).
  Useful behaviour if tam-ring ever provides the service; dangerous if
  silent — tam-ring should name the displaced provider.

## Things to avoid

- **Session crypto is "plain" only** (`internal/crypto/plain.go`; the
  ARCHITECTURE doc admits dh-ietf1024-sha256-aes128-cbc-pkcs7 is future
  work). Same-user D-Bus is the trust boundary, but tam-ring must not
  copy the gap silently: either negotiate the DH session or state that
  local-bus transfer is unencrypted, as secretsd does.
- **Prompt objects whose action runs server-side with no real prompter**
  (`internal/service/prompt.go` PromptManager). A Prompt that completes
  without user interaction teaches clients the wrong model.
- **The Go toolchain and goPass library dependency** for tam-ring,
  which is C17 + libtam calling gpg/secret-tool as programs.
- **Disabling gnome-keyring by autostart override** (README snippet):
  host-level surgery tam-ring must never require.

## Where to look

- `docs/ARCHITECTURE.md`: layer diagram and honest crypto note.
- `internal/store/gopass.go`, `mapper.go`, `multi.go`: path mapping
  D-Bus <-> goPass, cache rules.
- `internal/schema/schema.go`: typed secret schemas.
- `internal/service/service.go`, `prompt.go`, `errors.go`: D-Bus surface.
- `cmd/gopass-secret/service.go`: install/replace/start CLI.
