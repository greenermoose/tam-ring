# Ideas from OAuth 1.0 / 1.0a

No public repo ceiling: OAuth 1.0a is specified by RFC 5849
(Informational, April 2010,
<https://www.rfc-editor.org/rfc/rfc5849.txt>), read 2026-12-19.
RFC text is IETF Trust copyright; code extracted from the RFC
carries Simplified BSD terms (RFC 5849 Copyright Notice). Origin
attribution (Cook/Messina/Recordon era) stays partial per CSV.

## What it is

- **Project:** OAuth 1.0, revised as 1.0a; editors Eran Hammer-Lahav
  et al.; documented as RFC 5849 (2010).
- **Language and license:** protocol; "many libraries". RFC
  publication terms above; no single licence to adopt.
- **Scope:** three-legged delegated authorization without password
  sharing: temporary (request) credentials (§2.1), resource-owner
  authorization via user-agent redirection (§2.2), token credentials
  (§2.3), then every request signed with HMAC-SHA1, RSA-SHA1 or
  PLAINTEXT (§3.4) over a canonical signature base string (§3.4.1),
  with nonce + timestamp (§3.3).
- **Status:** historical; largely replaced by OAuth 2.0/OIDC/Google
  ended OAuth 1.0 support in 2015 (CSV). Still seen in read-only
  APIs (e.g. some photo/print APIs) where tam-ring could meet it as
  a *client* only if Fred asks.

## Ideas worth taking

- **Sender-constrained requests: the signature binds caller, request
  and token.** consider (P04). §3.4 signature base string covers
  method, URL, parameters and `oauth_token`; a stolen token alone
  does not authorize arbitrary requests. OAuth2 bearer tokens
  dropped this. tam-ring is a token *holder*, so this matters only
  if a provider still demands OAuth 1.0a signing (a preset, P04) or
  if tam-ring ever issues tokens to local apps (Q4) — consider.
- **1.0a's `oauth_verifier`: a one-time code fixes session fixation.**
  adopt (P03). §2.2: in 1.0 the request-token secret travelled
  through the browser redirect, letting an attacker fixate a
  session; 1.0a added a verifier the user carries back separately.
  The transferable principle — the callback must prove the same
  browser/user who started the flow — is exactly PKCE+state in P03.
- **Canonicalization written down to the byte.** adopt (P01/P04).
  §3.4.1 and §3.6 define percent-encoding and parameter sorting
  precisely because two implementations must produce identical base
  strings. tam-ring's config/token serialization (P01/P02) should
  likewise be byte-specified where another program must parse it.
- **Nonce + timestamp windows stated as verifier duties.** adopt
  (P04). §3.2/§3.3 spell out server-side checks (nonce uniqueness,
  timestamp tolerance). Client-side, tam-ring's analogue is never
  reusing a PKCE verifier/state (P03).

## Things to avoid

- **PLAINTEXT signature method.** reject (§3.4.4). Sending the
  shared secret as the "signature" over anything but TLS is a
  password on the wire. tam-ring must never offer a no-crypto mode
  of any protocol it speaks.
- **Three-legged dance as the default shape.** reject. Temp
  credentials, callback confirmation and out-of-band verifier
  handling (§2) is high-friction. OAuth2/OIDC + PKCE (P03) and
  device flow (P05) cover tam-ring's flows with fewer round trips.
- **HMAC/RSA-SHA1 as new choices.** reject for new work. SHA-1
  signatures are legacy interoperability only; new tam-ring crypto
  follows P02 (modern AEAD/KDF via gpg/age/libtam), not RFC 5849 §3.4.
- **Signature base string complexity as a user-facing feature.**
  reject. Percent-encoding bugs were the top OAuth 1.0 interop
  failure. If tam-ring signs anything (P04 preset), it does so
  silently and tests against published vectors — never exposes
  canonicalization knobs in config (P01).

## Where to look

- RFC 5849 §2 (flow + verifier), §3.4–3.6 (signing), §4 (security
  considerations, incl. spoofing/proxying warnings).
- For the modern direction: RFC 7636 (PKCE), RFC 8628 (device flow),
  OpenID Connect Core — the protocols P03/P05 actually implement.
