# Ideas from ejson

Checked against the source: ejson commit 707efc1 (2026-12-17),
latest tag v1.7.2, read 2026-12-19. `LICENSE.txt` read: MIT
(Shopify), matching the CSV. Note the working tree adds a v2
post-quantum scheme not in the CSV row — described below as found.

## What it is

- **Project:** ejson, by Shopify.
- **Language and license:** Go, MIT.
- **Scope:** secrets in source control as JSON where every string
  *value* is encrypted and the structure stays readable/diffable.
  The public key sits in the file (`_public_key`); private keys live
  only on decrypting machines (`/opt/ejson/keys`, `EJSON_KEYDIR`, or
  GCP/K8s lookups in v2). v1 uses NaCl box (Curve25519+XSalsa20+
  Poly1305) with an ephemeral encrypter keypair per message
  (`crypto/crypto.go`). v2 (new) uses RFC 9180 HPKE with
  MLKEM1024-P384/HKDF-SHA384 export-only to derive one AES-256-GCM
  session key per edit (`crypto/hybrid.go`), stored as a
  `_ejson_v2_session_<sid>` field in the same document.

## Ideas worth taking

- **Encrypt values, keep the structure diffable.** consider (P01,
  P02). `json/walker.go` walks values only; `_`-prefixed keys are
  metadata and skipped (`json/metadata.go`), formatting survives
  edits (`ReplacePublicKey`, `InsertSession` splice in place). Keys,
  comments-shaped structure and `git blame` per secret line remain
  useful in encrypted config — the strongest secrets-in-git format
  lesson. (Format choice itself is Fred's open question; the
  *technique* is what transfers.)
- **Anyone with commit access can add, only keyholders can read.**
  consider (P06). The public key in the file makes encryption
  write-only for contributors; decryption is a separate, server-side
  capability. tam-ring analogue: provisioning a new machine or backup
  recipient should not require the new holder to already be trusted
  with existing secrets.
- **Per-edit session keys with counted nonces (v2).** consider (P02).
  `crypto/hybrid.go`: one HPKE encapsulation per edit session,
  AES-256-GCM with 96-bit counter nonces, duplicate-nonce and
  skipped-session checks fail closed (`checkHybridOutput`,
  `SkippedHybridSessionRefs`). A modern, explicit answer to
  "deterministic vs random nonce" that git-crypt/transcrypt solve
  with HMAC tricks.
- **Rotation as a first-class operation.** consider (P06).
  `ejson.go: Reencrypt/ReencryptFileInPlace` + `CheckRotationFields`
  re-encrypt under a new public key without losing values, and v1/v2
  separation is enforced (`boxed_message.go`). Token rotation in
  tam-ring (P04) should likewise be a tested, boring path, not a
  hand edit.

## Things to avoid

- **A shared decrypter private key on disk as the only gate.** v1's
  model (`readPrivateKeyFromDisk` in `ejson.go`) is "whoever has the
  key file reads everything" — right for a server fleet, wrong for a
  personal token store with per-account locking (P02).
- **Silent duplicate-key tolerance in v1.** Pure-v1 documents keep
  legacy last-wins `_public_key` behaviour (`json/key.go`); v2 fails
  closed. tam-ring's P01 rule (each setting once, refuse ambiguity)
  is the correct instinct — copy the v2 behaviour, not v1's.
- **Go toolchain and GCP/K8s key lookup sprawl.** tam-ring is C17
  calling `gpg`; the useful parts are format ideas, not code.
- **Overselling post-quantum here.** The v2 hybrid is real and
  recent, but a 1.6 KB public key in every file is a heavy price for
  mail tokens with hour-long lifetimes. Judge by tam-ring's threat
  model, not novelty.

## Where to look

- `crypto/crypto.go`: v1 box encrypter/decrypter, idempotent encrypt.
- `crypto/hybrid.go`: HPKE sessions, counted nonces, AAD binding.
- `ejson.go`: `Encrypt`, `Decrypt`, `Reencrypt`, keydir lookup.
- `json/key.go`, `json/metadata.go`, `json/walker.go`: format rules,
  `_public_key`, `_ejson_v2_session_*`, format-preserving edits.
- `cmd/ejson/main.go`, `actions.go`: `keygen`, `encrypt`, `decrypt`.
