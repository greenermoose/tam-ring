# Ideas from softhsmv2

Checked against the source: SoftHSMv2 2.7.0 (`configure.ac` version
defines 2.7.0), commit ad79831 (develop branch), read 2026-12-19.
Licence resolved: the repo `LICENSE` is the 2-clause BSD text
(no endorsement clause), BSD-2-Clause. The CSV's "and ISC" was
distro metadata not shown in the upstream LICENSE; I found no ISC
file at repo root, so BSD-2-Clause is what upstream states, with
per-file notices left unverified.

## What it is

- **Project:** SoftHSMv2, begun in OpenDNSSEC, now standalone
  (<https://github.com/softhsm/SoftHSMv2>); developers listed in
  the README (Bellgrim, Dupont, Post, van Rijswijk).
- **Language and license:** C++, BSD-2-Clause (see header note).
- **Scope:** a software PKCS#11 token: slots, SO/USER PINs, key
  and certificate objects stored in a local object store (files,
  optionally SQLite; Botan or OpenSSL backend). It implements the
  token API faithfully enough that HSM client code runs against
  it unchanged — a test double for real HSMs in CI.

## Ideas worth taking

- **Software token as a test double.** consider (P06). SoftHSM's
  whole purpose is exercising PKCS#11 paths without hardware
  (README: OpenDNSSEC keys via PKCS#11 without buying a device).
  If tam-ring gains a PKCS#11 path (P05), its tests should run
  against SoftHSMv2 in CI and a real card by hand — same split.
- **SO vs USER PIN separation.** adopt as a model (P02, P06).
  `C_Login` distinguishes `CKU_SO` from `CKU_USER`
  (`src/lib/SoftHSM.cpp`): the security officer initialises and
  recovers, the user operates. tam-ring's analogue — normal unlock
  vs recovery credential — should keep those roles separate in
  code and in docs, whoever Fred decides holds them.
- **Object store behind the token API.** consider (P06). Objects
  live in `src/lib/object_store/` (file/DB backends) behind the
  PKCS#11 calls; the API never sees the storage. tam-ring's store
  (P02) already separates lock+state file from callers; this is
  the grown-up version of that seam.
- **Token initialisation is explicit.** adopt (P06). A slot is
  uninitialised until `C_InitToken`/`C_InitPIN` run; nothing
  silently creates tokens. tam-ring likewise creates no state the
  user did not ask for (oama.md's lesson).

## Things to avoid

- **Treating a software token as tamper resistance.** SoftHSM
  protects keys from applications, not from the machine's owner:
  the object store is readable by the user who runs it, and the
  README's own framing is "software implementation of a generic
  cryptographic device" for convenience. Never present it as a
  vault boundary.
- **C++/Botan/OpenSSL weight.** tam-ring ships C17 + libtam; a
  C++ object-store framework is not coming along. Ideas only.
- **Slow-moving upstream as a dependency.** The CSV says
  "active, slow-moving"; the develop branch is the living one.
  Use it as a test fixture, pinned, never as a runtime component
  Fred depends on.

## Where to look

- `src/lib/SoftHSM.cpp`: `C_Login` (SO/USER roles), token calls.
- `src/lib/object_store/`: file and SQLite object backends.
- `src/lib/P11Objects.cpp`, `P11Attributes.cpp`: object model.
- `README.md`: backend/build options, test-double rationale.
- `configure.ac` head: version examined (2.7.0).
