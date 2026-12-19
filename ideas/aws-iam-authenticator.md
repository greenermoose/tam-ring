# Ideas from aws-iam-authenticator

Checked against the source: kubernetes-sigs/aws-iam-authenticator
`master` branch, commit ec33980 (2026-12-04), read 2026-12-19.
Licence verified in source: Apache-2.0, per the header of
`pkg/token/token.go` ("Licensed under the Apache License, Version
2.0") and the repository licence record.

## What it is

- **Project:** AWS IAM Authenticator for Kubernetes, by Kubernetes
  SIGs (originated at Heptio; maintained by Heptio and Amazon EKS
  OSS engineers) (<https://github.com/kubernetes-sigs/aws-iam-authenticator>).
- **Language and license:** Go, Apache-2.0.
- **Scope:** not OAuth at all. Client mode (`aws-iam-authenticator
  token -i <cluster-id>`) mints a short-lived token by signing an
  AWS STS `GetCallerIdentity` request (SigV4 presigned URL) with
  the user's existing IAM credentials and prints it for kubectl
  as an `ExecCredential`. Server mode runs as a webhook beside the
  API server, verifies the signature against STS, and maps the
  caller ARN to Kubernetes user/groups via `mapRoles`/`mapUsers`.
- **Status:** active (0.7.x series).

## Ideas worth taking

- **Audience-bound, short-lived, signed tokens as the preferred
  shape.** consider (P04). The token is `k8s-aws-v1.` plus
  base64url of a presigned STS URL carrying the cluster ID in the
  `x-k8s-aws-id` header; it expires in 15 minutes
  (`presignedURLExpiration` in `pkg/token/token.go`) and proves
  possession of IAM credentials without minting a new long-lived
  secret. Where tam-ring's targets allow a signed-request token
  instead of a stored refresh token, this is the shape to prefer;
  where they require OAuth, it is the comparison that keeps
  tam-ring honest about lifetime and audience.
- **One authenticator, client and server modes, same token.**
  adopt (P04). The client mints; the server verifies; neither
  side invents a second credential format. tam-ring's P04
  equivalents (mint/refresh on one side, verify nothing on the
  other) should keep one output shape for the same reason.
- **Identity canonicalization spelled out.** adopt (P04).
  `CanonicalARN` converts STS assumed-role ARNs to IAM role ARNs
  in code, with the trust caveat about session names written
  next to it in the `Identity` struct docs. Mapping a provider
  identity to a local identity is always a security decision;
  this project shows it in the open, field by field.
- **Fail closed with metrics.** adopt (P06). Verification failures
  increment Prometheus counters and return errors; there is no
  "accept and log" path. tam-ring's error surfaces (exit statuses,
  P06 hooks) should keep the same bias.

## Things to avoid

- **Treating this as an OAuth reference.** It is a SigV4
  presigning trick specific to AWS STS and EKS conventions
  (cluster ID header, ARN mapping ConfigMap). The transferable
  part is lifetime/audience discipline, not the protocol.
- **Server-mode deployment weight.** Running a webhook DaemonSet
  with host networking is cluster infrastructure. tam-ring is a
  per-user tool; nothing here needs a server half.
- **The 60-second legacy parameter.** `requestPresignParam = 60`
  is kept only because old verifiers checked it; the comment in
  `pkg/token/token.go` says so. tam-ring should not grow
  compatibility parameters whose only justification is a retired
  verifier — if one is needed, name the retirement condition.

## Where to look

- `pkg/token/token.go`: token generation (presign, cluster-ID
  header, 15-minute expiry), `Verify`, `Identity` and ARN
  canonicalization, the legacy-parameter comment.
- `pkg/arn/`: ARN parsing used by canonicalization.
- `deploy/example.yaml`: server-mode ConfigMap shape (role/user
  mapping) — read as policy format, not as something to run.
- `README.md`: "How does it work?", cluster ID, troubleshooting.
