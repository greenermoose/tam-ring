# Ideas from Casdoor

Checked against the source: Casdoor v4.37.0, commit 549345e
(2026-12-19), read 2026-12-19. Licence read in the root `LICENSE`;
source read in `object/token.go`.

## What it is

- **Project:** Casdoor, by the Casdoor/Casbin project
  (<https://github.com/casdoor/casdoor>).
- **Language and license:** Go with a React (TypeScript) console,
  Apache-2.0 (verified in `LICENSE`).
- **Scope:** an all-in-one IAM server — OIDC, SAML, CAS, LDAP,
  RADIUS and SCIM in one binary, a long catalogue of social login
  providers, MFA/passkeys, and a web admin console. Its stated
  strategy is breadth: every protocol and provider, one product.
- **Status:** active; latest release v4.37.0 (2026-12-12).

## Ideas worth taking

- **Store token hashes, look up by hash.** consider (P02, P04).
  `object/token.go` never needs the raw token to find it:
  `getTokenHash` (:259) and `popularHashes` (:268) index token
  records by digest, and lookups such as `GetTokenByAccessToken`
  (:136) and `GetTokenByRefreshToken` (:186) hash the presented
  value first. tam-ring is the token *holder*, so the direct copy
  does not apply — but any tam-ring-side index, cache key or log
  line that references a token should reference its digest, never
  the secret. (Whether tam-ring's own store needs lookup-by-token at
  all is a format question for P02, hence consider.)
- **Authorization codes are claimed exactly once.** consider (P03).
  `claimAuthorizationCode` (:238) and `updateUsedByCode` (:229) mark
  a code used atomically on exchange. The client-side mirror: the
  PKCE verifier and `state` in tam-ring's callback (P03) must be
  single-use and discarded after one exchange attempt, not left
  reusable within the listener's lifetime.
- **The provider catalogue as a checklist.** reject as scope, kept
  as a survey list. Casdoor's provider/method catalogue is a useful
  enumeration of credential types a user may already hold elsewhere
  (social OAuth, enterprise SAML, hardware keys). tam-ring should
  borrow the checklist when choosing P04 presets, not the breadth.

## Things to avoid

- **Breadth as architecture.** One binary speaking every protocol
  carries every protocol's maintenance and attack surface; tam-ring
  chooses few presets and keeps each small (P04).
- **The web console and server deployment.** Out of scope; tam-ring
  is a local tool with a config file.
- **Server-side session/token factories.** Casdoor mints and stores
  tokens for many tenants; tam-ring holds one user's client-side
  grants. The related storage ideas above transfer, the factory
  does not.

## Where to look

- `object/token.go`: token hashing (`getTokenHash`), lookup by
  hashed token, single-use code claim.
- `routers/` and `controllers/`: how providers are wired (the
  breadth to avoid, and the catalogue to mine).
- Root `LICENSE`: Apache-2.0 verification.
