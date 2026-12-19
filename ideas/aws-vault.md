# Ideas from aws-vault

Checked against the source: aws-vault (ByteNess fork), main commit
c759e74 (2026-12-17), read 2026-12-19. The 99designs original is
abandoned; ByteNess is the maintained fork.

## What it is

- **Project:** aws-vault, by ByteNess (fork of 99designs aws-vault)
  (<https://github.com/ByteNess/aws-vault>).
- **Language and license:** Go, MIT (verified in `LICENSE`,
  Copyright 2015 ByteNess).
- **Scope:** stores long-lived AWS credentials in an OS keystore
  backend, mints short-lived STS credentials (session token, assumed
  role, MFA, or SSO), and either `exec`s a command with credentials
  in its environment, starts a subshell, or prints them. Complements
  `~/.aws/config` profiles rather than replacing them.

## Ideas worth taking

- **Pluggable keystore backends, named by flag.** consider (P02,
  P05). `--backend`/`AWS_VAULT_BACKEND` selects `secret-service`,
  `kwallet`, `keyctl`, `pass`, `passage`, `file`, opt-in `oo7`/1Password/
  Proton Pass (README "Vaulting Backends", `vault/`). If tam-ring's
  store backend is ever a choice (open question), the choice must be
  equally explicit — and `file` must never be silent.
- **Exec-with-environment as the delivery model.** consider (P04).
  `aws-vault exec <profile> -- cmd` (`cli/exec.go`) puts only
  short-lived credentials in the child's environment and exits; the
  parent shell is never mutated. Cousin of tam-ring's planned
  `access`/`printenv` contracts.
- **The `oo7` headless answer.** consider (P05). Over SSH or without
  a session, Secret Service cannot prompt, so aws-vault offers a
  daemonless keyring file backend. tam-ring's VT/SSH story (P08)
  faces the same wall and must answer it as honestly.
- **Session and SSO-OIDC tokens kept in the keyring, locked.**
  adopt (P02). `vault/oidctokenkeyring.go`, `sessionkeyring.go` and
  `process_lock_unix.go` show refresh state held encrypted with a
  process lock — the lock-then-refresh discipline tam-ring needs,
  whatever the backend.
- **`list` shows credentials and live sessions per profile.**
  adopt (P04). One line per profile naming what is stored and what
  is currently valid (`cli/list.go`).

## Things to avoid

- **Credentials in environment variables, full stop.** aws-vault's
  own README shows `env | grep AWS`; any same-user process can read
  `/proc/<pid>/environ`. Short lifetimes shrink the blast radius but
  do not remove it — tam-ring must say so wherever it offers this,
  and prefer stdout capture by the caller.
- **A silent backend fallback chain.** "First available" selection
  means the same command can store in Secret Service on one login
  and a plaintext-ish file on the next. tam-ring names its backend
  or refuses.
- **Storing long-lived master credentials at all.** aws-vault's
  model starts from permanent IAM keys in a vault. tam-ring's model
  starts from refresh tokens (P02); even those deserve the lock and
  encryption above, not a shrug.
- **AWS-shaped config (`~/.aws/config`) as tam-ring's config.**
  Interoperate with it; do not adopt its syntax for mail accounts.

## Where to look

- `cli/exec.go`, `cli/export.go`, `cli/list.go`: delivery verbs.
- `vault/vault.go`, `vault/oidctokenkeyring.go`,
  `vault/process_lock_unix.go`: backends, token keyring, locking.
- `vault/ssorolecredentialsprovider*.go`: SSO token refresh, PKCE
  and device-code paths with tests.
- `README.md` "Vaulting Backends" and `docs/`: backend matrix.
