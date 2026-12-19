# Ideas from External Secrets Operator

Checked against the source: external-secrets commit 3384e87
(2026-12-18), read 2026-12-19. `LICENSE` read: Apache-2.0, matching
the CSV.

## What it is

- **Project:** External Secrets Operator (ESO), by the External
  Secrets community (CNCF sandbox).
- **Language and license:** Go, Apache-2.0.
- **Scope:** a Kubernetes operator that syncs secrets from external
  stores (AWS, GCP, Azure, Vault, Akeyless, Bitwarden, Conjur, … —
  see `providers/`) into native Kubernetes Secrets, driven by
  declarative `ExternalSecret` and `SecretStore`/`ClusterSecretStore`
  resources. The workload contract (`spec.target`, data mappings)
  never changes when the backend does.

## Ideas worth taking

- **One provider interface, many backends.** consider (P05).
  `apis/externalsecrets/v1/provider.go`: `Provider.NewClient` +
  `SecretsClient` (`GetSecret`, `GetSecretMap`, `GetAllSecrets`,
  `PushSecret`, `DeleteSecret`, `SecretExists`, `Validate`,
  `Capabilities`). If tam-ring ever reads from an external vault
  (Bitwarden, 1Password Connect, pass), this is the shape: backend
  behind an interface, workload contract in the config, backends
  declare honestly what they cannot do (`SecretStoreFineCapabilities`
  — "leave out the ones that always return not-implemented").
- **Declarative sync intent: refresh, creation, deletion policies.**
  consider (P04, P06). `ExternalSecretSpec` carries
  `refreshInterval` (periodic vs on-change vs never),
  `creationPolicy` (Owner/Orphan/Merge/None/CreateOrMerge) and
  `deletionPolicy` (Delete/Merge/Retain). tam-ring's refresh model
  is simpler (per call, P04), but naming the three policies
  explicitly is a good checklist for any fetch/cache behaviour:
  when do we re-read, who owns the materialised copy, what happens
  when the source secret disappears?
- **Store scoping: namespaced vs cluster-wide.** consider (P01).
  `SecretStore` is per-namespace; `ClusterSecretStore` is shared.
  tam-ring's config analogue is per-account backend references vs a
  global default — worth stating which is which in `tam-ring.ini`
  terms rather than letting precedence be folklore.
- **Templating at the materialisation point, not in the store.**
  consider (P04). `spec.template`/`templateFrom` transform values
  when writing the target Secret; the external store stays dumb.
  tam-ring's `access` output shaping (stdout token/header, JSON)
  belongs at that same boundary, with secrets never template-visible
  beyond the one account requested.

## Things to avoid

- **The operator itself.** CRDs, reconciliation loops, admission
  webhooks and controllers are cluster machinery; tam-ring is a
  per-user command that exits. No daemon, no watch loop (P04).
- **Materialising secrets into a shared store as the resting state.**
  ESO writes long-lived Kubernetes Secrets that every pod in a
  namespace can read. That is its job in a cluster; tam-ring's job
  is the opposite — hand one secret to one caller and forget it.
- **Provider sprawl as a goal.** 30+ backends under `providers/` is
  a community maintenance load (and 1800+ files). tam-ring needs at
  most a handful of backends, each behind P05's secret-command seam.
- **Sync-as-default.** Periodic refresh against remote APIs costs
  quota, leaks timing, and fails offline. tam-ring must work with
  the network down; sync policy stays Fred's open question.

## Where to look

- `apis/externalsecrets/v1/provider.go`: `Provider`, `SecretsClient`,
  capabilities, `NoSecretError` semantics.
- `apis/externalsecrets/v1/externalsecret_types.go`: spec, target,
  refresh/creation/deletion policies, template types.
- `apis/externalsecrets/v1/secretstore_types.go` and friends:
  per-backend store shapes (incl. `secretstore_akeyless_types.go`,
  `secretsstore_bitwarden_types.go`).
- `providers/v1/<backend>/`: one backend each, for the interface's
  real-world friction points.
