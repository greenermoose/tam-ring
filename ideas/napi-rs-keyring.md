# Ideas from @napi-rs/keyring

Checked against the source: Brooooooklyn/keyring-node `main`
commit 8ef9a69 (2026-12-14), version 2.1.3, read 2026-12-19.

## What it is

- **Project:** `@napi-rs/keyring` (keyring-node), by Brooooooklyn
  and NAPI-RS contributors (<https://github.com/Brooooooklyn/keyring-node>).
- **Language and license:** Rust + TypeScript/JavaScript (NAPI-RS
  prebuilt native binaries); MIT, verified in `LICENSE`
  (Copyright 2020 N-API for Rust).
- **Scope:** Node.js binding over the keyring-rs ecosystem,
  positioned as the keytar successor: `new Entry(service, user)`,
  `setPassword`/`getPassword`/`deletePassword`, plus a
  `keytar`-compatible shim (`keytar.js`/`keytar.d.ts` in tree) and
  `AsyncEntry`/`withTarget` forms. On Linux it picks Secret
  Service first. Active; pushed 2026-12-14.
- **Principal developer:** Brooooooklyn (handle, per CSV).

## Ideas worth taking

- **Explicit store pinning kills silent fallback.** consider (P05).
  README "Linux backend selection": `Entry` tries Secret Service
  first and *silently* falls back to the kernel keyutils keyring;
  but `{ linux: { store: 'secret-service' } }` (or `'keyutils'`)
  makes the constructor throw when that store is unavailable —
  "no silent fallback". tam-ring conformance testing should pin
  stores exactly this way when probing Electron/Node clients, and
  tam-ring's own diagnostics should offer the same pin. (Owning a
  store at all is Fred's open question; the pinning shape is not
  dependent on it.)
- **Name the fallback's durability honestly.** consider (P05).
  README warns the keyutils store "is completely in-memory and
  will not persist across reboots" and advises Secret Service for
  anything that must survive restart. tam-ring must state the
  same kind of limit for whatever it offers — persistence is part
  of the contract, not a footnote.
- **Keytar-compatible shim, honestly labelled.** consider (P05).
  The repo ships `keytar.js` so archived-keytar callers
  (Electron apps) keep working over the new binding. tam-ring
  migration notes for old Electron apps need the same shim/mapping
  story: their `(service, account)` entries land in Secret
  Service with the same attribute names (see keytar.md).
- **Errors carry a machine-readable `code`.** consider (P04, P06).
  Every store error exposes `code`: the `keyring_core::Error`
  variant name or `GenericFailure`, with a README table
  (`NoStorageAccess` = locked/denied/prompt dismissed;
  `NoEntry` not thrown by get/delete, which return null/false).
  tam-ring's exit-status design should publish an equivalent table.
- **Target namespacing for the fallback store.** consider (P05).
  With keyutils pinned, `Entry.withTarget(target, …)` uses the
  target as the kernel key description "so distinct targets keep
  distinct credentials". A tam-ring store keyed only by
  (service, user) needs an equivalent namespace decision before
  it can host multiple homes for the same pair.

## Things to avoid

- **Silent fallback as the default.** The auto path (Secret
  Service → keyutils) changes where a secret lives and whether it
  survives reboot, without telling the app. Research lesson:
  tam-ring docs must name the actual store; never inherit this.
- **Prebuilt-binary distribution.** NAPI-RS ships per-platform
  `.node` binaries. Tamlinux builds bespoke packages from pinned
  clones with `make`; tam-ring must not adopt binary-blob uptake
  for its own components.
- **Positional-only API obscurity.** `new Entry(svc, user, opts)`
  with a platform-specific options bag is fine in JS; tam-ring's
  config/CLI must stay readable in plain words (P01).

## Where to look

- `README.md`: backend selection, pinning, keyutils durability
  note, error-code table.
- `src/lib.rs`, `src/entry.rs`, `src/async_entry.rs`,
  `src/entry_builder.rs`, `src/linux_credential_builder.rs`,
  `src/options.rs`: store resolution and pinning.
- `keytar.js`, `keytar.d.ts`: the compatibility shim surface.
- `index.d.ts`: typed public API (`Entry.withTarget`).
- `package.json`: version 2.1.3; `LICENSE`: MIT, verified.
