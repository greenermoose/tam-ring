# Ideas from Dex

Checked against the source: Dex v2.46.1, commit 13e0653 (2026-12-16),
read 2026-12-19. Licence read in the root `LICENSE`; source read in
`connector/connector.go`.

## What it is

- **Project:** Dex, a CNCF Sandbox project originally from CoreOS
  (<https://github.com/dexidp/dex>).
- **Language and license:** Go, Apache-2.0 (verified in `LICENSE`).
- **Scope:** a federated OpenID Connect provider. It presents one
  OIDC frontend to applications and delegates identity to external
  connectors (LDAP, SAML, GitHub, and others). It deliberately holds
  no user database of its own.
- **Status:** active; latest release v2.46.1 (2026-10-21).

## Ideas worth taking

- **One local interface over many credential types.** consider (P04, P05).
  Dex's whole design is a shim: apps see one OIDC provider while the
  connector does the foreign work. Inverted for tam-ring, this is the
  preset idea — one local command shape (`access`, `renew`) over
  Google, Microsoft, device-flow and other providers, each preset a
  small adapter. The connector interface file is the pattern to
  copy, at tam-ring scale.
- **Capability interfaces instead of one fat interface.** adopt (P05).
  `connector/connector.go` defines `Connector` as an empty interface
  (:70) plus optional capability interfaces a connector may also
  implement: `PasswordConnector` (:102), `CallbackConnector` (:109),
  `SAMLConnector` (:135), and `RefreshConnector` (:153) whose
  `Refresh` can fail with `ErrUserRevoked` (:61) when upstream says
  the user is gone. tam-ring presets should likewise declare which
  flows they support (authorize, device, refresh) rather than
  pretending every provider has every flow.
- **No user store as a feature.** consider (P06). Dex keeps identity
  at the connector and holds only sessions and tokens itself. That
  separation — store, policy and prompt as different parts — is the
  shape tam-ring should keep whether or not Dex's server ever runs
  nearby.

## Things to avoid

- **A server in the loop.** Dex is a network service applications
  must reach; tam-ring runs on the user's machine and must work
  offline from any provider between calls.
- **Kubernetes-shaped deployment.** CRD storage and cluster config
  are answers to questions a single-user workstation never asks.
- **Treating connector breadth as the goal.** Twenty connectors are
  twenty maintenance surfaces; tam-ring needs the few providers its
  presets name.

## Where to look

- `connector/connector.go`: the capability-interface pattern,
  `ErrUserRevoked`, refresh semantics.
- `connector/`: one directory per connector, to see how small each
  adapter stays.
- `README.md`: the federated-provider positioning and limits.
