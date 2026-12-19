# Ideas from NordPass

No public source to check against: NordPass is proprietary with no public
repo, so this file is at the vendor-docs ceiling. Checked against vendor
pages found 2026-12-19 (nordpass.com/security, /download/linux, support
material claiming XChaCha20-Poly1305-IETF and Argon2id with 16-byte salt).
Client code, KDF parameters beyond that sentence, and any CLI were not
available to read; CSV's "no CLI noted (partial)" remains unproven.

## What it is

- **Project:** NordPass, by Nord Security. Cloud-synced zero-knowledge
  vault; Linux/macOS/Windows/mobile/web clients, passkeys, built-in
  Authenticator (TOTP).
- **Language and license:** not publicly disclosed; proprietary/freemium.
  CSV's "Proprietary" stands; no LICENSE file exists to resolve.
- **Security model, honestly (vendor-stated):** master password +
  Argon2id (16-byte per-user salt) derives a master key that decrypts a
  locally held private key; vault items are encrypted under XChaCha20-
  Poly1305-IETF before leaving the device. "Zero-knowledge" describes
  the server's view; it says nothing about a compromised unlocked
  client, which is tam-ring's honest caveat too.

## Ideas worth taking

- **Argon2id named with its salt size.** consider (P02). Vendor docs
  commit to the KDF and salt length in public. tam-ring should likewise
  publish KDF choice and defaults, so users can judge offline cost.
- **XChaCha20-Poly1305 as the AEAD choice.** consider (P02). A 192-bit
  nonce makes random-nonce reuse a non-issue at vault scale; libsodium
  is the obvious C route. Depends on Fred's format decision — consider.
- **No CLI is the competitive gap.** adopt (P04/P06), inverted. A
  mainstream manager with (at most) an immature scriptable surface
  proves the terminal audience is underserved; tam-ring's scripting
  verbs are the differentiator, stated without claiming NordPass has
  none until verified.
- **Passkeys and TOTP inside the same vault.** consider (P05). Storing
  authenticator seeds and passkey material beside passwords matches
  user expectation; tam-ring should decide item types early (P01).
- **Private key encrypted locally, master key never sent.** adopt (P02
  principle). Whatever tam-ring stores, the unlock secret must be
  transformed on-device and never transmitted — trivial locally, but
  worth stating in tam-ring's docs as plainly as NordPass states it.

## Things to avoid

- **"Only major manager using XChaCha20" as a security argument.**
  Vendor marketing; algorithm choice is not a proof, audits are —
  and none were read here.
- **Closed clients + vendor cloud only.** No self-host, no local file
  story to inspect; the opposite of tam-ring's starting point.
- **Freemium vault/device limits.** Business model, not guidance.
- **Unverifiable CLI absence.** Do not repeat "NordPass has no CLI"
  as fact; CSV itself marks it partial from secondary comparisons.

## Where to look

- nordpass.com/security: Argon2id master-key derivation, XChaCha20 claims.
- nordpass.com/download/linux: Linux client availability.
- nordpass.com/blog/lastpass-breach: vendor's own model narrative.
- No source list: proprietary, nothing public to read.
