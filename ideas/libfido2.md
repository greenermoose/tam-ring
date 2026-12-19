# Ideas from libfido2

Checked against the source: libfido2 1.18.0 (`FIDO_MAJOR/MINOR/PATCH`
in `CMakeLists.txt`), commit b637976 (2026-12-14), read 2026-12-19.

## What it is

- **Project:** libfido2, Yubico AB
  (<https://github.com/Yubico/libfido2>).
- **Language and licence (verified):** C; BSD-2-Clause. The in-tree
  `LICENSE` is the two-clause BSD text (copyright 2018-2026 Yubico
  AB) and sources carry `SPDX-License-Identifier: BSD-2-Clause`.
  Resolves the CSV flag.
- **Scope:** a small C library for FIDO U2F (CTAP1) and FIDO2
  (CTAP2) authenticators over USB HID, NFC and PC/SC. It enumerates
  devices (`src/dev.c`, `src/hid_linux.c`), reads authenticator info
  (`src/info.c`), makes and verifies credentials and assertions
  (`src/cred.c`, `src/assert.c`, `src/es256.c`, `src/es384.c`,
  `src/eddsa.c`, `src/rs256.c`), and manages resident credentials,
  large blobs, bio enrolment and config (`src/credman.c`,
  `src/largeblob.c`, `src/bio.c`, `src/config.c`). The
  command-line tools are a separate report (`fido2-tools.md`).
- **Status:** active; HEAD touches udev rules (2026-12-14).

## Ideas worth taking

- **Link the library; do not implement CTAP ourselves.** consider
  (P02, P06, P07). The interesting, easy-to-get-wrong parts —
  CBOR, attestation-certificate chain verification, assertion
  signature checks, `credProtect` handling — already exist in a
  BSD-2-Clause C library with an OpenBSD-compatible layer. Whether
  tam-ring offers passkey unlock or enrolment at all is Fred's open
  question 7 (in the research file), so this is not yet adopt.
- **Verify attestation and assertion in the library, not the
  caller.** consider (P02). Callers pass the RP id, challenge and
  expected credential id and get a yes/no plus parsed user data;
  the signature algorithms sit behind `src/fido/es256.h` and
  siblings. A tam-ring caller should stay that thin.
- **Transport kept separate from the CTAP state machine.**
  consider (P06). `src/hid*.c`, `src/nfc*.c` and `src/pcsc.c` sit
  under one device abstraction (`src/io.c`), so a SofthSM-style
  test double (research lesson 7) fits the same seam SoloKeys
  exploits (see `solokeys-solo.md`).
- **Fuzzing and regression corpora in-tree.** consider (P06).
  `tools/test.sh`, the fuzzer CI badge in `README.adoc`, and the
  `openbsd-compat` tree show the testing shape a credential
  library needs before it touches a real key.
- **PIN handled inside the library protocol, surfaced as a
  callback-style error.** consider (P09). The tools'
  `pin_change` path (`tools/pin.c`, reached from `tools/token.c`)
  shows PIN entry belongs to the prompt layer, not the store.

## Things to avoid

- **Treating the library as a credential store.** It holds no
  secrets at rest and no account of its own; credentials live on
  the authenticator. tam-ring must not invent a parallel
  passkey database in the token file.
- **Scope creep from the feature list.** Large blobs, bio
  enrolment and enterprise attestation (`src/config.c`) are there
  because authenticators varied, not because every caller needs
  them. Pull in the smallest API surface tam-ring's passkey use
  actually needs.
- **Writing our own udev rules and hardware-id tables.** HEAD is
  literally a udev addition for one more VID/PID. Distro packaging
  of libfido2 already carries this; track the packaged version.
- **Assuming a key is present at build or test time.** CI here
  runs without hardware (fuzzer + unit tests); tam-ring should
  match that rather than skip hardware paths entirely.

Honest security model: libfido2 is a protocol library. Phishing
resistance comes from the authenticator binding each assertion to
the RP id (origin); the library faithfully checks signatures and
attestation but cannot make a user approve the right prompt. That
prompt is tam-ring's P07/P09 problem, not this library's.

## Where to look

- `src/fido.h`, `src/fido/types.h`, `src/fido/param.h`: the public
  API a caller would use.
- `src/cred.c`, `src/assert.c`: credential make/verify and
  assertion get/verify.
- `src/dev.c`, `src/hid_linux.c`, `src/nfc_linux.c`: Linux
  transport.
- `src/credman.c`, `src/largeblob.c`: resident credentials and
  large-blob handling.
- `tools/`: the CLI surface reported separately in
  `fido2-tools.md`.
