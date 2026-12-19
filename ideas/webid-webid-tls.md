# Ideas from WebID / WebID-TLS

No public repo ceiling: WebID-TLS is a W3C Community Group Draft
Report, 05 March 2014, editor Henry Story et al.
(<https://www.w3.org/2005/Incubator/webid/spec/tls/>), read
2026-12-19. Later drafts live at w3c.github.io/WebID. The
dvcs.w3.org/hg/WebID source named in the CSV is superseded by the
GitHub location in the draft header.

## What it is

- **Project:** WebID (FOAF+SSL lineage), W3C WebID Incubator/
  Community Group.
- **Language and license:** specification (RDF/Turtle profiles, TLS
  client certificates). Licence verified in the draft header:
  (c) 2010-2014 Contributors, under the W3C Community Contributor
  License Agreement (CLA). Resolves the CSV "W3C CG terms (partial)"
  to the CLA as printed. Never a W3C Standard.
- **Scope:** an HTTPS URI denotes a person/agent. The agent hosts an
  RDF profile at that URI; a TLS client certificate's public key is
  matched against keys listed in the profile — no CA chain needed.
  The server fetches the profile, verifies the key binding, and
  grants access. Absorbed into Solid; Solid now uses Solid-OIDC
  instead (CSV).
- **Status:** historical draft; superseded in Solid by Solid-OIDC.

## Ideas worth taking

- **The identifier is a URL the user controls; no central registry.**
  consider (P04). Providers/RPs are discovered from the identifier
  itself (profile dereference), the same decentralization OpenID
  and Persona pursued. For tam-ring this is only relevant if Fred
  ever wants domain-discovered presets (Q4); the static preset
  table (P04) is the simpler default.
- **Public data separated from key material, by construction.**
  adopt (P02). The profile (public keys, names, links) is fetchable
  by anyone; the private key never leaves the client. This is the
  NSS cert/key split again, at Web scale: tam-ring metadata
  (account, scope, expiry) readable, secrets encrypted (P02).
- **Trust established by key continuity, not a CA hierarchy.**
  consider (P02). A self-signed cert is trusted because its public
  key appears in the profile at the WebID URI; changing keys means
  updating the profile. The honest local analogue: tam-ring's store
  is trusted because it is the user's file under their passphrase
  (P02), and tam-ring must say so plainly rather than implying CA-
  grade guarantees.
- **Authentication and profile are separable documents.** consider
  (P06). The Authentication Sequence sections stand alone from the
  RDF vocabulary. tam-ring similarly separates "prove/refresh"
  (P03/P04) from "describe" (`info --json`, P06) so tooling can read
  state without triggering credential use.

## Things to avoid

- **TLS client certificates as a consumer login mechanism.** reject.
  Browsers exposed certificate selection poorly, users could not
  manage certs/keys, and RPs faced profile-fetch latency and gaming.
  Certificate UX, not cryptography, killed WebID-TLS. tam-ring must
  not require users to handle raw keys/certs on a text VT (P08/P09
  prompts are the opposite design).
- **Mandatory RDF/Turtle parsing in the trust path.** reject.
  Every RP had to parse attacker-influenced RDF profiles; parser
  surface sat directly in front of authentication. tam-ring's P01
  config discipline (validate, refuse duplicates/fragments) is the
  deliberate opposite: small grammar, strict refusal.
- **Fetching identity documents at login time from arbitrary hosts.**
  reject. Server-side profile dereferencing created SSRF and
  availability coupling (user's host down = user locked out).
  tam-ring resolves everything local-first (P02); network happens
  only to the configured provider (P03/P04).
- **Treating an editor's/community draft as a standard.** reject.
  It never became a W3C Standard; building on draft churn (RDFa
  examples dropped between drafts, per the hg history) is how
  clients strand. tam-ring implements only finished RFCs for
  network protocols (P03/P04/P05).

## Where to look

- Draft header (status, CLA licence, editors, latest version link).
- "Authentication Sequence" and "Details" sections: client-cert
  presentation, profile fetch, key match.
- Terminology/profile sections: Turtle example profile to publish.
- Successor to read instead for new work: Solid-OIDC (WebID's
  descendant in Solid), plus the WebID 1.0 identity draft linked
  from the TLS draft.
