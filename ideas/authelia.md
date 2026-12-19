# Ideas from Authelia

Checked against the source: Authelia v4.39.28, commit f232cd4
(2026-12-19), read 2026-12-19. Licence read in the root `LICENSE`;
source read in `internal/authorization/authorizer.go`. The portal
and first-factor handlers were not read for this note.

## What it is

- **Project:** Authelia, by the Authelia community
  (<https://github.com/authelia/authelia>).
- **Language and license:** Go, Apache-2.0 (verified in `LICENSE`).
- **Scope:** a single-binary authentication and authorization server
  meant to sit behind a reverse proxy as a forward-auth companion,
  plus an OpenID Connect provider. Configuration is a YAML file; the
  binary is the whole install.
- **Status:** active; latest release v4.39.28 (2026-09-17).

## Ideas worth taking

- **Policy as a function of subject and object, answered before any prompt.** consider (P07, P09).
  `Authorizer.GetRequiredLevel(subject, object)` in
  `internal/authorization/authorizer.go:55` returns the required
  authentication level (none, one-factor, two-factor) for a given
  user-and-resource pair, and `GetRuleMatchResults` (:75) exposes
  *why*. The transferable shape for tam-ring: decide locally whether
  an unlock prompt is needed at all for a request (account, caller,
  sensitivity) and be able to explain the decision, instead of
  prompting reflexively. Which signals may feed that decision is
  Fred's open unlock-model question, hence consider.
- **Config-file-first, one binary.** consider (P01). Authelia's
  refusal to grow an admin-UI empire matches tam-ring's stance
  (P01 validates `tam-ring.ini`; nothing is written unasked). Worth
  borrowing the discipline that policy lives in one inspectable file
  and the binary runs from it.

## Things to avoid

- **The reverse-proxy forward-auth partnership.** Authelia exists to
  guard web apps through a proxy; tam-ring guards a local user's
  tokens. Running a portal server is out of scope.
- **Becoming an OIDC provider.** Authelia-the-IdP is a server-side
  system; tam-ring is its client. The authorizationlevel idea
  transfers, the provider does not.
- **Per-resource MFA policy as tam-ring's model by default.**
  Step-up levels are a web-login concept; tam-ring has one user and
  one machine, and its prompt policy should stay legible.

## Where to look

- `internal/authorization/authorizer.go`: `GetRequiredLevel`,
  `GetRuleMatchResults`, subject/object types.
- `internal/configuration/`: the YAML schema discipline.
- `docs/content/`: the forward-auth and OIDC-provider documentation,
  as the boundary of what not to build.
