# Ideas from SPIFFE / SPIRE

Checked against the source: SPIRE v1.16.1 tag (`pkg/agent/manager/manager.go`,
`pkg/server/ca/ca.go`) and `LICENSE` at HEAD, read 2026-12-19.

## What it is

- **Project:** SPIRE, the SPIFFE Runtime Environment, by the SPIFFE community
  (CNCF graduated), <https://github.com/spiffe/spire>; the SPIFFE standard
  itself lives in <https://github.com/spiffe/spiffe>.
- **Language and license:** Go. **Apache-2.0 verified in `LICENSE`** at HEAD.
- **Scope:** workload identity. A per-node Agent attests running workloads
  from platform signals (plugin "workload attestors": `k8s`, `unix`, `docker`
  verified under `pkg/agent/plugin/workloadattestor/`), matches them to
  registration entries, and the Server CA signs short-lived X.509 or JWT
  SVIDs (SPIFFE ID + credential). Workloads fetch them over the Workload API
  (Unix socket) via client libraries; rotation is silent and continuous.
- **Status:** active, CNCF graduated (README). Principal developer per CSV:
  SPIFFE community / CNCF.

## Ideas worth taking

- **Attest what a process is; never hand out a long-lived secret to prove it.**
  consider (P05/P07/P08, dependent on unlock/agent questions). Workload
  attestors derive identity from the platform (cgroup/uid/container), so no
  human-provisioned secret exists to steal or rotate. tam-ring's analogue is
  prompt-side trust: a graphical/console agent that knows *which* binary is
  asking — but per-app consent is UX, not a security boundary (survey), so
  this stays consider with that caveat attached.
- **Short-lived credential, silently rotated, cached by the agent.**
  consider (P04). `pkg/agent/manager/manager.go`: `Manager` syncs on
  `DefaultSyncInterval` (5s, backoff to minutes), ticks SVIDs before expiry,
  and serves `FetchJWTSVID`/`FetchWorkloadUpdate` from cache. tam-ring's
  refresh-before-expiry (pizauth pattern, P04) is the same discipline
  without a sync loop.
- **Identity separated from credential material.** adopt (P01, vocabulary
  only). SPIFFE ID vs SVID vs trust bundle are three distinct, nameable
  things (`SignWorkloadX509SVID`, `SignWorkloadJWTSVID` in `pkg/server/ca/ca.go`
  take ID + TTL + selector-driven claims). tam-ring config should likewise
  name *who* (account/workload), *what* (credential), and *how long* as
  separate fields, shown without unlocking.
- **Plugin framework for attestors/backends.** consider (P06). SPIRE's
  plugin interfaces (attestor, server CA, datastore) are why one core hosts
  k8s/unix/docker. tam-ring's provider-plugin instinct (rosec lesson) is
  the same move at desktop scale; SPIRE shows the interface discipline
  (attest → claims, nothing else crosses).

## Things to avoid

- **The infrastructure.** Server + agent per node, registration-entry
  lifecycle, trust-domain federation, Envoy SDS. Powerful in a cluster;
  absurd as a per-user desktop login-session component on old laptops.
- **Certificate-everything.** SVIDs suit mTLS/JWT service meshes. Mail
  XOAUTH2, git helpers and browser fill need tokens/passwords, not X.509;
  tam-ring must not bend its contracts to SPIFFE shapes.
- **Silent rotation as an excuse for invisibility.** SPIRE may rotate
  silently because machines have no user to confuse. tam-ring has Fred:
  expiry and re-auth must stay visible (survey lesson 3), even when the
  mechanics are copied.

## Where to look

- `pkg/agent/manager/manager.go`: sync loop, SVID cache, `FetchJWTSVID`.
- `pkg/server/ca/ca.go`: `SignWorkloadX509SVID`, `SignWorkloadJWTSVID`,
  `SignWorkloadWITSVID`, tainted-authority handling.
- `pkg/agent/plugin/workloadattestor/{k8s,unix,docker}/`: attestation examples.
- SPIFFE standards in spiffe/spiffe: SPIFFE-ID, Workload API, SVID specs.
