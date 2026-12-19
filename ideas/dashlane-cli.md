# Ideas from Dashlane CLI (dcli)

Checked against the source: Dashlane/dashlane-cli master, commit
0e7b87808e41caf267324eba423f6b2a2013e50f (2026-12-07), read 2026-12-19.
`src/modules/crypto/` read directly (hash, decrypt, keychainManager);
the linked crypto README path in the top README returned 404 at this
commit, so local-storage claims rest on the code read.

## What it is

- **Project:** Dashlane CLI (`dcli`), by Dashlane
  (<https://github.com/Dashlane/dashlane-cli>).
- **Language and license:** TypeScript/Node.js. Licence resolved:
  `LICENSE` is Apache-2.0 — CLI only; the Dashlane service is proprietary.
  CSV's split is correct.
- **Scope:** CLI over a proprietary cloud vault for terminal/server/CI:
  sync items, read secrets, `dl://` references (per docs), SSO/device
  registration, local SQLite config (`better-sqlite3`).
- **Security model, honestly:** a random local key is held in the OS
  keyring (`@napi-rs/keyring`, service `dashlane-cli`) and encrypts the
  local DB; master-password-derived keys (Argon2d params in
  `keychainManager.ts`: tCost 3, mCost 32768, salt len 16) protect the
  rest. AES-256-CBC + HMAC-SHA256 (`decryptAesCbcHmac256`) is
  encrypt-then-MAC with separate keys split from SHA-512(key).

## Ideas worth taking

- **Random local key in the OS keyring, DB encrypted with it.** adopt
  (P02/P05). `generateLocalKey()` (32 random bytes) +
  `setLocalKey/getLocalKey/deleteLocalKey` in `keychainManager.ts`.
  tam-ring equivalent: key material in Secret Service (P05), never a
  plaintext file next to the ciphertext it protects.
- **Fake transaction to reuse derivation params for the local key.**
  consider (P02). One derivation code path for both cloud and local
  secrets; tam-ring can similarly keep one "wrap a key" routine.
- **Verification before decryption.** adopt (P02). `decryptAesCbcHmac256`
  checks HMAC over IV+ciphertext and throws "mismatching signatures"
  before decrypting. tam-ring must authenticate-then-decrypt, not
  decrypt-then-hope.
- **Memoised derivation per method.** consider (P04). `decrypt()` caches
  the derived key promise keyed by derivation-method bytes, so a sync of
  many transactions derives once. Tam-ring's lock (P02) gives the same
  once-per-run property more simply.
- **Environment device credentials for CI.** consider (P06).
  `getEnvDeviceCredentials` lets unattended runs skip interactive
  device registration — tam-ring's non-interactive posture (P08) needs
  an equally explicit, opt-in form, never a silent one.
- **Stable secret references for scripts.** adopt (P04/P06 shape).
  `dl://` references make committable config name a secret without
  containing it; tam-ring's `tam-ring://` equivalent serves the same end.

## Things to avoid

- **Cloud vault as the store of record.** CLI is Apache-2.0, the vault
  is not; tam-ring must not inherit a service dependency.
- **XML transaction payloads.** `decryptTransaction` inflates raw-deflate
  XML and `xml2json`s it — legacy wire format, not a model.
- **Node/pkg bundling.** `yarn pkg` per-platform Node binaries are the
  opposite of a C17 binary installed by `make install`.
- **Keychain write failures swallowed into callbacks.** `setLocalKey`
  reports via callback; tam-ring must surface a failed store write as a
  visible error and non-zero exit.

## Where to look

- `src/modules/crypto/keychainManager.ts`: local key, keyring, Argon2d params.
- `src/modules/crypto/decrypt.ts`: AES-CBC-HMAC, memoised derivation.
- `src/modules/crypto/hash.ts`, `encrypt.ts`, `types.ts`: primitives/formats.
- `src/command-handlers/sync.ts`: sync entry point.
- `README.md`: build/bundle, "private data stored" pointer (404 at HEAD).
