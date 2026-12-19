# Ideas from CyberArk Conjur

Checked against the source: Conjur v1.27.0 tag (`app/models/secret.rb`,
`app/domain/authentication/authn_jwt/authn_jwt.rb`, README License section)
and `LICENSE.md` at HEAD, read 2026-12-19.

## What it is

- **Project:** Conjur (open-source server from CyberArk),
  <https://github.com/cyberark/conjur>: machine-identity secrets server.
- **Language and license:** Ruby server (Go clients elsewhere in the suite).
  **Split verified in-repo:** server code is **LGPL-3.0** ("The Conjur server
  (as in, the code within this repository) is licensed under … GNU LGPL
  v3.0"; `LICENSE.md` is the LGPL-3.0 text) and API clients/extensions are
  Apache-2.0; commercial licences also sold. CSV row resolved.
- **Scope:** MAML — a declarative, policy-as-code RBAC language defining
  hosts/roles/privileges/metadata — plus a REST service for identity
  lifecycle, secret storage, and a "sophisticated permission model"
  (README). Pluggable authenticators (JWT verified at
  `app/domain/authentication/authn_jwt/`) and rotators for stored secrets.
- **Status:** active, smaller community than Vault (CSV); README now also
  points users toward migrating to CyberArk Secrets Manager Self-Hosted, so
  treat the OSS server's long-term centre of gravity as vendor-held.
  Principal developer: CyberArk.

## Ideas worth taking

- **Policy-as-code, in a readable declarative file.** consider (P01/P06).
  MAML policies are reviewed, diffed and versioned like code, and they grant
  *roles* rights over *resources* instead of scattering ACLs through apps.
  tam-ring's analogue is its config being the whole, inspectable policy:
  who (account/app) may fetch what (set), where. No custom language needed —
  the lesson is declarative-and-diffable, not MAML itself.
- **Machine identity first: hosts are principals.** consider (P07/P08,
  dependent on agent questions). Conjur's core principal is the workload/
  host, authenticated by platform-bound authenticators (JWT/K8s/cloud),
  then granted secrets. Mirrors SPIRE's attestation idea from the server
  side; for tam-ring it bears only on Fred's prompt/agent identity questions.
- **Rotation as a property of the secret record.** consider (P06).
  `app/models/secret.rb`: `scheduled_rotations`, `update_expiration`,
  `current_values` — a stored secret knows its next rotation and expiry, and
  asking for the current value is one call. tam-ring stores should likewise
  carry per-item expiry/rotation *metadata* (visible without unlocking the
  values) even where rotation means OAuth refresh.
- **Variable values encrypted at rest, metadata separate.** consider (P02,
  dependent on format decision). class comment: "An encrypted secure value"
  (`Secret < Sequel::Model`) — the value column is ciphertext; the resource
  graph around it is queryable. That separation (inspectable names, sealed
  values) is the survey's metadata/secret split, endorsing tam-ring's
  direction without picking its crypto.

## Things to avoid

- **The Ruby/Rails server + Postgres.** Database-backed identity/secrets
  service with Docker/Kubernetes deployment docs: infrastructure, not a
  desktop session component. Same cut as Vault/OpenBao.
- **Enterprise PAM gravity.** Conjur sits inside CyberArk's privileged-access
  product line; the README's migration pointer shows where the vendor wants
  users. Comparator only.
- **A new policy language.** MAML's power comes with learning, tooling and
  server-side enforcement tam-ring does not have. Declarative config files
  tam-ring already parses are enough.
- **Permission-model maximalism.** "Sophisticated" RBAC over roles/resources/
  privileges is right for a fleet of machines; for one user's desktop it
  becomes config nobody can audit at a glance — the opposite of tam-ring's
  visible-identity lesson.

## Where to look

- `app/models/secret.rb`: `scheduled_rotations`, `update_expiration`,
  `current_values`, encrypted-value model.
- `app/domain/authentication/authn_jwt/authn_jwt.rb`: JWT authenticator pattern.
- `README.md`: MAML, REST service, authenticators/rotators sections; the
  License section quoted above.
- `LICENSE.md`: LGPL-3.0 text (server). Clients: Apache-2.0 per README.
