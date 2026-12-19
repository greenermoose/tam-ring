# Ideas from Firefox Lockwise

Checked against the source: lockwise-android, commit d3c0511
(2020-12-10, "Set versionCode to 6584"), read 2026-12-19, from
<https://github.com/mozilla-lockwise/lockwise-android> (the
mozilla-lockwise org; sibling repos lockwise-ios, lockwise-addon).
Resolves the CSV "no public repo / language+licence partial": public
repos exist, and `LICENSE` is MPL-2.0 (per-file headers too).

## What it is

- **Project:** Firefox Lockwise standalone apps (formerly Lockbox),
  Mozilla. Desktop Lockwise was in-tree in Firefox; this file is
  about the standalone phone apps per the CSV row.
- **Language and license:** Kotlin/Android (this repo), Swift/iOS,
  JS add-on; MPL-2.0 verified in `LICENSE` and file headers.
- **Scope:** a synced view over Firefox's logins collection. The
  app holds FxA OAuth credentials (`model/SyncCredentials.kt`:
  access token with OAuth scoped key → `kid` + sync key, token
  server URL), opens the application-services logins storage
  (`store/DataStore.kt`, `AsyncLoginsStorage`), and presents
  `ServerPassword` records with lock/unlock/sync states, biometric
  unlock (`store/FingerprintStore.kt`) and autofill. Encryption
  itself (AES-256-GCM under keys derived from the Firefox Account
  via the one-password/PBKDF2/HKDF chain) lives in
  application-services/Firefox Sync, not in this app — an honest
  limit of what this repo evidences.
- **Status:** dead as a standalone app; Mozilla ended support
  2021-12-13, folded into Firefox mobile browsers (CSV).

## Ideas worth taking

- **Explicit Locked/Unlocked/Syncing states, user-visible.**
  adopt (P02/P06). `DataStore.State` (Unprepared/Locked/Unlocked/
  Errored) plus `SyncState` drive the UI; locking clears the item
  list (`clearItemList` on Locked). tam-ring should likewise be
  able to say "locked" plainly (research lesson 2: visible locked
  state in tam-pane) and drop cached secrets on lock.
- **Biometric unlock as a gate over a separately-held key.**
  consider (P02/P09). AndroidKeyStore-backed keys that cannot be
  exported (`docs/architecture/sec-apis.md`) gate access without
  the app ever holding raw key material. tam-ring's analogue is a
  hardware-key/TPM-optional unlock (Q3) feeding P09 pinentry — the
  mechanism differs, the shape (platform-held wrapping key) is the
  same. Dependent on Q3 — consider.
- **Thin client over a shared storage engine.** consider (P05).
  The app is UI + state machine over `mozilla.components`/
  application-services logins storage; sync crypto was not
  reinvented per-app. If tam-ring ever speaks Secret Service (Q2),
  it should be a thin face over its P02 core, not a second store.
- **Reset/logout that actually forgets.** adopt (P06). `Reset`
  action + credentials update path (`UpdateSyncCredentials`) drops
  the sync key rather than hiding records. tam-ring `revoke`
  (P06, pizauth pattern) should likewise delete token material,
  not mark-and-keep.

## Things to avoid

- **A credential holder only usable through one vendor account.**
  reject. With FxA gone/rotated, the standalone app had no local
  store of its own to fall back on; records lived in Firefox Sync
  only. tam-ring's store must work accountlessly (P02 local file);
  sync is an added layer (Q6), never the substrate.
- **Sync-first presentation with silent states.** reject. Syncing
  vs NotSyncing existed, but the app's value vanished offline or
  signed-out. tam-ring reports errors as exit statuses (pizauth
  transient/permanent split, P04) instead of an empty list.
- **Telemetry as a load-bearing subsystem.** reject.
  `docs/metrics.md` (Glean events) is a whole parallel surface for
  a password app. tam-ring: no telemetry; optional user hooks only (P06).
- **Rebuilding Firefox Sync crypto from the app side.** reject.
  The interesting crypto (onepw → PBKDF2 → HKDF → AES-256-GCM
  record keys) is in application-services and Firefox, not here;
  tam-ring must not copy this app's assumptions without reading
  that code (flagged unresolved below).

## Where to look

- `app/src/main/java/mozilla/lockbox/store/DataStore.kt`: state
  machine, lock/unlock/sync/reset actions.
- `model/SyncCredentials.kt`: FxA scoped-key → kid + sync key.
- `store/FingerprintStore.kt`, `docs/architecture/sec-apis.md`:
  AndroidKeyStore gating.
- `docs/metrics.md`: telemetry scope (what not to build).
- For the actual record crypto: application-services logins
  storage and Firefox's Sync crypto docs — not read here.
