# Ideas from signify

Checked against the source: OpenBSD signify, man page
`signify.1,v 1.64 2026/07/16` and `usr.bin/signify/signify.c`
(918 lines) at openbsd/src commit 32fb627, read 2026-12-19. This
is a mirror, not the project repo (CSV said partial) — the man
page and source are OpenBSD's own text. Licence: ISC-style
per-file notices (the man page and signify.c carry the ISC
permission text with Espie/Unangst copyrights); there is no single
repo LICENSE file, so "ISC (per-file)" is the honest form.

## What it is

- **Project:** signify by Ted Unangst and Marc Espie, in OpenBSD
  base since 2013 (<https://github.com/openbsd/src> is a mirror of
  the OpenBSD CVS tree; portable builds exist downstream).
- **Language and license:** C, ISC-style per-file.
- **Scope:** Ed25519 sign/verify of files, plus `-C` verification of
  a signed checksum list (the `SHA256.sig` pattern OpenBSD releases
  use). Secret keys are passphrase-protected with bcrypt_pbkdf
  (`signify.c`). Key/signature files are two lines: a comment line,
  then base64.

## Ideas worth taking

- **Signed checksum manifest.** adopt (P06). `-C` verifies the
  signed list first, then each file's checksum (`signify.1` modes;
  `signify.c` `main`/`checkkeys`). For a vault dump/restore or a
  release directory, one signed manifest plus a tiny verifier
  beats signing every file. This is the same job minisign's
  trusted comment does per-file; signify does it per-directory.
- **System keyring directory for verifier trust.** consider (P06).
  `-t keytype` pins verification to `/etc/signify/*-keytype.pub`;
  the verifier learns which local key to expect instead of being
  handed one. Tamlinux analogue would be a tam-ring state-dir
  trust file — consider, tied to the dump/restore design.
- **Comment line as a hint, never trusted.** adopt as doctrine
  (P06). The first line "may be edited" (`signify.1`); verifiers
  treat it as a hint for which public key to try. Any tam-ring
  signed artefact must label its untrusted fields as clearly.
- **Whole tool in ~900 lines of C.** consider (P06). One file,
  Ed25519, bcrypt_pbkdf KDF, done (`signify.c`:
  `crypto_sign_ed25519`, `bcrypt_pbkdf` at key load). That is the
  size a tam-ring signing helper would have to stay near to be
  worth writing instead of calling minisign.

## Things to avoid

- **Portability friction away from OpenBSD.** signify.c uses
  `readpassphrase.h`, `<util.h>` and OpenBSD's `crypto_api.h`;
  the portable version is a downstream project, not this tree.
  tam-ring would call minisign (compatible format) rather than
  port signify.
- **No expiry/revocation/key-ID machinery.** Same stance as
  minisign (minisign.md): the pinned public key is the identity.
  Correct for OS releases; not a credential system.
- **Trusting the comment or the filename.** Signature comments are
  generated from the secret-key name and are editable in transit;
  treating either as evidence is the exact failure the man page
  warns around.

## Where to look

- `usr.bin/signify/signify.c`: key derivation, sign/verify, `-C`.
- `usr.bin/signify/signify.1`: modes, `-t` trust dir, file format.
- `usr.bin/signify/signify.h`: on-disk structures.
