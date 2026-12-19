# Ideas from cert-manager

Checked against the source: cert-manager master, commit 533084f
(pushed 2026-12-19), latest release v1.22.0, read 2026-12-19.

## What it is

- **Project:** cert-manager, cert-manager community / CNCF
  (graduated), <https://github.com/cert-manager/cert-manager>.
- **Language and license:** Go. `LICENSE` fetched and verified:
  Apache-2.0 (full text at tree root).
- **Scope:** Kubernetes controllers that add `Certificate` and
  `Issuer`/`ClusterIssuer` resource types: obtain TLS
  certificates from ACME (Let's Encrypt), Vault, CyberArk or
  in-cluster issuers, store keys/certs in Secrets, and renew
  before expiry. Declarative and cluster-scoped; there is no
  single-user desktop mode.
- **Status:** active, CNCF graduated (CSV), pushed 2026-12-19.

## Ideas worth taking

- **Renewal window as explicit policy, not a hidden constant.**
  consider (P01, P04). cert-manager computes renewals from a
  configurable window (`renewBefore`) against certificate
  lifetime, with renewal controllers and a design doc
  (`design/20250920.certificate-renewal-control.md`). tam-ring
  already adopted pizauth's `refresh_before_expiry` (default
  90s); cert-manager confirms the window — not "expiry minus a
  magic number" (oama's hard-coded 300s, on our avoid list) — is
  the durable shape.
- **Issuers as named, reusable configuration.** consider (P04).
  An `Issuer` is defined once and referenced by many
  `Certificate`s; ACME/Vault/self-signed are interchangeable
  backends behind it (`pkg/issuer/acme/acme.go` is one backend
  among several). tam-ring presets (P04) are the same idea at
  one-machine scale: name the provider config once, reference
  it per account.
- **Controllers split by lifecycle stage.** consider (P02, P04).
  `pkg/controller/certificates/` divides trigger, keymanager,
  requestmanager, issuing, readiness and revisionmanager —
  decide-to-renew, make-key, request, issue, publish and track
  are separate reconciliations. tam-ring is on-demand, but
  naming these stages helps P04 keep "decide refresh is due"
  apart from "talk to the provider" and "store the result".
- **Temporary/self-signed fallback is labelled temporary.**
  consider (P06). `issuing_controller.go` carries
  `reasonTemporaryCertificateFailed` / `reasonStalled` status
  reasons: degraded states are visible in status, not silent.
  tam-ring's exit statuses + stderr (P04 error classes) should
  stay equally explicit when refresh cannot complete.

## Things to avoid

- **Kubernetes anything.** CRDs, informers, workqueues, RBAC and
  cluster Secrets are the product. Tamlinux has no cluster; a
  tam-ring "resource model" beyond config + store files would
  be theatre.
- **Running an issuer/CA.** Even in-cluster self-signed issuance
  makes cert-manager a CA operator. tam-ring holds tokens; it
  must not drift into issuing credentials others trust.
- **The Go/controller-runtime dependency tree** (`client-go`,
  applyconfigurations, generated clients — the bulk of this
  ~105 MB tree). Ideas only.

## Where to look

- `README.md`: resource types, issuer sources, renewal promise.
- `pkg/controller/certificates/issuing/issuing_controller.go`:
  issue path, temporary-certificate failure reasons.
- `pkg/controller/certificates/trigger/trigger_controller.go`:
  when renewal triggers.
- `pkg/issuer/acme/acme.go`: one issuer backend.
- `design/20250920.certificate-renewal-control.md`,
  `design/20200326.extensible-certificate-controller.md`: design
  records. `LICENSE`: verified Apache-2.0.
