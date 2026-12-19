# Ideas from KeeWeb

Checked against the source: KeeWeb 1.18.9 (`package.json`), commit
ad7891d (2026-05-07), read 2026-12-19. Last commit in the shallow
clone is a build-run removal; maintenance pace is slow/uncertain,
as the CSV flagged.

## What it is

- **Project:** KeeWeb, by Dimitri Witkowski (antelle) and
  contributors (<https://github.com/keeweb/keeweb>).
- **Language and licence (verified):** JavaScript (browser app /
  Electron desktop), MIT (`LICENSE`, Antelle 2021). Resolves the CSV
  line; dependency licences are listed separately in `DEPS-LICENSE`.
- **Scope:** KDBX vaults opened client-side in the browser (or
  Electron shell) via the `kdbxweb` library, vault file kept in
  user-chosen cloud storage (Google Drive, Dropbox, WebDAV, local).

## Ideas worth taking

- **`ProtectedValue`: secrets as objects, not strings.** consider
  (P06 wiping audit). `app/scripts/util/kdbxweb/protected-value-ex.js`
  wraps `kdbxweb.ProtectedValue` so fields stay protected until
  rendered, with `forEachChar` iteration instead of plain-text
  copies. tam-ring's C analogue is the P06 rule (wipe every secret
  buffer); KeeWeb shows the API-level version of the same idea.
- **File-kind detection by magic bytes before parsing.**
  consider (P02/P06). `app/scripts/views/open-view.js` sniffs
  `Signatures.FileMagic`/`Sig2Kdb`/`Sig2Kdbx` and even falls back to
  XML-text detection. A tam-ring import path should identify a store
  by content, never by filename extension alone.
- **Vault file as the only synced artefact; transport is a slot.**
  consider (sync — Fred's open question). Storage providers
  (`app/scripts/storage/`) all implement the same file interface;
  the vault is encrypted before any of them sees it. Same lesson as
  AuthPass, reached from the browser side.
- **Hardware-encryption emulation hook** (`Electron` dev script:
  `KEEWEB_EMULATE_HARDWARE_ENCRYPTION=persistent`). consider (P08)
  only as a testing idea: a fake hardware factor for CI, cf. the
  research file's SoftHSMv2 test-double note.

## Things to avoid

- **A vault that runs in a web page.** The browser/Electron attack
  surface (extensions, XSS in adjacent origins, a huge JS supply
  chain) is the opposite of tam-ring's small-C-binary model. The
  research file calls web/Electron vaults a footprint and surface
  counter-example; agree.
- **Electron 13-era pinned dependencies** (`package.json`:
  `"electron": "^13.6.9"`). Stale by years at the checked commit;
  a password tool must not sit on an unmaintained browser engine.
- **Cloud-drive-first onboarding.** As with AuthPass: user-chosen
  storage, never an account the tool requires.
- **MIT code reuse without the DEPS-LICENSE check.** `kdbxweb` and
  friends carry their own terms; read `DEPS-LICENSE` before lifting
  anything.

## Where to look

- `app/scripts/util/kdbxweb/protected-value-ex.js`: protected values.
- `app/scripts/views/open-view.js`: magic-byte detection, unlock.
- `app/scripts/storage/`: storage provider interface.
- `LICENSE`, `DEPS-LICENSE`, `package.json` (version/deps).
