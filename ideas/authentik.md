# Ideas from authentik

Checked against the source: authentik version/2026.11.1, commit
e3adcab (2026-12-19), read 2026-12-19. Licence read in the root
`LICENSE` and in `authentik/enterprise/LICENSE`; source read in
`authentik/flows/models.py`.

## What it is

- **Project:** authentik, by Jens Langhammer and contributors
  (<https://github.com/goauthentik/authentik>).
- **Language and license:** Python, Go and TypeScript. MIT for the
  core (verified in `LICENSE`: "Permission is hereby granted…"),
  with two carve-outs in the same file: `authentik/enterprise/` is
  under a separate Enterprise Edition licence, and `website/` is
  CC BY-SA 4.0. The enterprise licence itself (read separately)
  restricts production use without a subscription agreement.
- **Scope:** a full identity provider whose login, enrollment and
  recovery screens are assembled from ordered, policy-bound stages;
  OIDC/SAML/LDAP/RADIUS providers and proxy outposts for apps that
  have no SSO of their own.
- **Status:** active; latest release version/2026.11.1 (2026-12-17).

## Ideas worth taking

- **Flows as ordered data, not code paths.** consider (P06, P09).
  In `authentik/flows/models.py`, a `Flow` (:137) owns stages through
  `FlowStageBinding` rows with an explicit `order` field (:292) and
  optional policies; `Stage.get_view` (:95) resolves each stage to
  its view. Login, enrollment and recovery are the same machinery
  with different stage lists. The miniature version for tam-ring: an
  unlock/recovery experience described as an ordered list of steps
  (identify, authenticate, confirm) rather than scattered prompts.
  Whether tam-ring needs a flow engine at all depends on Fred's open
  unlock and recovery questions, hence consider.
- **In-memory stages for flows built on the fly.** consider (P09).
  `in_memory_stage` (:121) constructs a stage object without storing
  it, so code can compose a one-off flow (for example a confirmation
  step) without persisting configuration. tam-ring's pinentry/askpass
  prompts (P09) are exactly such one-off compositions.
- **A stage can report what it cannot do.** consider (P03). The
  `FlowDeniedAction` and authentication-requirement enums (:34-62)
  make "this flow may not proceed" a typed outcome. tam-ring's
  prompts should likewise distinguish cancel, deny and unavailable.

## Things to avoid

- **The enterprise directory and its licence.** Anything under
  `authentik/enterprise/` is subscription-licensed; the split in the
  root `LICENSE` is easy to miss, which is itself the warning.
- **Database-grown configuration.** authentik flows live in a
  database behind an admin UI. tam-ring's config is a file the user
  can read and diff (P01); tampering with a live flow store is not
  portable to that model.
- **The full IdP.** authentik is a server product with outposts and
  providers; running one is outside tam-ring's scope.

## Where to look

- `authentik/flows/models.py`: `Flow`, `FlowStageBinding.order`,
  `Stage.get_view`, `in_memory_stage`.
- `authentik/flows/stage.py`: the stage view contract referenced by
  the models.
- Root `LICENSE` and `authentik/enterprise/LICENSE`: the licence
  split, verified 2026-12-19.
