# Ideas from git-crypt

Checked against the source: git-crypt 0.8.0, commit 8c7a90f
(2025-09-24), read 2026-12-19. `COPYING` read: GNU GPL-3.0, matching
the CSV.

## What it is

- **Project:** git-crypt, by Andrew Ayer (AGWA) and contributors.
- **Language and license:** C++ (OpenSSL), GPL-3.0.
- **Scope:** transparent file encryption inside git via clean/smudge
  filters. Files matched in `.gitattributes` are encrypted on commit
  and decrypted on checkout; a random repo key is wrapped per
  recipient (GPG public keys stored under `.git-crypt/keys/default/0/<fingerprint>.gpg`)
  or exported as a symmetric key file. People without a key can clone
  and commit everything except the protected files, which stay
  ciphertext. Latest release 0.8.0 (2025-09-23); slow-moving since.

## Ideas worth taking

- **Deterministic encryption with a synthetic IV.** consider (P02).
  `crypto.cpp` (`Aes_ctr_encryptor`) uses AES-256-CTR with a nonce
  from HMAC-SHA1 of the key and plaintext, so identical files encrypt
  identically (git can tell "unchanged") while leaking only equality
  — the README's "provably semantically secure under deterministic
  chosen-plaintext attack". tam-ring's token store needs the opposite
  (random IV, authenticated), but for any future diffable-at-rest file
  (provisioning, backups of config) this is the honest scheme to cite.
- **Per-recipient wrapping of one repo key.** consider (P02, P06).
  `commands.cpp` (`add_gpg_user`, `decrypt_repo_keys`, key versioned
  paths `.../<version>/<fingerprint>.gpg`) adds a person by adding one
  wrapped key file, no re-encryption of content, and tolerates some
  keys being unavailable at unlock. Multi-recipient wrapping is the
  sops/ejson pattern too; relevant if tam-ring backups ever go to a
  second recipient.
- **Graceful degradation for non-holders.** consider (P06). Clone
  without a key still works; protected files are visibly ciphertext,
  not missing or broken. Any tam-ring export/backup should fail the
  same way: readable structure, secrets obviously sealed.
- **Refuse to unlock over a dirty tree.** consider (P02).
  `unlock` requires committed/stashed changes first
  (`commands.cpp`). tam-ring's lock-first store is the stronger,
  smaller version of the same caution.

## Things to avoid

- **Plaintext in the worktree as the resting state.** Decrypted files
  sit on disk for anyone/processes with the unlocked repo. That is
  git-crypt's honest model and why it is not a token store: tam-ring
  keeps tokens encrypted at rest and decrypts per call (P02).
- **Unauthenticated CTR.** There is no MAC on file content; integrity
  rests on git's object hashes and the GPG-wrapped key. Don't copy
  the construction for tam-ring's store, where `gpg`/`age` give
  authenticated formats for free.
- **Filters not designed for encryption.** The README says so itself:
  filters leak through `git log`, diffs, and accidental commits if
  `.gitattributes` lands late ("make sure your rules are in place
  before you add sensitive files"). Secrets-in-git needs that warning
  verbatim wherever tam-ring documents provisioning.
- **GPL-3.0 C++ with OpenSSL plumbing** (`coprocess*.cpp`, custom
  stream classes). tam-ring calls `gpg`/`curl` as programs; no crypto
  code to carry.

## Where to look

- `crypto.cpp`, `crypto.hpp`: `Aes_ctr_encryptor`, synthetic IV, limits.
- `commands.cpp`: `init`, `unlock`, `add_gpg_user`, `export_key`,
  `.git-crypt` key layout, clean-tree refusal.
- `gpg.cpp`: recipient handling (0.8.0 avoids short key IDs).
- `README.md` (Security, Limitations), `NEWS.md` (0.8.0, 2025-09-23).
