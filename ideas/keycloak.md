# Ideas from Keycloak

Checked against the source: Keycloak 26.8.3, commit dcb5aa6
(2026-12-19), read 2026-12-19. Licence read in `LICENSE.txt` at the
repo root; source read in the OIDC token manager named below.

## What it is

- **Project:** Keycloak, by Red Hat and the CNCF community
  (<https://github.com/keycloak/keycloak>).
- **Language and license:** Java on Quarkus, Apache-2.0 (verified in
  `LICENSE.txt`).
- **Scope:** a full server-side identity and access-management system:
  realms, OIDC/SAML providers, LDAP/AD federation, identity
  brokering, fine-grained authorization, and an admin console. It
  issues and validates tokens for other applications; it is not a
  client-side credential store.
- **Status:** active; latest release 26.8.3 (2026-12-15).

## Ideas worth taking

- **Offline tokens as an explicit, separately-scoped grant.** consider (P04, P05).
  Keycloak only mints a long-lived offline token when the client
  requested the `offline_access` scope (`offlineAccessScope` in
  `services/src/main/java/org/keycloak/protocol/oidc/TokenManager.java:1142`),
  and a refresh through an offline token re-checks that the offline
  session still exists and has not timed out (:183-197). For tam-ring
  the transferable part is making "may refresh unattended" a named,
  visible property of an account instead of an accident of holding a
  refresh token; whether tam-ring offers unattended refresh at all is
  Fred's open unlock-model question, so this stays consider.
- **Revalidate on every refresh, fail as `invalid_grant`.** adopt (P04).
  `TokenManager` refuses a refresh when the grant has been withdrawn
  ("Offline session invalid because offline access not granted
  anymore", :277) rather than minting anyway. tam-ring's renew path
  should likewise treat a provider `invalid_grant` on refresh as
  "login again", never as a transient error to retry silently.
- **Token lifetime is computed in one place.** consider (P01, P04).
  `getTokenExpiration` (:1174) takes realm, client, user session and
  the offline flag together, so short-lived access and long-lived
  offline expiry cannot drift apart. tam-ring already has
  `refresh_before_expiry` on the client side; the lesson is only to
  keep every lifetime decision in the config layer, not in callers.

## Things to avoid

- **Running an identity server.** Realms, a user database, and an
  admin console are the opposite of tam-ring's single-user local
  scope; Keycloak shows the boundary so tam-ring does not grow one.
- **The Java/Quarkus stack and its database.** Hundreds of megabytes
  before the first token; tam-ring is C17 with libtam.
- **Federation and brokering machinery.** LDAP/AD sync and
  identity-brokering exist to serve many organizations; a tam-ring
  preset (P04) is a config stanza, not a federation engine.

## Where to look

- `services/src/main/java/org/keycloak/protocol/oidc/TokenManager.java`:
  refresh validation, offline sessions, expiry computation.
- `LICENSE.txt`: Apache-2.0 verification.
- Upstream docs on the `offline_access` scope and token lifetimes,
  for the client-visible contract.
