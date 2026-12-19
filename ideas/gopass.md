# Ideas from gopass

Checked against the source: gopass 1.18.0 (`VERSION`), commit dff15a3
(2026-12-19), read 2026-12-19.

## What it is

- **Project:** gopass, originated at JustWatch GmbH (2017, `LICENSE`
  copyright), now gopasspw contributors
  (<https://github.com/gopasspw/gopass>).
- **Language and licence (verified):** Go, MIT (`LICENSE`, raw file
  read). Resolves the CSV line.
- **Scope:** pass-compatible CLI with pluggable crypto backends
  (gpg, age, plain), pluggable storage backends (fs, gitfs, fossilfs,
  jjfs, cryptfs), mounted sub-stores, audit, hooks.

## Ideas worth taking

- **Post-hooks with named events.** consider (P06). `internal/hook`
  is invoked as e.g. `create.post-hook` / `delete.post-hook` from
  `internal/action/create.go` and `delete.go`. tam-ring's P06 hooks
  already follow pizauth's shape; gopass adds per-operation post
  hooks as the finer grain. Needs Fred's view on hook surface.
- **`audit` command.** consider (P06). `internal/action/audit.go` +
  `internal/audit`: weak/reused-password and `otpauth` checks,
  `.gopass-audit-ignore` exclusions, `--format json`. For tam-ring
  the analogue is a store-health check (expired tokens, world-readable
  files); the password-strength half does not transfer.
- **Mounted sub-stores (`internal/store/root`, `mounts`).**
  consider. A named mount maps a path prefix to a store with its own
  recipients/backend (`root/init.go`, `root/convert.go`). This is how
  gopass does team sharing without a server. Depends on Fred's open
  store-format question; listed so the idea is on record.
- **Backend/storage as an interface pair, chosen per store.**
  consider (P02). `internal/backend/crypto/{gpg,age,plain}` crossed
  with `internal/backend/storage/{fs,gitfs,...}`. The `plain` backend
  is the honest warning: a plaintext store must be loud, never a
  silent fallback (cf. the research file's credential-helper section).
- **`fsck` for the store.** consider (P06). `internal/store/root/fsck.go`
  checks every mount's entries. A `tam-ring doctor`-style read-only
  integrity check belongs with P06 hardening.
- **`env` command: inject named secrets into a child only.**
  consider (P04/P06). `docs/commands/env.md`. Environment variables are
  visible to same-user processes; short child lifetime mitigates, not
  eliminates. Dependent on the delivery-model question.
- **pass compatibility as a stated goal.** adopt (P02 principle).
  gopass reads/writes the pass format, so users are not locked to one
  store. tam-ring should at least not make its GPG store unreadable
  by `gpg --decrypt` (already true by construction, cf. oama.md).

## Things to avoid

- **The backend matrix itself.** Five storage and three crypto
  backends is a maintenance surface tam-ring (C17, one author team)
  cannot carry. P02 already decided: gpg default, age refused for
  lack of an agent. Do not re-open by accretion.
- **Auto-update / self-install machinery** (`internal/updater`).
  Tamlinux installs from recorded candidates only.
- **Plaintext crypto backend reachable by config.** See above.

## Where to look

- `internal/backend/crypto/`, `internal/backend/storage/`: the matrix.
- `internal/store/root/{init,convert,fsck}.go`: mounts.
- `internal/action/audit.go`, `internal/hook`: audit and hooks.
- `docs/commands/{mounts,audit,env,doctor}.md`, `VERSION`, `LICENSE`.
