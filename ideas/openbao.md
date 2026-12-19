# Ideas from OpenBao

Checked against the source: OpenBao v2.2.0 tag (`vault/namespaces.go`,
`vault/expiration.go`, `command/agent.go`, `command/agent/template/template.go`)
and `LICENSE` at HEAD, read 2026-12-19. Latest release when checked was
v2.7.4, where those v1-era paths no longer resolve — the restructure is noted
as unresolved below, not guessed.

## What it is

- **Project:** OpenBao, forked from Vault 1.14, governed by the OpenBao
  community under the Linux Foundation (OpenSSF), <https://github.com/openbao/openbao>.
- **Language and license:** Go. **MPL-2.0 verified in `LICENSE`** ("Mozilla
  Public License, version 2.0", HashiCorp copyright header retained). This
  resolves the CSV row cleanly: the licence-clean fork of the BUSL tree.
- **Scope:** API-compatible successor to Vault: same engines (KV, PKI, SSH,
  dynamic secrets), leases, audit, seal/unseal — plus features that were
  Enterprise-only in Vault, notably namespaces (README working groups name a
  namespaces WG; `vault/namespaces.go`, `namespaceByID` verified at v2.2.0).
- **Status:** active (v2.7.4 latest release at check time). Principal
  developer per CSV: OpenBao community / Linux Foundation.

## Ideas worth taking

- **Namespaces: one server, many isolated tenants.** consider (P01/P06).
  `vault/namespaces.go` exists precisely to partition mounts, policies and
  storage per tenant. tam-ring's plausible analogue is per-account/per-scope
  separation in config and store layout — visible, inspectable partitions —
  if Fred later wants multi-account isolation. Not adopt: the partitioning
  *idea* transfers, a tenant server does not.
- **The MPL-2.0 fork as the only self-hostable Vault candidate.** consider.
  If anything Vault-shaped is ever recommended beside tam-ring, this licence
  is why it would be OpenBao and not HashiCorp Vault. Sync/backend choice is
  Fred's open question, so this is flagged, not decided.
- **Lease discipline, inherited.** consider (P04). Same `ExpirationManager`
  lineage as Vault: TTL on every dynamic secret, automatic revocation,
  renewal APIs. Copy the vocabulary (expiry shown, renew-before-expiry,
  failure classes), not the machinery — see hashicorp-vault.md.
- **Open governance as a survival property.** consider. A documented format
  plus a community that can fork is what lets a credential system outlive
  its maker (survey: Buttercup, rofi-pass deaths). For tam-ring: publish the
  store format and keep export boring.

## Things to avoid

- **Running it.** Same weight objection as Vault: server, storage backends,
  clustering, seal ceremonies are infrastructure, not a desktop component
  for old laptops.
- **Assuming API compatibility forever.** "Fork of 1.14, API-compatible" is
  a starting point, not a promise; v2.2 → v2.7 already moved core paths.
  Any client interop must pin and test against a named version.
- **Enterprise-feature envy.** Namespaces, PKCS#11, scalability work are
  server concerns; importing their complexity into tam-ring config would
  bury the simple per-account model P01 wants.

## Where to look

- `vault/namespaces.go` (v2.2.0): `namespaceByID` — the tenant partition point.
- `vault/expiration.go` (v2.2.0): lease TTLs, renewal, revocation jobs.
- `command/agent.go` + `command/agent/template/template.go` (v2.2.0): the
  local-agent half, covered in vault-agent.md.
- `LICENSE`: MPL-2.0 text. `README.md`: governance, working groups, features.
