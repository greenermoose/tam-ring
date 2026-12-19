# Ideas from Akeyless

Checked against the source: no public source for the platform —
ceiling is vendor documentation, Akeyless docs
(docs.akeyless.io: "What Is Akeyless?", "Distributed Fragments
Cryptography", "Zero-Knowledge Encryption SaaS Architecture"),
read 2026-12-19. Public SDKs/plugins exist but the service and its
cryptography are closed; no LICENSE file covers the platform.

## What it is

- **Project:** Akeyless, by Akeyless (proprietary SaaS).
- **Language and license:** not disclosed; proprietary. The CSV's
  "Proprietary, language not disclosed" stands unverified beyond the
  vendor's own docs — there is no primary source to resolve it.
- **Scope:** managed secrets, dynamic secrets, KMS and PKI as a
  service, reached directly or through a customer-hosted Gateway.
  Its distinguishing claim is Distributed Fragments Cryptography
  (DFC): key material is split into independent fragments held by
  isolated fragment holders (optionally including one customer-held
  fragment), and operations combine fragment-derived values into a
  one-time derived key. A complete key is, by the vendor's account,
  never stored or reconstructed anywhere.

## Ideas worth taking

- **State the security model as boundaries, not slogans.** consider
  (P02, P06). Akeyless's docs split execution, control, network and
  policy boundaries and say exactly what the customer fragment
  changes (operations cannot complete without it). tam-ring should
  write its own model the same way: who holds what, what a stolen
  file buys an attacker, what the agent socket trusts. Vague words
  like "zero-knowledge" without that table are marketing.
- **A customer-held fragment as separation of duties.** consider
  (P02). One party alone cannot use the key; the holder of a
  fragment must participate. The local analogue is a second factor
  tam-ring does not control alone — a hardware key, a recovery key
  held elsewhere (the sops multi-recipient pattern in the research
  file). Whether tam-ring wants that is Fred's unlock question, so
  this stays `consider`, not a decision.
- **Gateway inside the customer's network.** consider (P05). The
  optional Gateway brokers internal workloads to the SaaS control
  plane, so private resources are never exposed to reach the
  service. If tam-ring ever fetches from a remote vault, the same
  shape — a small local component doing the network work — keeps
  the secret's path short and policy-bound.
- **Dynamic, short-lived credentials over static secrets.**
  consider (P04). Akeyless generates per-use credentials for
  databases and cloud instead of storing long-lived ones. tam-ring
  already lives on refreshable OAuth tokens; the transferable part
  is preferring a fresh grant over handing out a durable secret.

## Things to avoid

- **SaaS-first custody.** Secrets operated on someone else's
  control plane conflict with Tamlinux's local, offline, old-hardware
  aims, whatever the fragment cryptography claims.
- **Accepting "zero-knowledge" on faith.** The DFC formulation is
  unusually precise, but with closed source it remains a vendor
  claim. tam-ring must only claim what its own readable code does.
- **A vault-server product scope.** KMS, PKI, dynamic-secret engines
  and RBAC at platform scale are a company, not a plan item in
  P01–P09.

## Where to look

- docs.akeyless.io/docs/dfc-overview.md: fragments, one-time derived
  keys, customer fragment.
- docs.akeyless.io/docs/zero-knowledge-architecture.md: the four
  boundary framing worth copying as a writing pattern.
- `linux-authorization-credential-programs-research-2026-12-19.md`,
  open questions 2–3: bus ownership and unlock model are Fred's;
  Akeyless is a comparator for wording, not an answer.
