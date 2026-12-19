# Ideas from OnlyKey App

Checked against the source: OnlyKey App 6.0.1 (`version` in
`package.json`), commit c279b10 (2026-12-12), read 2026-12-19.

## What it is

- **Project:** OnlyKey App, CryptoTrust
  (<https://github.com/trustcrypto/OnlyKey-App>).
- **Language and licence (verified from the licence file):**
  TypeScript/JavaScript (React, Vite 7, NW.js desktop runtime
  per README). Licence is `LICENSE.txt`: a custom BSD-style
  text, Copyright (c) 2017 CryptoTrust LLC, with the classic
  advertising acknowledgment and name-use clauses (clauses 3-6
  restrict endorsement and product naming). It is not plain
  BSD-2-Clause and has no SPDX identifier in-tree. This resolves
  the CSV's "licence unclear" as: read it before copying
  anything; do not treat it as BSD-2.
- **Scope:** setup/configuration app for OnlyKey/DUO devices:
  slots (password vault, FIDO2, OATH-TOTP, YubiKey OTP modes),
  PGP/SSH key loading, backup/restore, preferences.
- **Status:** active (HEAD 2026-12-12).

## Ideas worth taking

- **Set the device clock before TOTP can work.** consider
  (P04, P07). README: "The app is required on all systems where
  OATH-TOTP is used." In code, `src/api/device/OnlyKeyDevice.ts`
  sends OKSETTIME after keypad unlock ("so the device clock is
  set"; four big-endian unix-seconds bytes), and comments note
  firmware `set_time` stays silent until PIN entry
  (`src/components/LockScreen.tsx`). The tam-ring lesson is
  documentary: some authenticators cannot compute TOTP until
  something sets their clock, so FIDO2-only support does not
  silently cover their TOTP use (CSV relevance line). If
  tam-ring ever touches device-held TOTP, the clock step goes
  in the docs and the error messages.
- **Slot modes are mutually exclusive, enforced in the model.**
  consider (P04). `src/services/slot/slotConfigService.ts`
  throws "Set OATH-TOTP or Yubikey OTP per slot — not both."
  One mode per slot, rejected early. tam-ring config validation
  (P01) already follows this shape; keep it.
- **Timeouts are expected while locked; say so.** consider
  (P09). Tests and UI copy distinguish "device locked, PIN
  pending" from a transport failure (`OnlyKeyDevice.test.ts`:
  OKSETTIME-after-unlock case). Prompt UX that names the wait
  beats a bare timeout error.
- **Mock transport for the whole device protocol.** consider
  (P06). `src/api/transport/MockTransport.ts` stands in for
  firmware replies in tests. Same lesson as Solo's UDP mode:
  hardware paths need a fake that speaks the protocol.

## Things to avoid

- **Copying code under this licence without reading it.**
  The advertising/name clauses are benign for use but are not
  BSD-2; anything taken would need recording in UPSTREAM.md
  with the actual terms. Ideas and protocol facts only.
- **NW.js/Electron-class weight.** A browser-runtime desktop
  app is the opposite of tam-ring's headless floor (research
  lesson 7). Document the vendor app; do not aspire to it.
- **Debian packages for an Arch-first system.** README's Linux
  install path is a `.deb` with `debsig-verify` guidance.
  Tamlinux uses native Arch packaging (D200 guardrails);
  vendor `.deb`s are not a Tamlinux install route.
- **Assuming the app's slot model maps to tam-ring accounts.**
  Slots are a device keypad concept (tap colours/letters).
  tam-ring accounts are provider identities; conflating them
  would leak a hardware UI into the store format.

## Where to look

- `LICENSE.txt`: the actual licence text.
- `src/api/device/OnlyKeyDevice.ts`: OKSETTIME/set_time flow.
- `src/services/slot/slotConfigService.ts`: slot mode rules.
- `src/api/transport/MockTransport.ts`: test-double protocol.
- `README.md`: required-for-TOTP statement, install routes.
