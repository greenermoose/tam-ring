# Ideas from Logto

Checked against the source: Logto v1.47.0, commit 3e2f845
(2026-12-19), read 2026-12-19. Licence read in the root `LICENSE`;
source read in `packages/core/src/routes/interaction/index.ts`.

## What it is

- **Project:** Logto, by Logto (Silverhand)
  (<https://github.com/logto-io/logto>).
- **Language and license:** TypeScript, Mozilla Public License 2.0
  (verified in the root `LICENSE` — file-level copyleft: MPL-covered
  files stay MPL when modified, without infecting the whole work).
- **Scope:** a customer-identity (CIAM) provider on OIDC/OAuth 2.1
  with organizations, RBAC, a polished hosted sign-in experience,
  and SDKs for applications. Server product; the transferable part
  is interaction design, not hosting.
- **Status:** active; latest release v1.47.0 (2026-12-07).

## Ideas worth taking

- **An interaction is an explicit object with a lifecycle.** consider (P03, P09).
  `packages/core/src/routes/interaction/index.ts` defines
  `interactionRoutes` (:51) that create an interaction (`router.put`,
  :64), submit steps into it (`submitInteraction`, imported :17),
  and delete it (`router.delete`, :119) — the pending sign-in is a
  named, expiring thing, not ambient session state. tam-ring's
  authorize (P03) and prompt (P09) flows have the same shape: a
  pending request with steps, an expiry, and a cancel path. Adopt
  the object discipline; the HTTP plumbing does not transfer.
- **Validate the experience declaratively.** consider (P09). The
  interaction routes import sign-in-experience validation
  (`sign-in-experience-validation.js`, :36): what the user may be
  asked is checked against a declared configuration before the flow
  starts. tam-ring's P01 validation is the local form — refuse a
  prompt configuration that asks for a secret it cannot protect,
  before prompting.
- **MPL-2.0 as a middle licensing option.** consider (P01 licensing notes only).
  Logto files are MPL-2.0 (verified): modifying a covered file keeps
  it MPL, linking is unencumbered. Noted for the record if tam-ring
  ever weighs licence choices for contributed components; no action
  implied.

## Things to avoid

- **A hosted CIAM server.** Organizations, RBAC tenancy and hosted
  sign-in are product surface tam-ring deliberately lacks.
- **SDK-first design.** Logto's centre of gravity is application
  SDKs; tam-ring's consumers are command-line tools and mail clients
  speaking stdout, files and D-Bus (P05), not embedded SDKs.
- **TypeScript/Node weight.** No argument for it in a C17 + libtam
  program; ideas only.

## Where to look

- `packages/core/src/routes/interaction/index.ts`: interaction
  lifecycle (create, submit, delete) and experience validation.
- `packages/core/src/routes/interaction/actions/`: the step handlers
  (`submit-interaction.js` imported at :17).
- Root `LICENSE`: MPL-2.0 text, verified 2026-12-19.
