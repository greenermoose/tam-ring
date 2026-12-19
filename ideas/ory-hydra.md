# Ideas from Ory Hydra

Checked against the source: Ory Hydra v26.2.0, commit 4174065
(2026-07-29), read 2026-12-19. Licence read in the root `LICENSE`;
source read in `consent/strategy_default.go`. Enterprise features
are not in this public tree (see Things to avoid).

## What it is

- **Project:** Ory Hydra, by Ory (<https://github.com/ory/hydra>).
- **Language and license:** Go, Apache-2.0 for this public tree
  (verified in the root `LICENSE`).
- **Scope:** a headless OAuth 2.0 / OpenID Connect server. It holds
  no user database and renders no login or consent screens: it
  redirects to the operator's own login/consent application, which
  answers through Hydra's APIs, and Hydra issues the tokens.
- **Status:** active, slower cadence; latest release v26.2.0
  (2026-03-20).

## Ideas worth taking

- **Token issuance, identity, and UI as three separate parts.** consider (P02, P03, P07).
  Hydra's `consent/strategy_default.go` forwards the authentication
  request to the operator's app (`forwardAuthenticationRequest`,
  :196), later verifies that app's answer (`verifyAuthentication`,
  :360), and only then mints tokens; consent is the same two-step
  (`requestConsent` :515, `forwardConsentRequest` :577,
  `verifyConsent` :625). tam-ring should keep the same seams: the
  store never draws a prompt, the prompt never sees a token, and a
  verifier-style handoff connects them. The exact local protocol is
  Fred's open IPC question, hence consider.
- **A verifier/code handoff instead of ambient trust.** consider (P03, P07).
  The external app receives a challenge (`login_challenge` /
  `consent_challenge`) and returns a verifier; Hydra trusts nothing
  it did not issue and expires what it did. tam-ring's own prompt
  process (P07, P09) can use the same discipline: a short-lived,
  single-use handle between requester, prompter and store, so a
  confused caller cannot replay an approval.
- **Headless by design, usable from a text console.** adopt (P03, P08).
  Because Hydra has no UI of its own, its flows work from any client
  that can answer the API — the same reason tam-ring's authorize
  must work from a VT over `ssh -L` and the device flow (P05), with
  the browser step treated as an explicit handoff, not the product.

## Things to avoid

- **Running Hydra (or wanting to).** It is a server other machines
  must reach; tam-ring is the local client of such servers, not one.
- **Unverified enterprise terms.** The CSV flagged enterprise
  features under a separate licence; this public tree carries only
  the Apache-2.0 root licence, and where the enterprise boundary
  sits inside current releases was not verified from primary sources
  for this note. Do not assume a feature read here is Apache-2.0.
- **The fosite OAuth2 framework stack.** Correct for a provider,
  far beyond a credential client.

## Where to look

- `consent/strategy_default.go`: `forwardAuthenticationRequest`,
  `verifyAuthentication`, `requestConsent`, `verifyConsent`.
- `oauth2/`: token issuance and introspection handlers.
- Root `LICENSE` (Apache-2.0) and the upstream "login and consent
  app" documentation for the challenge/verifier contract.
