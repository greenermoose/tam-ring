# Ideas from minisign

Checked against the source: minisign 2.0.1 (`CMakeLists.txt`
`CPACK_PACKAGE_VERSION` 2.0.1), commit 96eba7c, read 2026-12-19.
Licence resolved: `LICENSE` is ISC, matching the CSV.

## What it is

- **Project:** minisign by Frank Denis (jedisct1)
  (<https://github.com/jedisct1/minisign>).
- **Language and license:** C (with a Zig build), ISC.
- **Scope:** sign files and verify signatures, nothing else. Since
  2.x the default key is SLH-DSA (FIPS 205, post-quantum); Ed25519
  keys (`-E`) remain for compatibility with pre-0.12 verifiers and
  with OpenBSD signify signatures. A signature file
  (`<file>.minisig2` or `.minisig`) carries an untrusted comment
  line, the signature, and a *trusted* comment that is itself
  signed. The secret key is passphrase-protected
  (`~/.minisign/minisign2.key`).

## Ideas worth taking

- **Trusted comment inside the signature.** adopt (P06). Verifiers
  display the trusted comment only after the signature checks
  (`src/minisign.c`, signature box format), so a release note or
  key id cannot be swapped without invalidating the signature.
  Compare signify (signify.md), where the comment is explicitly
  editable. If tam-ring ever signs vault exports or releases, the
  signed-comment shape is the one to take.
- **One small verifier, key pinned by the recipient.** adopt (P06).
  `-P` takes the public key inline and `-x` the signature path;
  verification needs no keyring machinery. That is the discharge
  pattern for "is this dump/restore file the one I made?" in P06.
- **Passphrase-protected key file, prompted at sign time.**
  consider (P06, P09). The key never gains an agent or a config
  language; signing prompts through the normal tty/askpass path.
  Consider only if tam-ring grows a signing operation at all.
- **Algorithm agility by key generation flag, not by format
  version.** consider (P06). SLH-DSA vs Ed25519 is chosen at
  `minisign -G`/`-E` time and recorded in the files themselves;
  verifiers dispatch on what they find. New signing in tam-ring
  should not hard-code Ed25519 forever.

## Things to avoid

- **No expiry, no revocation, no key IDs.** By design: the public
  key *is* the identity, pinned out-of-band. Fine for releases;
  wrong as a general credential mechanism, and tam-ring must not
  borrow the simplicity for token authenticity.
- **SLH-DSA as a default without checking verifiers.** The README
  warns minisign < 0.12 cannot verify SLH-DSA keys; on Fred's older
  fleet that is a real interop cost. Ed25519 (`-E`) until every
  verifier is current.
- **libsodium as a hard dependency for the C build.** The Zig build
  can avoid it; the cmake build cannot. tam-ring is libc + libtam;
  minisign is a tool to call or a format to implement, not a library
  to link.
- **Signing as tam-ring's job by default.** P06 dump/restore
  integrity is a maybe; release signing belongs to the release
  process, not the token store.

## Where to look

- `src/minisign.c`: key generation, signature box, verification.
- `src/signify.h` lineage in `src/minisign.h`: formats.
- `README.md`: SLH-DSA/Ed25519 split, verifier warnings.
- `src/manpage.md`: the documented interface.
