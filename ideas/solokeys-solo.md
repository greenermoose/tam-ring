# Ideas from SoloKeys Solo

Checked against the source: Solo firmware, `STABLE_VERSION`
4.1.5, commit fc8d286 (2022-03-23), read 2026-12-19. This tree
is the C firmware (Solo 1 line); see the unresolved note on
Solo 2 below.

## What it is

- **Project:** SoloKeys Solo, SoloKeys
  (<https://github.com/solokeys/solo>).
- **Language and licence (verified):** C firmware (STM32L432);
  software dual-licensed Apache-2.0 OR MIT (`LICENSE` reads
  "Apache-2.0 OR MIT"; `LICENSE-MIT` is in-tree). Hardware is
  dual-licensed CERN-1.2 or CC-BY-SA-4.0 (README, closing
  section). Resolves the CSV licence flag for this tree.
- **Scope:** open-source FIDO2/U2F security key: CTAP2
  implementation (`fido2/ctap.c`, `fido2/ctap_parse.c`,
  `fido2/crypto.c`), USB HID transport (`fido2/ctaphid.c`),
  storage with migration (`fido2/data_migration.c`), plus
  build targets (`targets/stm32l432/`) and a desktop
  standalone mode (`pc/main.c`).
- **Status:** this C tree's HEAD is 2022-03-23 — the Solo 1
  line is quiet; Solo 2 is a separate Rust effort (CSV), not
  what this commit contains.

## Ideas worth taking

- **A software authenticator for development and CI.** consider
  (P06). `pc/main.c` builds Solo as a standalone application
  speaking USB HID over UDP (README "Solo for Hackers" and
  building notes), testable with Solo's fork of python-fido2.
  This is research lesson 7's test double with a name: hardware
  paths exercised without hardware. tam-ring's FIDO2 tests
  should do the same.
- **A readable CTAP2 implementation.** consider (P06). `fido2/`
  is small enough to read whole: `ctap_parse.c` for request
  shape, `crypto.c` for key handling, `ctaphid.c` for framing.
  When tam-ring wraps libfido2, this is the reference for what
  the bytes mean.
- **Signed-firmware-only vs Hacker split, stated plainly.**
  consider (P07). Regular Solo accepts only SoloKeys-signed
  upgrades with flash locked and debug disabled; Solo for
  Hacker loads unsigned code (README). tam-ring documentation
  for any key should copy the habit: say which update trust
  model applies, in the enrolment docs, before purchase.
- **Storage migration as a first-class file.** consider (P06).
  `fido2/data_migration.c` treats firmware upgrades as a data
  problem, not just a code problem. Any tam-ring store format
  decision (open question 5) should budget for the same.

Honest security model: Solo's isolation claims (README
"Security" section: TRNG, separate simple/secure code, flash
protection, locked debug on regular builds) are hardware
claims about a specific chip and build. tam-ring may cite the
design; it may not inherit the assurance for other keys.

## Things to avoid

- **Treating this 2022 C tree as "SoloKeys current".** Solo 2
  (Rust, per CSV) is not in this HEAD. Cite version 4.1.5 /
  fc8d286 or go read the Solo 2 tree separately.
- **Building firmware as a tam-ring dependency.** Solo is a
  test/reference authenticator for us. Shipping firmware is a
  different product with a signing story tam-ring does not have.
- **UDP-over-HID outside a test rig.** The standalone mode is
  for development machines; a network-reachable authenticator
  is not a deployment shape to copy.

## Where to look

- `fido2/ctap.c`, `fido2/ctap_parse.c`: CTAP2 request handling.
- `fido2/crypto.c`, `fido2/ctaphid.c`: keys and HID framing.
- `pc/main.c`: standalone UDP authenticator for testing.
- `docs/building.md`, `docs/fido2-impl.md`: build and design
  notes.
- `SECURITY.md`: the project's own security posture.
