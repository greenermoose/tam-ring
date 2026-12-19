# Ideas from SQRL

No public repo ceiling: SQRL is Steve Gibson's (GRC) specification
and reference documents, chiefly "SQRL Explained" v1.03 and
"SQRL Cryptography" (formerly SQRL_Cryptography.pdf), October 2019,
at <https://www.grc.com/sqrl/sqrl.htm>, read 2026-12-19. Licence:
CSV says "public domain (specification)"; the PDFs read contain no
licence/permission statement I could verify — carried as unresolved.

## What it is

- **Project:** SQRL (Secure Quick Reliable Login), Steve Gibson,
  Gibson Research Corporation. Proposed Oct 2013; spec finalized
  2019; minimal adoption.
- **Language and license:** specification; assorted client
  implementations (GRC's own Windows client linked from sqrl.htm).
  Language mix varies by client; licence unresolved (above).
- **Scope:** one master identity secret. Password + scrypt-based
  "EnScrypt" PBKDF (memory-hard, time-indexed: ~1s password, ~5s
  rescue code; Cryptography doc, Fig. 4–6) derives an identity key;
  per-site keypairs are synthesized by HMAC-hashing the site's DNS
  name under that key (Fig. 7). Login is a `sqrl://` URL or QR code
  carrying a server nonce; the client signs it with the site secret
  key. Servers store only public keys. A 24-digit Rescue Code
  encrypts the Identity Lock Key, enabling rekeying of a lost or
  compromised identity (Explained §§ Identity Lifecycle, Rescue Code).

## Ideas worth taking

- **Printed rescue code, separate from the daily password.** consider
  (P02/P06). The 24-digit code EnScrypts (5s) to a key protecting
  the Identity Lock Key, which can rekey the identity; the encrypted
  identity backup and the code are stored apart, so either alone is
  useless. tam-ring's recovery story (unlock model = Q3, sync = Q6)
  could offer the same shape: a paper recovery secret that wraps a
  recovery key, never the daily passphrase. Dependent on Q3 — consider.
- **Per-site derived keys from one master secret.** consider (P02).
  HMAC(domain) under the identity key gives unrelated per-site
  secrets; leaking one site does not leak others, and the server
  holds only public keys. For tam-ring this argues for per-provider
  wrapped keys in the store rather than one reused token — but the
  derivation itself is a format decision (Q5), hence consider.
- **Brute-force hardening as a stated budget, not a promise.**
  adopt (P02). Scrypt parameters are fixed across clients and the
  time-index is explicit (Fig. 5–6): security is "about 1 second
  per guess on modest RAM", revisitable by iteration count. Mirrors
  KeePassX's benchmarked transform rounds; tam-ring P02 should state
  its KDF target the same way.
- **Identity lock/rekey as a designed lifecycle, not an accident.**
  consider (P06). Lost password → rescue code path; compromised key →
  signed rekey that servers accept because the lock signature
  pre-authorizes it. tam-ring's P06 dump/restore/revoke should have
  the analogous explicit states: rename/revoke an account's tokens
  without re-authorizing everything.
- **Small, printable identity backup.** consider (P06). "A Complete
  Textual Identity" / QR identity (Explained Fig. 7–8) is a few
  hundred bytes — deliberately printable. If tam-ring ever backs up
  a store header/recovery key (Q6), a short textual form the user
  can copy from a VT beats a binary blob they cannot transcribe.

## Things to avoid

- **QR-code login flows for a local CLI agent.** reject. SQRL's
  cross-device QR handshake serves phone-as-authenticator; tam-ring
  runs on the same machine as its callers (P01–P04 stdout/loopback).
  The transport is the least transferable part of the design.
- **Custom cryptography assembled from novel compositions.**
  reject. EnScrypt (iterated scrypt with a time index), EnHash and
  the S4 storage scheme are bespoke; a single implementor's spec
  with no external analysis is not a foundation for a credential
  store. tam-ring uses established primitives (P02) and says so.
- **Browser-mediated `sqrl://` handling as the integration point.**
  reject. Like Persona, it needs every browser/site to cooperate;
  adoption stayed minimal. tam-ring integrates via commands and
  helper protocols other tools already call (P04/P05).
- **"Public domain" assumed without a licence text.** reject as a
  practice. I could not verify a licence statement in the PDFs;
  tam-ring must not copy SQRL text/code on the CSV's say-so —
  ideas only, reimplemented (P02), until a licence is in hand.

## Where to look

- `SQRL_Explained.pdf` v1.03 (2019-10): §§ How SQRL Works, Password
  Recovery & Hardening, Rescue Code, Identity Lock, ReKeying.
- `SQRL_Cryptography.pdf`: EnScrypt/Scrypt parameters (Fig. 4–6),
  per-site synthesis (Fig. 7), Identity Lock Key synthesis (Fig. 9).
- `SQRL_On_The_Wire.pdf`, `SQRL_Operating_Details.pdf`: wire format
  and client behaviour (read only to confirm non-transferability).
- Landing page <https://www.grc.com/sqrl/sqrl.htm> for current links.
