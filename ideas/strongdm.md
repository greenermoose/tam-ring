# Ideas from StrongDM

Checked against the source: no public source — ceiling is vendor
documentation and product pages, StrongDM (now part of Delinea), read
2026-12-19. The CSV flags this row partial, and that stays true: there
is no repository, LICENSE file, or source tree to check against.

## What it is

- **Project:** StrongDM, by StrongDM, Inc. (acquired by Delinea; the
  StrongDM site now redirects there).
- **Language and license:** not disclosed; proprietary commercial
  service. No public repo found, so neither can be verified from a
  primary source — the CSV's "Proprietary / no public repo" is carried
  as unresolved beyond vendor statements.
- **Scope:** a hosted control plane plus client and gateway/relay
  components that broker just-in-time access to databases, SSH,
  Kubernetes and cloud consoles. The user authenticates (SSO/MFA),
  the control plane applies policy, and a gateway near the resource
  makes the last-hop connection with a leased or stored credential
  the user never sees. Sessions and queries are recorded and auditable.

## Ideas worth taking

- **Never hand the user the resource credential.** consider (P04).
  The gateway injects a leased credential at the last hop, so the
  caller holds a short-lived, policy-bound grant, not a long-lived
  secret. tam-ring's shape is different — mail tools need the token
  itself via `access` — but the principle transfers as a design
  question: show scope and expiry, and prefer the shortest-lived
  grant the consumer can use.
- **Just-in-time, expiring grants instead of standing access.**
  consider (P04, P06). Access is requested per use, approved by
  policy, and expires on its own. For tam-ring this is the refresh
  token's job already; the lesson is to surface expiry and scope
  rather than treating a stored token as permanent.
- **Record the grant, not just the secret.** consider (P06). StrongDM
  logs and replays sessions centrally. tam-ring's local equivalent is
  the journal: log token events (account, scope, expiry, refresh
  outcome) without logging values — the pizauth hook idea, see
  `pizauth.md`.
- **Policy at the broker, not in every client.** consider (P01).
  One control plane decides who may reach what; clients stay dumb.
  If tam-ring ever acts as a local broker for other programs, the
  config and presets are that policy point.

## Things to avoid

- **A hosted control plane.** tam-ring must work offline on old
  laptops with no vendor account; a SaaS dependency is a non-starter.
- **Protocol-level proxying of databases, SSH and Kubernetes.**
  That is a network product, not a credential helper. Nothing in
  P01–P09 needs a relay, and building one would dwarf tam-ring.
- **Shared standing credentials leased to many users.** Vendor docs
  describe the last hop authenticating as a shared account leased
  from StrongDM's vault or a third-party store. That trades
  per-user accountability for convenience; tam-ring accounts are
  per-person and per-provider.
- **Anything that cannot be read.** With no source and no license,
  nothing here can be adopted, copied, or audited. Treat every
  mechanism claim above as vendor-described, not verified.

## Where to look

- Delinea/StrongDM product and docs pages (redirected from
  strongdm.com): control plane, gateway/relay, leased credentials,
  session recording.
- `linux-authorization-credential-programs-research-2026-12-19.md`,
  "Vaults / workload secrets": the comparator framing — server
  vaults are boundaries, not components.
- `pizauth.md`: the local, auditable version of the same ideas
  (hooks, event logging) that tam-ring can actually implement.
