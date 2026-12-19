# Ideas from FIDO U2F

No public repo ceiling: FIDO U2F is a FIDO Alliance specification
(Proposed Standard, 11 April 2017), not an open-source program.
Deep = the primary spec documents at
<https://fidoalliance.org/specs/fido-u2f-v1.2-ps-20170411/>
(Overview and Raw Message Formats read 2026-12-19). Licence: (c)
2013-2017 FIDO Alliance, "AS IS" with patent-rights caveats printed
in the Overview — resolves the CSV "spec terms (partial)" to that
notice; implementations may need licences, per the spec itself.

## What it is

- **Project:** FIDO U2F (Universal 2nd Factor), Google and Yubico
  with NXP, hosted by the FIDO Alliance. Superseded by FIDO2
  (WebAuthn + CTAP2); "U2F" survives as CTAP1 in libfido2.
- **Language and license:** specification (JS API, raw APDU message
  formats over USB/NFC/BLE, facet identification). See header.
- **Scope:** a hardware token holds per-origin keypairs. At
  registration the client sends SHA-256(ClientData incl. RP
  challenge) and SHA-256(appId); the token generates a P-256 keypair,
  wraps the private key into an opaque key handle, and returns the
  public key + attestation certificate + ECDSA signature over
  (challenge, origin/application hash, key handle) (Raw Message
  Formats §5). Authentication signs (counter, challenge, origin
  hash) with the key the handle unwraps. Touch = presence.
- **Status:** U2F 1.0 Proposed Standard Oct 2014; 1.2 PS 2017-04-11;
  legacy JS API deprecated in favour of WebAuthn.

## Ideas worth taking

- **Origin binding inside the protocol, not in the prompt.**
  adopt (P07/P08). The token signs the application/origin hash, so a
  credential minted for one origin cannot be replayed at another —
  phishing resistance is cryptographic, not "check the prompt
  carefully". This is the bar for any tam-ring unlock/approval UI
  (P07 polkit agent, P08 tty agent): bind the approval to the exact
  request (account, scope, caller) and show that binding.
- **Server stores only public keys; no shared secret to leak.**
  adopt (P02). The RP keeps public key + key handle + counter. For
  tam-ring's P02 store the analogue is: provider refresh tokens are
  the secret, everything else (handles, scopes, expiry) is metadata
  that may be listed without decrypting (NSS split again).
- **Touch/presence as an explicit signal, distinct from possession.**
  adopt (P07/P08). Registration/authentication require a physical
  gesture; the Overview §5/§10 treats infobar + touch as the user-
  presence ceremony. A tam-ring hardware-key unlock (Q3, libfido2)
  should keep the same honesty: key present ≠ user approved.
- **Counters as cloned-token detection.** consider (P06). Each
  assertion carries a signature counter (§8.1); monotonicity
  failures signal a cloned authenticator. tam-ring could surface
  anomaly signals (impossible refresh cadence, token reuse) via
  P06 hooks rather than silently refreshing.
- **Attestation, stated plainly as trust in the manufacturer.**
  consider (P02/P06). Registration verifies the attestation cert
  chain (§5) and the spec names this for what it is. If tam-ring
  enrols hardware keys, show attestation status honestly; never
  imply a self-asserted key is hardware-backed.

## Things to avoid

- **Implementing U2F/CTAP1 itself.** reject. Use libfido2 (BSD-2,
  C) per the research file; the JS API is deprecated and WebAuthn/
  CTAP2 is the live protocol. tam-ring wraps enrolment/PIN/reset,
  it does not reinvent the transport.
- **Key-handle wrapping as a storage design to copy.** reject.
  Opaque wrapped private keys (token-internal AES) make backup/
  migration impossible by design — fine for a token, wrong for a
  user-visible store (P02/P06 dump must work).
- **Browser-only ceremony assumptions.** reject. U2F assumed a
  browser as FIDO Client mediating origin/facets. tam-ring's
  clients are CLI/mail tools on a VT (P08); presence/consent must
  work headlessly, which is why P07/P08 are separate agents.
- **Privacy leak via shared devices, unexamined.** reject. §13
  admits one device across accounts creates linkability and key-
  handle revocation is per-origin. tam-ring prompts must not leak
  account lists to every local caller (P06).

## Where to look

- `fido-u2f-overview-v1.2-ps-20170411`: §§4–10 (per-origin keys,
  presence, MITM protection, attestation, counters), §13 (privacy).
- `fido-u2f-raw-message-formats-v1.2-ps-20170411`: registration/
  authentication message layouts, ClientData hashing, signature
  base strings, error codes.
- JS API + Facet Identification docs in the same spec directory;
  libfido2 `README` for the CTAP1/CTAP2 implementation tam-ring
  would actually call.
