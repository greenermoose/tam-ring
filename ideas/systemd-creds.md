# Ideas from systemd-creds

Checked against the source: systemd v263, commit c3a9dda
(2026-12-19), read 2026-12-19. Licence verified from SPDX headers
(`/* SPDX-License-Identifier: LGPL-2.1-or-later */` in
`src/creds/creds.c:1`). Source read in `src/creds/creds.c` and
`src/shared/creds-util.c`; the man page was fetched but only its
`LoadCredentialEncrypted=` surface confirmed, so man-page claims
below rest on the source.

## What it is

- **Project:** systemd, by the systemd project
  (<https://github.com/systemd/systemd>); `systemd-creds` is its
  encrypted-credential tool (since systemd 250).
- **Language and license:** C, LGPL-2.1-or-later (SPDX headers).
- **Scope:** service credentials are encrypted to a key — the
  machine's host key, its TPM2, or both combined — with the
  credential's *name bound into the ciphertext*; at service start,
  systemd decrypts into a tmpfs directory the unit reads and never
  sees on disk elsewhere (`LoadCredentialEncrypted=`).
- **Status:** active (part of systemd v263, 2026-12-17).

## Ideas worth taking

- **Bind the secret to its name inside the ciphertext.** consider (P02).
  `encrypt_credential_and_warn` (`src/shared/creds-util.c:859`) takes
  the credential name (validated by `credential_name_valid`, :48)
  into the encryption, and decryption checks the embedded name
  (:1663) — a ciphertext for "db-password" cannot be replayed as
  "api-key". tam-ring's store (P02) should bind each record to its
  account/purpose the same way, so a swapped file decrypts to an
  error, not to the wrong account's token. Store format is Fred's
  open question, hence consider rather than adopt.
- **Key choice is explicit and combinable.** consider (P02, P09).
  `src/creds/creds.c` enumerates key types — `tpm2`,
  `tpm2-with-public-key`, `host+tpm2`, `tpm2+host`, `tpm2-absent`
  (:125-132) — with PCR masks for the TPM paths. The honest-model
  lesson: sealing to host/TPM is *machine-bound* secrecy (protects
  against offline disk theft, not against the running system or
  anyone who can boot the machine and ask). If tam-ring ever seals
  (P02), TPM must stay one optional factor among several — passphrase
  and hardware key remain — and the report to the user must say what
  it does and does not protect. Unlock model is Fred's open
  question, hence consider.
- **Scope a derived key by user and machine.** consider (P02).
  The scoped-hash helper (`openssl_hmac_many`, `creds-util.c:845`)
  derives per-credential keys from the machine ID, uid and username
  folded into a `scoped_hash_data` struct. tam-ring can borrow the
  *paperwork*: every wrapping key derivation should name the account
  and machine it is scoped to, in the file, so a copied store fails
  closed on another machine instead of opening.

## Things to avoid

- **TPM-only unlock.** A machine-bound secret with no portable
  factor strands the user at hardware replacement; systemd-creds can
  assume a fixed host, tam-ring's user cannot.
- **Delivering secrets only to systemd units.** `LoadCredentialEncrypted=`
  tmpfs delivery is for services; tam-ring consumers are mail tools
  and CLIs (P04/P05) that need stdout/file contracts, not unit scopes.
- **Claiming more than the model gives.** Host-key encryption stops
  offline theft of the file; it does not stop a same-user attacker
  on the running machine. tam-ring docs must state its model as
  plainly (research-file lesson: name fallbacks plainly).

## Where to look

- `src/shared/creds-util.c`: `encrypt_credential_and_warn` (:859),
  name validation/binding (:48, :1663), scoped key derivation (:845).
- `src/creds/creds.c`: key-type table (:125-132), TPM2 options.
- `man systemd-creds(1)`: the operator contract (fetch the current
  page before acting; only its `LoadCredentialEncrypted=` surface
  was confirmed here).
