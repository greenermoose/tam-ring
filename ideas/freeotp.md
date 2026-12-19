# Ideas from FreeOTP

Checked against the source: freeotp-android commit 8ad601d
(pushed 2026-11-03) and freeotp-ios commit 507bf3d (pushed
2026-12-02), read 2026-12-19.

## What it is

- **Project:** FreeOTP, Red Hat (org `freeotp`),
  <https://github.com/freeotp/freeotp-android> and
  <https://github.com/freeotp/freeotp-ios>. The CSV's bare
  `https://github.com/freeotp` is an org page; the two
  platform repos above are the sources.
- **Language and license:** Java (Android), Swift (iOS).
  `COPYING` in each repo verified via the GitHub licence API:
  Apache-2.0 in both. Resolves the CSV's "Apache-2.0" and its
  "repo URL and languages partial-verification" flags.
- **Scope:** a minimal HOTP (RFC 4226) / TOTP (RFC 6238)
  authenticator: QR/manual enrolment, no account, no cloud —
  "no proprietary server-side component is necessary"
  (README). Android encrypts token secrets with a master key
  held in the platform keystore (`encryptor/` package);
  iOS uses the Apple Keychain interface.
- **Status:** active on both platforms (pushed Nov/Dec 2026).

## Ideas worth taking

- **No-account, no-cloud posture, stated in one sentence.**
  adopt (P01, P06 style). FreeOTP's README leads with open
  standards and the absence of a server. If tam-ring gains any
  TOTP scope (open question 7), that posture — local store,
  standards-based codes, nothing phoning home — is the model;
  it also matches tam-ring's current no-daemon CLI shape.
- **`otpauth://` URI parsing with rejection of unsafe forms.**
  consider (P06/P09). `Token.java` (Android) defines
  `UnsafeUriException`/`UnsafeSecretException`/
  `UnsafeDigitsException`/`UnsafeAlgorithmException` beside
  `Invalid*` counterparts, and tests `TokenUriInvalidTest`,
  `TokenRFC4226Test`, `TokenRFC6238Test`. Enrolment input is
  validated as untrusted — tam-ring import (if any) should
  reject, not sanitise-and-keep, malformed seeds.
- **Master key in platform keystore, data encrypted under it.**
  consider (P02). `encryptor/MasterKey.java`,
  `EncryptedKey.java`, `Encryptor.java` (Android tests:
  `MasterKeyTest`, `EncryptedKeyTest`) wrap token secrets
  under a keystore-held master key. This is Chromium's Linux
  pattern again (see chromium-password-manager.md) and feeds
  the same open P02 question: key in Secret Service, or
  passphrase-derived?
- **Backup/restore as an explicit user act.** consider (P06).
  `BackupsFragment`, `TokenBackupAgent`, restore dialogs, and
  iOS's reliance on encrypted Apple backups ("FreeOTP Backup
  and Restore requires enabling encrypted backups", iOS
  README). tam-ring should likewise make backup an opt-in,
  encrypted-by-default act, never a silent sync.

## Things to avoid

- **Mobile keystore semantics.** Android KeyStore /
  `EncryptedKeyTest` behaviour and iOS Keychain access groups
  are platform-specific; tam-ring on Linux has neither. Do not
  let "the platform holds the key" quietly become tam-ring's
  unlock model (Fred's open question).
- **Token export via device backup implication.** FreeOTP's
  iOS backup story depends on the OS backup being encrypted —
  a caveat users miss. tam-ring dump/restore must state its
  encryption plainly (P06), not delegate it to the desktop's
  backup tool.
- **Java/Swift and mobile UI weight.** No argument for either
  in a C17 + libtam core; FreeOTP is a posture and parsing
  reference only.

## Where to look

- `README.md` (both repos): standards claim, permissions
  table (Android: camera optional, internet optional).
- Android `mobile/src/main/java/org/fedorahosted/freeotp/Token.java`:
  URI parsing, unsafe/invalid exception split, RFC 4226/6238.
- Android `.../encryptor/MasterKey.java`, `EncryptedKey.java`,
  `Encryptor.java`: keystore master-key wrapping.
- Android tests: `TokenUriInvalidTest`, `TokenRFC6238Test`,
  `MasterKeyTest`, `EncryptedKeyCipherSpecTest`.
- `COPYING` (both repos): verified Apache-2.0.
