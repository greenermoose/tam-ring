# Ideas from Teleport

Checked against the source: Teleport v18.11.10 tag (`lib/tbot/config/config.go`,
`lib/tbot/identity/identity.go`, `lib/tbot/tbot.go` at HEAD) and `LICENSE` /
`api/LICENSE` at that tag, read 2026-12-19.

## What it is

- **Project:** Teleport, by Gravitational,
  <https://github.com/gravitational/teleport>: identity-based access to SSH,
  Kubernetes, databases, RDP, web apps and cloud APIs, with audit.
- **Language and license:** Go (+ TypeScript web UI). **Split verified in the
  LICENSE files themselves:** root `LICENSE` is AGPL-3.0; `api/LICENSE` is
  Apache-2.0. The CSV's "Community binaries under modified Apache-2.0 with
  size/revenue limits" was *not* confirmed from the LICENSE files — carried
  below as unresolved rather than repeated as fact.
- **Scope:** an auth/proxy platform issuing short-lived SSH/X.509 certs.
  The tam-ring-relevant piece is **Machine ID (`tbot`)**: a bot proves itself
  with a join token/OIDC, receives a short-lived identity, writes certs/keys
  (or SPIFFE-compatible workload credentials) to destinations, and rotates —
  including surviving CA rotation.
- **Status:** active; Community plus commercial Enterprise/Cloud. Principal
  developer: Gravitational (Teleport).

## Ideas worth taking

- **tbot is the tam-ring-shaped agent: prove, fetch, write, rotate.**
  consider (P04/P05, dependent on the external-vault question). `lib/tbot/tbot.go`
  runs service loops over a bot identity; `lib/tbot/identity/identity.go`
  (`SaveIdentity`/`LoadIdentity`, `ReadIdentityFromStore`) keeps the proven
  identity separate from rendered artifacts and re-derives artifacts from it.
  tam-ring's one-shot version: prove once per call, materialise for one child.
- **Destination abstraction for delivered credentials.** consider (P04).
  `lib/tbot/config/config.go`: `BotConfig`, `ServiceConfig`, and
  `DestinationFromURI` (`file://`, directory, memory destinations in the
  config model). Credentials are delivered *to a place with a contract*, not
  sprayed at a shell. tam-ring's exec/print/file contracts should be equally
  explicit, named destinations included.
- **CA rotation handled as a routine event, not an incident.** consider (P06).
  tbot's design goal is surviving auth-server CA rotation without operator
  action (bot/connection + identity reload paths above). tam-ring analogue:
  provider-side token rotation (refresh-token families) must be a boring
  path, tested, not a special case.
- **Join by platform proof, not by shared secret.** consider (P07/P08).
  tbot joins via tokens bound to cloud instance identity / OIDC. Desktop
  analogue is limited (see spiffe-spire.md caveat): useful for the *console/
  graphical agent* identity question, not a login mechanism to copy.

## Things to avoid

- **The platform.** Auth server, proxies, BPF recording, RBAC/ABAC engine,
  web UI. Infrastructure scale again; tam-ring is a session component.
- **AGPL-3.0 obligations in a distribution core.** Root `LICENSE` is AGPL;
  only `api/` is Apache-2.0. Bundling Teleport code into Tamlinux core would
  drag network-use obligations with it. Learn shapes, copy nothing.
- **Binary-licence unknowns.** Until the Community-binary terms are verified
  from the primary text (see unresolved), do not recommend Teleport binaries
  as a Tamlinux-adjacent component on licence grounds.
- **Cert-identity as the only credential shape.** tbot earns certs for
  infra access; tam-ring's mail/git/browser consumers need the opposite
  (bearer tokens, passwords). Borrow the agent loop, not the credential type.

## Where to look

- `lib/tbot/config/config.go`: `BotConfig.CheckAndSetDefaults`,
  `DestinationFromURI`, service configs.
- `lib/tbot/identity/identity.go`: `SaveIdentity`/`LoadIdentity`,
  `ReadIdentityFromStore`, artifact kinds.
- `lib/tbot/tbot.go`: service loop wiring (bot, connection, diagnostics).
- `LICENSE` (AGPL-3.0) vs `api/LICENSE` (Apache-2.0): read both before
  drawing any licence conclusion.
