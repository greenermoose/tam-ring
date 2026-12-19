# Ideas from fido2-tools

Checked against the source: the `tools/` directory of libfido2
1.18.0, commit b637976 (2026-12-14), read 2026-12-19. Same
repository and licence as `libfido2.md`.

## What it is

- **Project:** fido2-tools — `fido2-token`, `fido2-cred` and
  `fido2-assert`, shipped in the Yubico libfido2 tree
  (<https://github.com/Yubico/libfido2/tree/main/tools>).
- **Language and licence (verified):** C, BSD-2-Clause (same
  `LICENSE`; each tool source carries the SPDX line, e.g.
  `tools/fido2-token.c`).
- **Scope:** operator command-line tools to inspect and configure
  an authenticator (`fido2-token`: info, reset, PIN set/change,
  credential management, large-blob read/write, bio templates),
  make a credential (`fido2-cred`: attestation output in a
  documented text form), and get/verify an assertion
  (`fido2-assert`). Distros package them separately from the
  library.
- **Status:** active with libfido2.

## Ideas worth taking

- **Wrap or document these tools for enrolment, reset and PIN
  tasks; do not reinvent CTAP tooling.** consider (P07, P09).
  `fido2-token -R` (reset), `-S`/`-Sp` (PIN set/change via
  `tools/pin.c`) and `-L` (list credentials) are exactly the jobs
  CSV assigns tam-ring to document. Whether tam-ring wraps them
  or only names them is Fred's open question 7, hence consider.
- **One tool per job, flags over subcommands.** consider (P01).
  `fido2-token.c`'s `usage()` is a single-letter action matrix
  (-C create PIN proceeds, -I info, -L list, -R reset, -S set,
  -G get blob, -V version). For tam-ring's own helper verbs this
  is a compact precedent, though tam-ring's verbs are already
  words (`authorize`, `access`), not letters.
- **Credential output as stable, inspectable text.** consider
  (P05, P06). `fido2-cred` prints the credential id, attestation
  and keys in a fixed labelled form a script can parse and a
  human can eyeball before trusting it. tam-ring's equivalent is
  `show --json` discipline from pizauth; the lesson is that the
  parseable form should be the primary output, not a debug aid.
- **PIN change as its own small file.** consider (P09).
  `tools/pin.c` isolates PIN prompting from token operations —
  the same separation as pwsafe's `--askpass` hook. tam-ring's
  pinentry (P09) should be the only place a PIN is typed.
- **Attach/detach scripts for testing.** consider (P06).
  `tools/fido2-attach.sh` and `fido2-detach.sh` exist so CI
  without hardware can still exercise the tools. Pair with the
  Solo software authenticator (`solokeys-solo.md`).

## Things to avoid

- **Becoming a CTAP tool ourselves.** Every hour spent parsing
  authenticator info is an hour not spent on tam-ring's token
  lifecycle. The tools exist; call them or point at them.
- **Single-letter flags in tam-ring's own interface.** Fine for a
  vendor debug tool; wrong for verbs a user scripts from mail
  configuration.
- **Reset as a casual verb.** `fido2-token -R` wipes the
  authenticator. If tam-ring documents it, the documentation must
  say plainly that reset destroys every credential on the key.
- **Parsing the human output as an API.** The labelled text is
  stable enough to document, but scripts should prefer the
  library or JSON where offered.

## Where to look

- `tools/fido2-token.c`: the full action matrix and dispatch.
- `tools/token.c`, `tools/pin.c`: token operations and PIN entry.
- `tools/fido2-cred.c`, `tools/cred_make.c`, `tools/cred_verify.c`:
  credential creation and verification output.
- `tools/fido2-assert.c`, `tools/assert_get.c`,
  `tools/assert_verify.c`: assertion get/verify.
- `tools/credman.c`, `tools/largeblob.c`, `tools/bio.c`,
  `tools/config.c`: management verbs behind the flags.
