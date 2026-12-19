# Ideas from clevis

Checked against the source: clevis 26 (`meson.build` version
'26', latest release tag v26), commit c2bbb0c, read 2026-12-19.
Licence resolved: `COPYING` is GPLv3 text and `meson.build`
declares `license: 'GPL3+'` — GPL-3.0-or-later, matching the CSV.

## What it is

- **Project:** clevis by the Latchset project (Red Hat origin)
  (<https://github.com/latchset/clevis>).
- **Language and license:** C and shell, GPL-3.0-or-later.
- **Scope:** a pluggable framework for automated decryption.
  `clevis encrypt PIN CONFIG` wraps a JWE around the plaintext for
  a named "pin" — Tang (network key server), TPM2 (PCR-bound),
  PKCS#11, SSS (threshold combining pins via Shamir), file, or
  template: `clevis decrypt` then needs no interaction at all.
  `src/luks/` binds LUKS volumes to pins for unattended boot unlock.

## Ideas worth taking

- **Pins combine with a threshold.** consider (P06). The SSS pin
  (`src/pins/sss/`) splits a secret across other pins so any *k* of
  *n* can recover it — e.g. TPM2 *or* a recovery key *or* a second
  machine. That composition vocabulary is exactly what a future
  threshold/recovery design needs; whether tam-ring wants
  thresholds is Fred's open unlock question, hence consider.
- **Pin = name + JSON config, no code for policy.** consider (P01,
  P06). `clevis encrypt tang '{"url": ...}'` keeps policy as data
  a user can read and diff. tam-ring's strict INI is stronger, but
  the "named mechanism + small config block" shape is worth
  copying if tam-ring ever grows unlock mechanisms.
- **Trust-on-first-use prompt for the Tang advertisement.**
  adopt as a pattern (P03). Encrypting asks "trust these keys?
  [yN]" with the key IDs shown (README Tang example) — the same
  first-contact ceremony SSH uses. Any tam-ring first-contact with
  a new authority should look like this, not silent acceptance.
- **LUKS binding is a separate tool from encryption.** adopt as a
  boundary (P06). `clevis-luks-bind/-list/-edit` manage bindings;
  the pin framework just encrypts. tam-ring likewise separates
  binding policy from the store mechanism.

## Things to avoid

- **Unattended decryption as tam-ring's model.** Clevis's purpose
  is "no interaction required" at boot; that is a different trust
  problem from a user keyring (research file says this verbatim).
  A vault anyone can open without the user present is not a vault.
  The Tang pin additionally makes unlock depend on a network
  server being up — on Fred's laptops that is a failure mode, not
  a feature.
- **JWE as the container.** JSON Web Encryption drags in JOSE
  machinery (`libjose`, jansson) for a gain tam-ring does not
  need; the pin/threshold ideas port without the envelope format.
- **GPL-3.0-or-later code.** Shell pin scripts included: read,
  do not copy.
- **Post-quantum pin sprawl.** `tang-pqc` (hybrid ML-KEM) is new
  and dependency-heavy (patched OpenSSL/libcrypto features per
  the README); noting it, taking nothing.

## Where to look

- `src/pins/sss/`: threshold combination of pins.
- `src/pins/tpm2/`, `src/pins/pkcs11/`, `src/pins/tang/`: pin impls.
- `src/luks/clevis-luks-bind.in` area: LUKS binding tools.
- `meson.build` head: version (26) and licence declaration.
- `README.md`: PIN/CONFIG interface, Tang trust prompt.
