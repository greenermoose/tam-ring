# Ideas from Enpass

No public source to check against: Enpass is proprietary with no public
repo, so this file is at the vendor-docs ceiling. Checked against vendor
sources found 2026-12-19: Enpass security whitepaper v1.4 (2025-08-22,
enpass.io/docs) and help.enpass.io vault/sync pages. Language, KDF
parameters, and client code were not available to read.

## What it is

- **Project:** Enpass, by Enpass Technologies Inc. (CSV notes Sinew
  origin as partial; current vendor naming is Enpass Technologies).
- **Language and license:** not publicly disclosed; proprietary/freemium.
  CSV's "Proprietary" stands; no LICENSE file exists to resolve.
- **Scope:** local vault file (`vault.enpassdb`, a SQLCipher-encrypted
  SQLite database per the whitepaper) synced through the user's own
  cloud storage — Dropbox, Google Drive, OneDrive, iCloud, Box, WebDAV,
  Nextcloud — plus optional keyfile as a second factor beside the master
  password. Linux desktop exists (6.12.x release notes, Wayland/X11).
- **Security model, honestly (vendor-stated):** the vault file is the
  asset; sync transports move ciphertext between the user's own stores.
  Whoever holds vault + password (+ keyfile if set) holds everything —
  there is no server-side rate limit or recovery to fall back on.

## Ideas worth taking

- **Encrypted file + user-chosen sync.** consider. This is the middle
  path the research file names for Tamlinux: no vendor account, the
  vault is one inspectable file, sync is the user's WebDAV/Nextcloud.
  Whether tam-ring does this at all is Fred's open sync question.
- **Optional keyfile as second factor.** consider (P02/P06). Splitting
  "something you know" from "something you have" raises offline-attack
  cost only if the file is truly independent; design must say what
  happens when it is lost (vendor now markets keyfile recovery for
  Business — a server feature tam-ring would not have).
- **Multiple vaults, each synced independently.** consider (P01). One
  vault per sync destination keeps blast radius and merge conflicts
  small. tam-ring config could name several stores the same way.
- **Whitepaper with file-format claims.** adopt (P06 honesty). Enpass
  publishes exactly what the vault file is (SQLCipher/SQLite). tam-ring
  should state its on-disk format as plainly in docs.
- **WebDAV sync to ownCloud/Nextcloud documented step by step.**
  consider. If tam-ring ever syncs, pointing at the user's own server
  beats a tam-ring-operated cloud, on fleet grounds alone.

## Things to avoid

- **SQLCipher as a hidden dependency.** Strong, but a bespoke
  crypto-DB stack is the opposite of tam-ring's "call gpg/secret-tool
  as programs" model.
- **Closed client, freemium gates.** Vault limits and feature pads are
  vendor business, not design guidance.
- **Keyfile support quietly weakening password rules.** Vendor docs tie
  keyfile use to lifting the minimum master-password length; combined
  factors must not become an excuse for a short password.
- **Per-vault separate cloud accounts.** Workable, but sync-conflict
  resolution is then the user's problem on every device.

## Where to look

- enpass.io/docs/security-whitepaper-enpass/vault.html: `vault.enpassdb`,
  SQLCipher/SQLite statement.
- help.enpass.io: "Creating & syncing vaults", WebDAV/ownCloud setup,
  vault management (Dropbox/Drive/OneDrive/iCloud/Box/WebDAV/Nextcloud).
- enpass.io/release-notes/linux: Linux 6.12.x, Wayland/X11 builds.
- No source list: proprietary, nothing public to read.
