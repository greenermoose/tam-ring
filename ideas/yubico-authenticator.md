# Ideas from Yubico Authenticator

Checked against the source: Yubico Authenticator 7.5.3-dev
(`version:` in `pubspec.yaml`), commit 2034804 (2026-12-14),
read 2026-12-19.

## What it is

- **Project:** Yubico Authenticator, Yubico
  (<https://github.com/Yubico/yubioath-flutter>). This resolves
  the CSV's "repo URL partial-verification": the Flutter tree is
  the current public source.
- **Language and licence (verified):** Dart/Flutter (plus a
  native `core/` library); Apache-2.0 (`LICENSE` is the Apache
  2.0 text). Resolves the CSV licence.
- **Scope:** a companion app for YubiKeys. OATH credentials
  (TOTP/HOTP) are stored in the key's OATH applet and codes are
  calculated on the device; the app also manages FIDO2/passkeys
  and PIV on the key, and device settings.
- **Status:** active (HEAD 2026-12-14).

## Ideas worth taking

- **Hardware-held TOTP: the secret never leaves the key.**
  consider (P02, P04). `OathCredential`/`OathCode` in
  `lib/oath/models.dart` carry `validFrom`/`validTo` from the
  device calculation (`lib/oath/state.dart`: `calculate`,
  `addAccount(Uri otpauth, ...)`); the desktop only displays
  what the key computed. This is the strongest tam-ring TOTP
  option in the survey — and it depends on Fred's open
  question 7 (passkey/TOTP scope) and on owning a YubiKey, so
  consider, not adopt.
- **Device password as its own management verb.** consider
  (P09). `lib/oath/keys.dart` names set/manage-password and
  remove-password actions separately from per-account entry;
  `lib/oath/features.dart` gates them behind a device feature
  flag. The unlock secret for the applet is managed, not
  re-typed into every form.
- **Touch-required enrolment flag.** consider (P07). `addAccount`
  takes `requireTouch`; adding a credential can demand physical
  presence on the key. The prompt-layer lesson: enrolment is a
  ceremony, generation is not.
- **otpauth URI in, account out.** consider (P04). The app
  accepts the standard URI (`addAccount(Uri otpauth, ...)`) and
  asks the `core/` library to store it on the device. Same
  interchange shape as pass-otp and GNOME Authenticator.
- **One app, three applets, feature flags between them.**
  consider (P06). `lib/fido/`, `lib/oath/` and `lib/piv/` are
  parallel feature modules over one device session. tam-ring
  should keep its FIDO/OATH concerns separable the same way,
  even if it only ever ships one.

## Things to avoid

- **Flutter/Electron weight in tam-ring's core.** Research
  lesson 7 (headless, old-hardware floor) rules this out for
  tam-ring itself; the app is a comparator and a fallback for
  users, not a dependency.
- **Assuming every user has a YubiKey OATH applet.** OnlyKey
  needs a clock set before TOTP at all (`onlykey-app.md`) and
  cheap keys vary. Document hardware-held TOTP; do not make it
  the only path (research lesson 2: never make the hardware
  the only unlock).
- **Sync fantasies.** There is none here — credentials are
  per-key by design. tam-ring must say the same plainly if it
  supports device-held codes: lose the key, re-enrol.
- **The older proprietary desktop app's reputation.** The CSV
  notes some listings called it proprietary; at HEAD the tree
  is Apache-2.0 in-tree. Judge the licence from `LICENSE`, as
  here, not from old listings.

## Where to look

- `lib/oath/models.dart`, `lib/oath/state.dart`: credential and
  code shapes, calculate/add flows.
- `lib/oath/keys.dart`, `lib/oath/features.dart`: device
  password management and feature gating.
- `lib/fido/`: passkey management beside OATH.
- `core/`: the native device library under the Dart UI.
- `pubspec.yaml`: version and dependency surface.
