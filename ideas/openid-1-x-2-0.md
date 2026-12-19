# Ideas from OpenID 1.x / 2.0

No public repo / proprietary ceiling: this is a specification, not
a program. Deep = the primary spec text (OpenID Authentication 2.0,
Final, 2007-12-05, <https://openid.net/specs/openid-authentication-2_0.html>),
read 2026-12-19. No licence file exists (open specification);
printable spec terms unresolved beyond "Final" publication by the
OpenID Foundation — carried as unresolved in the submission.

## What it is

- **Project:** OpenID 1.x/2.0, originated by Brad Fitzpatrick;
  maintained by the OpenID Foundation.
- **Language and license:** protocol over HTTP/HTML/XML; no code,
  no licence file to verify. Status: dead as a login system; 2.0
  Final 2007-12-05, superseded by OpenID Connect; Google shut its
  OpenID 2.0 provider down in 2015 (CSV verification note).
- **Scope:** a user types a URL identifier; the relying party (RP)
  fetches it, discovers the provider via HTML/linkrel or XRDS
  (`openid.server`/`openid.delegate`), redirects the user there,
  and verifies a signed assertion (HMAC-SHA1/SHA-256 or RSA-SHA1/
  SHA-256 associations, §6, §8) on return, checking `return_to`
  against the realm (§9.2, §11.1) and the nonce (§11.3).

## Ideas worth taking

- **Discovery from a known identifier is a real mechanism.** consider
  (P04). `/.well-known` fetched over HTTPS, with delegation capped
  and loops detected (§7.3), is how OIDC discovery and WebFinger
  still work. If tam-ring presets ever resolve a provider from a
  domain instead of a static table, this is the shape; the *preset
  table* (oama's google/microsoft) is simpler and probably enough.
- **Check `return_to` is inside the realm before trusting anything.**
  adopt (P03/P04). §11.1 verification is the ancestor of OAuth2
  redirect-URI exact matching. tam-ring's loopback callback (P03)
  already embodies it; the spec text is the citation for why the
  check is mandatory, not decorative.
- **Nonce/replay checks as an explicit verification step.** adopt
  (P03). §11.3 requires the RP to reject reused nonces; OAuth2
  `state`+PKCE is the modern form. Same verdict as oama/P03.
- **Realm-scoped trust the user can see.** consider (P03). The RP
  declares a realm and the provider UI shows it (§9.2, §15.3 user-
  interface considerations). A tam-ring authorize prompt that names
  the requesting program and scope (research lesson 3) borrows this
  honestly: show who asks, never claim the prompt is a boundary.

## Things to avoid

- **URL-as-identity typed by the user.** reject. Asking people to
  type/paste their identity URL failed on UX and phishing: users
  could not tell a real provider page from a lookalike, and §15.3
  already worried about it in 2007. tam-ring identifiers come from
  config/presets, never from free-text the user must judge.
- **HTML/XRDS discovery over plain HTTP for the identifier page.**
  reject. §15.4 itself flags HTTP identifiers as weak; discovery
  that trusts an unauthenticated page handing you to an opaque
  provider is the phish-enabler. Any tam-ring discovery is HTTPS-
  only with exact host matching.
- **Attribute Exchange ambitions in the authentication core.**
  reject. AX/SREG profile data (§12 extensions) bloated RPs for
  email addresses they could get from the assertion. tam-ring keeps
  identity claims minimal (sub/email for `login_hint` only, P03).
- **Reviving association crypto.** reject. DH association sessions
  (§8) solved a 2007 transport-trust problem that TLS now solves
  better. No custom key exchange in tam-ring (P02).

## Where to look

- §7 Initiation and Discovery (identifier normalization, XRDS,
  delegation limits); §11 Verifying Assertions (return_to, nonce,
  signatures); §15 Security Considerations (user-agent and phishing
  warnings written before the failure was obvious).
- `openid.net/specs/openid-authentication-2_0.html` (primary text,
  read 2026-12-19). OpenID Connect Core supersedes it — read that
  for anything actionable.
