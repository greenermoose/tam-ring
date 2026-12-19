# Ideas from Ory Kratos

Checked against the source: Ory Kratos v26.2.0, commit b86338d
(2026-07-29), read 2026-12-19. Licence read in the root `LICENSE`;
source read in `selfservice/flow/login/handler.go`; the identity
schema claim is from the repo `README.md` ("Identity schemas and
traits"). Enterprise features are not in this public tree.

## What it is

- **Project:** Ory Kratos, by Ory (<https://github.com/ory/kratos>).
- **Language and license:** Go, Apache-2.0 for this public tree
  (verified in the root `LICENSE`; see the enterprise caution below).
- **Scope:** a headless identity-management server: registration,
  login, recovery and verification run as self-service *flows* over
  APIs, while the operator's own frontend renders the screens.
  Identities are records shaped by operator-supplied JSON schemas.
- **Status:** active, slower cadence; latest release v26.2.0
  (2026-03-20).

## Ideas worth taking

- **Every user journey is a named flow object.** consider (P06, P09).
  `selfservice/flow/login/handler.go` creates flows with
  `NewLoginFlow` (:148) and options such as `WithFlowReturnTo`
  (:110) and `WithLoginChallenge` (:142); a flow carries its own
  state, errors and expiry instead of hiding them in session
  globals. tam-ring's unlock, recovery and re-authentication
  experiences (P06, P09) should be equally explicit objects: what
  step, what failed, what remains. Exact prompts are Fred's open
  unlock-model question, hence consider.
- **Schema-shaped identity records.** consider (P02, P04). Kratos
  validates identity traits against a JSON schema the operator
  owns, rather than hard-coding fields. The client-side echo for
  tam-ring: account records (P04 presets) should be validated
  against a declared shape in P01, so a provider field cannot
  silently become a second, hidden config dialect.
- **Recovery and verification as first-class flows, not afterthoughts.** consider (P06).
  Kratos treats "prove you own this address again" as a designed
  flow with the same machinery as login. For tam-ring the lesson is
  to design the lost-passphrase path (recovery behaviour, named
  plainly) when the store is built (P02/P06), not after a user is
  locked out of their own tokens.

## Things to avoid

- **A hosted identity database.** Kratos stores identities on a
  server; tam-ring stores one user's tokens on their machine. Skip
  the server, keep the flow discipline.
- **Unverified enterprise terms.** As with Hydra, the public tree's
  root licence is Apache-2.0 but the CSV flagged SAML/SCIM/
  organization features as enterprise; that boundary was not verified
  from primary sources here. Do not assume a feature read here is
  Apache-2.0.
- **Schema machinery at tam-ring scale.** Full JSON-Schema identity
  validation is server-grade; tam-ring needs declared account shapes
  in its own config validator (P01), not a schema service.

## Where to look

- `selfservice/flow/login/handler.go`: `NewLoginFlow`, flow options.
- `selfservice/flow/`: the recovery and verification flows beside login.
- `README.md`: the identity-schema positioning; root `LICENSE` for
  the public-tree licence.
