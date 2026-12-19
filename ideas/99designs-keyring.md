# Ideas from keyring (99designs, Go)

Checked against the source: 99designs/keyring `master`, commit
929f1783 (2022-12-19; last push 2024-05-07 per GitHub API),
read 2026-12-19. The CSV flags this upstream stale, with a
maintained fork (lox/keyring) noted but not separately rowed;
the fork was not read for this report.

## What it is

- **Project:** keyring, 99designs (<https://github.com/99designs/keyring>),
  originally part of aws-vault.
- **Language and licence:** Go; `LICENSE` is MIT (Copyright 2015
  99designs). Resolved.
- **Scope:** a uniform `Open(Config) → Keyring` interface over
  many backends: macOS Keychain, Windows Credential Manager,
  Secret Service, KWallet, kernel keyctl, `pass`, and an
  encrypted file backend. `Item{Key, Data, Label, Description,
  KeychainNotTrustApplication, BackendSpecific}` plus `Metadata`
  (modification time) is the shared vocabulary.
- **Status:** stale upstream — no commits since 2022-12-19 on
  `master`. Treat as a design fossil, not a dependency.

## Ideas worth taking

- **Backend matrix with an explicit order.** consider (P05, P06
  as a warning made useful). `backendOrder` in `keyring.go`
  (WinCred, Keychain, SecretService, KWallet, KeyCtl, Pass,
  File) and `AvailableBackends()` make the fallback chain
  enumerable — but `Open` silently takes the first opener that
  succeeds (see below). The useful part: any tam-ring store
  selection should be a *named, inspectable list*, and
  `Config.AllowedBackends` (caller-set allow-list) is a good
  API shape — restrict, never guess.
- **No silent fallback — the anti-pattern, documented here.**
  adopt (P05, P06) as a prohibition. In `Open`, a failing
  backend only `debugf`s and the loop moves on; `pass` and the
  encrypted `file` backend sit at the end of the chain, so an
  app that thinks it is using the Secret Service can end up in
  a passphrase file with no signal to the user. tam-ring docs
  and output must name the actual store every time; this
  library is the cautionary example.
- **`GetMetadata` separate from `Get`.** consider (P05 status
  output, P06). The interface splits `Get` (secret bytes) from
  `GetMetadata` (existence/modification time) — with the honest
  file-backend caveat that all internal data is encrypted, so
  metadata costs a full unlock. Mirrors tam-ring's planned
  `show` (expiry/state, tokens hidden, P05 0.5.2): metadata is
  a distinct, cheaper contract than secret retrieval.
- **pass and file backends shell out / prompt plainly.** consider
  (P02, P05). `pass.go` requires the `pass` program on PATH
  (`exec.LookPath`, hard error if absent — good) and execs it
  per operation. `file.go::unlock` prompts via a caller-supplied
  `passwordFunc` ("Enter passphrase to unlock %q"). Both are
  recognizable ancestors of tam-ring's `secret-tool` subprocess
  model: external tools, explicit prompts, no library magic.
  The file backend's JWT-based encryption is *not* a model to
  copy (see avoid).
- **Vagrant multi-platform tests.** reject for tam-ring, note
  the instinct. Testing against real macOS/Windows/Linux stores
  is right; the vehicle (Vagrant boxes) is retired weight.

## Things to avoid

- **Silent backend fallback.** The central flaw: `Open` tries
  backends in order and returns the first that opens. A
  Tamlinux secret must never change home because a service was
  absent. This is research lesson 5 verbatim.
- **The encrypted-file backend's home-grown crypto.** Per-key
  files encrypted under a passphrase (JWT-framed in the README's
  description) with a prompt callback. Format and KDF choices
  here are unaudited and the project is unmaintained; tam-ring
  decides its format deliberately (Fred's open question) and
  does not inherit this one.
- **Depending on a stale upstream.** Last commit 2022-12-19,
  last push 2024-05-07. Anything promising here goes through
  the maintained fork question first, with fresh primary
  reading — never a quiet dependency on this tree.
- **Mutable global backend registry.** `supportedBackends` is a
  package-level map filled by `init()`s; simple, and exactly
  the kind of implicit surface tam-ring should avoid in favour
  of an explicit, inspectable configuration.

## Where to look

- `keyring.go`: `BackendType`s, `backendOrder`, `Open` fallback
  loop, `Item`/`Metadata`, `AllowedBackends`.
- `file.go`: `unlock()` prompt flow, per-key files, metadata caveat.
- `pass.go`: `exec.LookPath` guard, per-operation `pass` exec.
- `secretservice.go`, `kwallet.go`, `keyctl.go`: the Linux backends.
- `README.md`: backend list, JWT file-backend claim, Vagrant tests.
