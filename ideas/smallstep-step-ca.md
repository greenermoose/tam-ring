# Ideas from smallstep step-ca

Checked against the source: step-ca v0.31.0 tag (`authority/provisioners.go`,
`authority/tls.go`, `ca/ca.go`, `authority/provisioner/{oidc,acme,aws}.go`
existence) and `LICENSE` at HEAD, read 2026-12-19.

## What it is

- **Project:** step-ca, by Smallstep Labs,
  <https://github.com/smallstep/certificates>: "an online certificate
  authority for secure, automated certificate management for DevOps".
- **Language and license:** Go. **Apache-2.0 verified in `LICENSE`** at HEAD
  for the open-source server; the README's commercial comparison (multiple
  CAs, OCSP/CRL at scale, SCEP/NDES, MDM enrollment, HSM keys) is a separate
  paid product, and the CSV "Pro commercial" split stands as stated there.
- **Scope:** private online CA issuing X.509 TLS and SSH certificates
  (short-lived, renewable), an ACME server, templates, and **provisioners** —
  enrollment gateways (OIDC/SSO, cloud instance identity, JWK, ACME, webhook)
  that decide *who may ask for a cert* and stamp identity onto it.
- **Status:** active (v0.31.0 latest release at check time). Principal
  developer: Smallstep Labs.

## Ideas worth taking

- **Provisioners: enrollment policy as named, composable gateways.** consider
  (P03/P05, dependent on any CA/client-emission scope Fred approves).
  `authority/provisioners.go`: `LoadProvisionerByToken`, `LoadProvisionerByID/Name`,
  `StoreProvisioner`/`UpdateProvisioner`/`RemoveProvisioner`, and
  `ProvisionerToCertificates`/`ProvisionerToLinkedca` (the config⇄runtime seam).
  The idea: identity proof, authorization, and template are separate,
  swappable pieces — the same separation tam-ring presets need (proof =
  login flow, authorization = scope/audience, template = what gets printed).
- **Short lifetimes + renewal as the default posture.** consider (P04).
  `authority/tls.go`: `SignWithContext`, `RenewContext`/`Rekey`, `Revoke`,
  `GetCertificateRevocationList`. Certificates are issued for hours/days and
  renewed by the holder; revocation lists exist but are a backstop. Mirrors
  the lease discipline in hashicorp-vault.md without a lease server.
- **One-time enrollment tokens bound to a provisioner.** consider (P03).
  `NewTokenContext`/`TokenFromContext` carry the enrollment JWT through the
  request; claims validation (`ValidateClaims`, provisioner durations) bounds
  what a token can mint. tam-ring analogue: any enrollment/bootstrap token
  (first-run pairing for the console agent, P08) should be single-purpose,
  short-lived, and audience-bound — never a standing master secret.
- **Enriching webhooks at issuance.** consider (P06). `callEnrichingWebhooksX509`
  lets a provisioner consult an external service at sign time (attestation
  data in, decision out). tam-ring's hook surface (notify/event commands,
  pizauth pattern) is the desktop version: hooks observe/decide, core stays small.

## Things to avoid

- **Running a CA by default.** Key custody, root/intermediate ceremony,
  template mistakes that mint wrong identities: a CA is an operational
  commitment larger than tam-ring itself (survey says the same). If Fred
  ever wants LAN certs, step-ca beside tam-ring — not inside it.
- **The paid-tier roadmap as scope.** Multi-CA, SCEP/NDES, MDM, HSM-backed
  keys (README comparison) are enterprise PKI programmes. None belongs in a
  per-user desktop holder.
- **Template power without guardrails.** step-ca templates can stamp almost
  anything onto a cert. tam-ring's output templates (if any) must be a
  closed list, or a config typo becomes a credential forgery.

## Where to look

- `authority/provisioners.go`: provisioner CRUD, token→provisioner loading,
  `ValidateClaims`/`ValidateDurations`, linkedca conversions.
- `authority/tls.go`: `SignWithContext`, `RenewContext`, `Revoke`,
  CRL generation, enriching webhooks.
- `authority/provisioner/`: `oidc.go`, `acme.go`, `aws.go` (pattern per gateway).
- `ca/ca.go`: server wiring. `README.md`: features + honest commercial split.
