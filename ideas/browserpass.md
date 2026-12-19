# Ideas from Browserpass

Checked against the source: browserpass-extension 3.13.0 (`.version`),
commit dcdd297 (2026-10-17), and browserpass-native 3.1.2 (`.version`),
commit 7c62896 (2026-09-19), read 2026-12-19.

## What it is

- **Project:** Browserpass, browserpass contributors
  (<https://github.com/browserpass/browserpass-extension> and
  `browserpass/browserpass-native`).
- **Language and licence (verified):** JavaScript extension; Go
  native host. ISC (`LICENSE` in both repos: "Permission to use,
  copy, modify, and/or distribute ... with or without fee").
  Resolves the CSV line for both halves.
- **Scope:** browser extension talks to a separate native-messaging
  host that reads/writes a pass store with `gpg` subprocesses.

## Ideas worth taking

- **A narrow, versioned host protocol.** adopt (P06 hardening
  principle). `PROTOCOL.md` in browserpass-native defines ok/error
  envelopes, an integer app version `(MAJOR*1000000)+(MINOR*1000)+
  PATCH`, and numbered error codes (10-32) with named params
  (`message`, `storeId`, `file`, ...). Any tam-ring helper a browser
  or picker talks to should be spec'd at this level, not ad hoc JSON.
- **Extension and host as separate programs, separately versioned.**
  adopt (P07-P09 shape). The extension cannot decrypt; the host
  cannot touch the DOM. tam-ring's prompt/askpass split (P09) is the
  same boundary: the privileged half stays small and auditable.
- **Domain matching in the extension, decryption only on demand.**
  consider. `src/background.js` counts matches by tab domain
  (`matchedPasswordsCount`) and refuses non-real URLs
  (`^(chrome|about):`); the host's `fetch` decrypts one `.gpg` file
  per request (`request/fetch.go`). A browser-fill feature needs
  Fred's decision; the match-then-decrypt-one shape is the model.
- **Settings precedence stated in one place.** consider (P01).
  `PROTOCOL.md` ranks: per-entry file params > store
  `.browserpass.json` > extension options > shipped defaults.
  tam-ring's P01 "each setting given once, no hidden precedence"
  (pizauth.md) is stricter; Browserpass shows the layered alternative
  and its cost: precedence bugs hide in the layers.
- **Validate the gpg binary path before use.** adopt (P02).
  `helpers.ValidateGpgBinary` runs `gpg --version` on the configured
  path; an unconfigured path is auto-detected from a fixed priority
  list (`gpg2`, `gpg`, `/usr/bin/...`). tam-ring should never exec a
  config-supplied gpg path unvalidated.

## Things to avoid

- **Settings from per-entry file parameters.** Letting a `.gpg` file
  set `autosubmit: true` means the store data drives behaviour; a
  synced/shared store can then change how a fill behaves.
- **The host writing the store from browser requests**
  (`request/save.go`, `delete.go`) without a confirmation step in
  the host itself. Writes initiated by web content need a local,
  visible confirm.
- **Two repos, two version numbers, one product.** The 3.13.0/3.1.2
  split works for Browserpass; tam-ring should keep one VERSION.

## Where to look

- `browserpass-native/PROTOCOL.md`: the whole contract.
- `browserpass-native/request/{fetch,save,list,configure}.go`,
  `helpers/helpers.go`: `GpgDecryptFile`, recipient lookup from
  `.gpg-id`.
- `browserpass-extension/src/background.js`: domain matching,
  field parsing (`parseLogin`), OTP lines.
