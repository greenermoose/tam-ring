# Ideas from Padloc

Checked against the source: padloc/padloc master, commit 7b5204d (short;
`package.json` version 4.4.0), read 2026-12-19. `packages/core/src/crypto.ts`,
`container.ts`, and `vault.ts` read directly; GitHub API was rate-limited
during this slice, so the full commit SHA beyond the short form and the
pushed-at date are unverified here.

## What it is

- **Project:** Padloc, by MaKleSoft (Martin Kleinschrodt,
  `package.json` author).
- **Language and license:** TypeScript (PWA, Electron/Tauri, Cordova,
  browser extension, Node server workspaces). Licence resolved from
  `LICENSE.txt`: dual — AGPL-3.0 default (`LICENSE-AGPL.txt`;
  enterprise/ under Padloc Enterprise Source License 1.0). CSV's plain
  "AGPL-3.0" is incomplete: the enterprise directory is not AGPL.
- **Scope:** personal + shared (org) vaults, hosted or self-hosted server,
  local-only containers. Private vaults and shared vaults use the same
  container machinery with different accessors.
- **Security model, honestly:** containers encrypt with AES-GCM/CCM
  (256-bit, 128-bit tag) under keys derived via PBKDF2-SHA256
  (default 1,000,000 iterations, max 10,000,000 — `PBKDF2_ITER_DEFAULT/MAX`
  in `crypto.ts`); shared vaults wrap the vault key per accessor
  (RSA-OAEP/PSS params defined alongside). Params travel with ciphertext
  and are validated (`validate()` on every param class).

## Ideas worth taking

- **Crypto params stored with the ciphertext, and validated.**
  adopt (P02). `Container.setData` keeps `encryptionParams` + ciphertext
  together and only swaps both after encryption succeeds; param classes
  reject unknown algorithms/tag sizes. tam-ring's store should version
  its params and refuse what it cannot validate (P01 discipline).
- **Serialised updates.** adopt (P02). `_pendingDataUpdate` chains writes
  so "an earlier encryption cannot finish after a newer one"
  (`container.ts`). tam-ring's lock (P02/P04) is the C form of this.
- **Revision id for sync continuity.** consider. `Vault.revision` exists
  "for ensuring continuity when synchronizing" — the minimum a sync
  design needs; tam-ring has no sync until Fred decides.
- **Private and shared vaults, one container base.** consider (P01).
  `SharedContainer`/`Vault.unlock(account)` with accessor lists show how
  sharing composes; tam-ring v1 is single-user, so this stays a look-ahead.
- **Random IV *and* random additional data per seal.** consider (P02).
  `setData` generates both fresh; note the code's own comment that
  additionalData is meaningless at this layer — honest, and a warning
  not to fake-bind context that isn't bound yet.
- **Lock deletes the key.** adopt (P02/P06 hygiene). `BaseContainer.lock()`
  does `delete this._key`; `Vault.lock()` also drops items. tam-ring
  should zero-and-drop on lock/close the same way.

## Things to avoid

- **PBKDF2 as the only KDF story, at 1e6 iterations.** Workable, but
  memory-hard KDF (Argon2id/scrypt) is the stronger default to weigh;
  iteration counts also rot as hardware improves.
- **WebCrypto-shaped abstraction everywhere.** `CryptoProvider` indirection
  serves five platforms; tam-ring has one OS and can call libs directly.
- **AGPL + enterprise split.** Copying code means reading which side of
  `enterprise/` you are on; ideas transfer, code mostly does not.
- **Server-first sync (accounts, orgs, mail).** Self-hostable Padloc
  server is a product; tam-ring sync, if any, is Fred's open question.

## Where to look

- `LICENSE.txt`: AGPL default, enterprise carve-out.
- `packages/core/src/crypto.ts`: param classes, PBKDF2 defaults, provider iface.
- `packages/core/src/container.ts`: setData/getData/lock, update serialisation.
- `packages/core/src/vault.ts`: revision, unlock/commit/merge.
- `packages/app/src/lib/crypto.ts`, `packages/server/src/crypto/node.ts`: platform providers.
