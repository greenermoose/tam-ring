# Ideas from OpenSC

Checked against the source: OpenSC master after 0.27.1 (latest
release tag 0.27.1), commit abe198e, read 2026-12-19. Licence
resolved: `COPYING` is LGPL-2.1, and source headers (e.g.
`src/pkcs11/pkcs11-global.c`) say "either version 2.1 of the
License, or (at your option) any later version" —
LGPL-2.1-or-later, matching the CSV.

## What it is

- **Project:** OpenSC by the OpenSC project
  (<https://github.com/OpenSC/OpenSC>).
- **Language and license:** C, LGPL-2.1-or-later.
- **Scope:** smart-card middleware. `src/pkcs11/` implements a
  PKCS#11 module (`C_GetFunctionList` in `pkcs11-global.c`) over
  PKCS#15 cards — PIV, OpenPGP, CAC and many vendor cards — via
  `src/libopensc/` drivers. Command-line tools cover card
  inspection, PINs and provisioning (`pkcs15-init`), plus a
  `pkcs11-spy` debugging module. Windows/macOS bridges
  (Minidriver, CryptoTokenKit) are separate drivers in-tree.

## Ideas worth taking

- **Hardware keys enter through PKCS#11, not native card code.**
  consider (P05). tam-ring would never speak APDUs; it would load
  OpenSC's module (via p11-kit discovery, p11-kit.md) and use
  standard calls. That keeps tam-ring's C17 surface small and puts
  card quirks in the one project maintained for them. Consider:
  no hardware-key requirement exists in the plans yet.
- **PIN as the card's own gate, user presence included.** consider
  (P09). PIV/OpenPGP cards require PIN entry (and touch on some
  keys) per signing operation. If tam-ring ever unlocks through a
  card, P09's native pinentry is the prompt surface — but the
  unlock model is Fred's open question, so consider only.
- **Provisioning is a separate tool from use.** adopt as a boundary
  (P05). `pkcs15-init` writes cards; the PKCS#11 module only
  reads/uses slots (`framework-pkcs15.c`,
  `framework-pkcs15init.c`). tam-ring should likewise never write
  to a token it merely consumes.
- **`pkcs11-spy` as the debugging model.** consider (P06). A proxy
  module that logs every PKCS#11 call is how OpenSC users debug
  "which app broke my card". A tam-ring equivalent for its own
  gpg/secret-tool calls would be a debug hook, not a feature.

## Things to avoid

- **Card-driver sprawl in tam-ring.** OpenSC supports dozens of
  cards precisely because each is a small pile of quirks. Any
  tam-ring code with a card name in it is a bug.
- **LGPL-2.1-or-later code.** Linking as a system module is fine;
  copying source into tam-ring is not. Ideas and interop only.
- **Assuming a card reader fleet.** Fred's machines are old laptops;
  most have no reader. Hardware unlock must never become the only
  path (same rule as TPM, tpm2-tools.md).
- **The Windows/macOS token bridges.** CryptoTokenKit and Minidriver
  code solve other platforms' problems; nothing to take.

## Where to look

- `src/pkcs11/pkcs11-global.c`: module entry, `C_GetFunctionList`.
- `src/pkcs11/framework-pkcs15.c`: PKCS#15-to-PKCS#11 mapping.
- `src/pkcs11/pkcs11-spy.c`: call-logging proxy module.
- `src/libopensc/`: card drivers (read one, e.g. PIV, not all).
- `doc/tools/`: `pkcs15-init`, `opensc-tool` man pages.
