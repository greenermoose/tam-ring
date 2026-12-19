# Ideas from oauth2l

Checked against the source: oauth2l, master commit b2e8db6
(2026-12-14), read 2026-12-19.

## What it is

- **Project:** oauth2l, by Google
  (<https://github.com/google/oauth2l>).
- **Language and license:** Go, Apache-2.0 (verified in `LICENSE`).
- **Scope:** a small command that fetches a Google access token and
  prints it, or prints an `Authorization: Bearer ...` header, for
  shell scripts. Credential sources, in order: GCE/GKE metadata
  service account, active gcloud session, a `--credentials` JSON file
  (service-account key or OAuth client), JWT mode, and an external
  `sso` command.

## Ideas worth taking

- **`header` and bare-token output verbs.** adopt (P04).
  `oauth2l header cloud-platform` and the default token print are
  exactly the script-facing end tam-ring needs: one named scope in,
  one line out, nothing else on stdout.
- **A named credential search order.** adopt (P04). README lists the
  order (metadata server, gcloud session, file, JWT, external `sso`
  command) so a user can predict which identity a script gets.
  tam-ring states its own order per account instead of guessing.
- **Cache location is a flag, and empty disables it.** adopt (P02).
  Default `~/.oauth2l`, `--cache xxx` overrides, `--cache ""` turns
  caching off (`util/cache.go`). Honest, visible storage beats a
  hidden cache.
- **External `sso` command as a credential source.** adopt (P05).
  `--type sso --email xxx` shells out (`util/sso.go`); the
  `client_secret_cmd` pattern (oama) generalised to whole credential
  sources.
- **Structured refresh errors.** adopt (P04).
  `oauth2lib/errors.go` classifies responses (`RefreshError`,
  `classifyResponse`, transport timeouts marked temporary) and
  redacts secrets from error text (`redact`, `sanitize`).

## Things to avoid

- **Google-only assumptions.** Universe domain, service-account JWT
  and impersonation (`oauth2lib/impersonate.go`) are Google-shaped;
  borrow the output verbs, not the credential model.
- **Token cache as the only storage story.** The cache holds tokens
  for reuse (README "retrieved tokens will be cached"); tam-ring's
  store is encrypted and locked (P02), and caching policy is a named
  choice, not a side effect.
- **Printing tokens where a header was not asked for.** Defaulting
  to a bare token on stdout is fine for scripts that capture it; a
  tool must never log it. oauth2l's own error redaction shows the
  risk is real.

## Where to look

- `main.go`, `util/fetch.go`, `util/tasks.go`: verb dispatch.
- `util/cache.go`, `util/sso.go`, `util/refresh.go`: cache, external
  SSO command, refresh.
- `oauth2lib/credentials.go`, `oauth2lib/errors.go`: credential
  resolution order and error classes.
- `README.md`: the credential-source list is the model to mirror.
