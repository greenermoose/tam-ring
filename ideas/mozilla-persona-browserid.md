# Ideas from Mozilla Persona / BrowserID

Checked against the source: Persona server, commit 59827a4
(2016-03-05), read 2026-12-19, from
<https://github.com/mozilla/persona>. The CSV "no public repo /
language+licence partial" flags are resolved: a public archive
exists and `LICENSE` is MPL-2.0.

## What it is

- **Project:** Mozilla Persona, by the Mozilla Identity team;
  protocol specs in companion repo mozilla/id-specs (README link).
- **Language and license:** JavaScript (Node.js server,
  browser include.js). Licence verified: `LICENSE` states MPL-2.0
  ("This Source Code Form is subject to Mozilla Public License v2.0").
- **Scope:** email address as identifier. A primary IdP publishes
  `/.well-known/browserid` (public key, authentication and
  provisioning URLs, or an `authority` delegation) and issues short-
  lived certificates over browser-generated keypairs
  (`docs/PRIMARY_PROTOCOL.md` §3); Mozilla's fallback IdP and a
  stateless verifier (`lib/verifier/certassertion.js`) served users
  without a primary. The browser mediated via `navigator.id`.
- **Status:** dead. Launched 2011 as BrowserID; Mozilla shut
  persona.org services 2016-11-30 for low usage; HEAD is 2016-03-05.

## Ideas worth taking

- **Browser-mediated, keypair-based assertions: the RP never sees a
  password or a long-lived secret.** consider (P03). The primary
  signs a certificate over the user's ephemeral public key; the RP
  verifies the chain offline (§3 of PRIMARY_PROTOCOL.md, `lib/keysigner/ca.js`).
  tam-ring's analogue is already P03's PKCE loopback: prove control
  without handing the provider a reusable secret. The certificate
  machinery itself does not transfer to a local token holder.
- **Well-known discovery document with explicit delegation.** consider
  (P04). `/.well-known/browserid` with `public-key`/`authentication`/
  `provisioning`, an `authority` delegate, loop/redirect limits, and
  ≥6h cache guidance (§3.2–3.3). If tam-ring presets ever do domain
  discovery (see OpenID note), this simpler JSON shape — not XRDS —
  is the model; P04 static presets remain plan A.
- **A standalone, stateless verifier anyone can run.** adopt (P06).
  `README.md`: the remote verification service is "stateless ...
  easy to run locally". Verification that needs no account and no
  network call home is the right instinct for tam-ring's own checks
  (P06 `info --json`): validate locally, degrade honestly offline.
- **Privacy by design in the protocol, stated as requirements.**
  consider (P03). No central tracking of which RP a user visits was
  a design goal the IdP could not quietly break. tam-ring can
  promise the local equivalent: no telemetry, hooks (P06) are
  user-chosen commands, and error output goes to the caller's stderr.

## Things to avoid

- **Depending on relying-party adoption by browsers and sites.**
  reject as a strategy. Persona died of low usage despite sound
  crypto and Mozilla backing (shut 2016-11-30): `navigator.id`
  needed every site to opt in. tam-ring must work with the tools
  already on the machine (mail, git, curl) via stdout/helper
  protocols (P04/P05), not ask the world to adopt a new login.
- **Email-as-identifier with user-managed keypairs in the browser.**
  reject. Provisioning flows (§3) put certificate/key management on
  end users in a web UI; browsers never shipped native support, so
  the fallback IdP became a de facto central authority — the thing
  the design existed to avoid.
- **A hosted fallback identity service.** reject. Running
  login.persona.org made Mozilla a single point of failure and of
  shutdown. tam-ring holds tokens locally (P02); no hosted component.
- **Node.js server stack for a local utility.** reject. The
  relevant artifacts are the protocol doc and the verifier logic,
  not `lib/wsapi`, `lib/db` or the npm tree.

## Where to look

- `docs/PRIMARY_PROTOCOL.md`: well-known document, delegation,
  certificate provisioning (the spec in one file).
- `lib/verifier/certassertion.js`, `lib/keysigner/ca.js`:
  assertion verification and certificate issuance.
- `README.md`: the four-component split (fallback IdP, verifier,
  include.js, samples); `LICENSE`: MPL-2.0.
- Shutdown record: Mozilla wiki/Bugzilla decommission notices
  (CSV sources) for the 2016-11-30 date.
