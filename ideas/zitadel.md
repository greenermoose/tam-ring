# Ideas from ZITADEL

Checked against the source: ZITADEL v4.22.1, commit 84fdbfe
(2026-12-16), read 2026-12-19. Licence read in the root `LICENSE`
and in `LICENSING.md`; source read in
`internal/eventstore/eventstore.go`.

## What it is

- **Project:** ZITADEL, by ZITADEL (the company)
  (<https://github.com/zitadel/zitadel>).
- **Language and license:** Go and TypeScript. AGPL-3.0-only for the
  core (verified in `LICENSE` and `LICENSING.md`), with named
  exceptions: `proto/` and `apps/docs/` under Apache-2.0, and
  `apps/login/`, `packages/zitadel-client/` and
  `packages/zitadel-proto/` under MIT.
- **Scope:** a multi-tenant identity system (instance, organization,
  project) with OIDC/SAML and passkeys, built on an event-sourced
  core where state is derived by replaying an append-only event log.
- **Status:** active; latest release v4.22.1 (2026-12-16). The core
  moved from Apache-2.0 to AGPL-3.0 at v3 (2025).

## Ideas worth taking

- **Append-only event history as the audit trail.** consider (P06).
  `internal/eventstore/eventstore.go` exposes `Push` (:94) to append
  commands as events and `Filter`/`Search` (:184, :199) to rebuild
  state by replay, with typed aggregate and event registries
  (:49, :166). For tam-ring the miniature form is a tamper-evident,
  append-only local log of token events (issued, refreshed, revoked)
  that `show --json` can report — the pizauth hook idea (P06) with a
  history instead of only notifications. Log format is Fred's open
  question, hence consider.
- **Typed registries for event kinds.** consider (P06). Registering
  aggregate/event type mappers at startup (:49) means an unknown
  event fails loudly instead of being silently dropped. A tam-ring
  event log should refuse unknown record types the same way.

## Things to avoid

- **AGPL-3.0-only code.** Never copy ZITADEL core code into tam-ring;
  the network-use copyleft and the `LICENSING.md` exceptions list
  make reuse a legal project, not a clerical one. Ideas only.
- **Relicensing as a dependency risk.** A core licence change from
  Apache-2.0 to AGPL-3.0 mid-life is the cautionary tale: check the
  licence of anything tam-ring might link to at the version pinned,
  not at the version remembered.
- **Event sourcing for a single-user store.** Full replay-derived
  state is built for multi-tenant audit at server scale; tam-ring's
  store is one user's file under a lock (P02). Take the audit log,
  leave the architecture.
- **The tenant hierarchy.** Instance/organization/project modelling
  answers hosting questions tam-ring does not have.

## Where to look

- `internal/eventstore/eventstore.go`: `Push`, `Filter`, the type
  registries.
- `LICENSING.md` and root `LICENSE`: AGPL-3.0-only core and the
  Apache/MIT directory exceptions, verified 2026-12-19.
- `internal/command/`: how commands are turned into events.
