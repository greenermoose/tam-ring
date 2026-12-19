# Ideas from Buttercup

Checked against the source: buttercup/buttercup-desktop master, commit
cb98fe711b555fb1b0e3f7ffdc3a85cd844d7307 (2025-03-04, "Announce project
closure"; repo archived), read 2026-12-19. `README.md`, `LICENSE`, and
`source/main/services/export.ts` read directly. The vault crypto itself
lives in the separate `buttercup` core library (imported as `buttercup`),
which was not read here — flagged, not claimed.

## What it is

- **Project:** Buttercup Desktop, by Buttercup contributors
  (<https://github.com/buttercup/buttercup-desktop>).
- **Language and license:** TypeScript/Node.js/Electron. Licence
  resolved: `LICENSE` is GPL-3.0 (GitHub SPDX GPL-3.0). CSV correct.
- **Scope:** cross-platform vault in `.bcup` files on local filesystem,
  Dropbox, Google Drive, or any WebDAV service (Nextcloud/ownCloud);
  current stable is v2 (README). Project closed 2025-03; repos becoming
  public archives, issues/PRs ignored.
- **Security model, honestly:** vault primary password is the whole
  defence ("only as strong as the weakest component" — README's own
  warning, with password-hygiene guidance). Sync moves the encrypted
  file; whoever gets file + password wins. Closure adds a second honest
  fact: the vaults now outlive their only maintained client.

## Ideas worth taking

- **Vault file over user-chosen transports.** consider. Local/Dropbox/
  Drive/WebDAV as equals, file always ciphertext — the Enpass middle
  path, open-sourced. If tam-ring syncs at all, Fred's choice; the file-
  first shape is the part worth keeping.
- **CSV export as an advertised feature.** adopt (P06). `export.ts`
  writes via a save dialog with overwrite confirmation. tam-ring dump
  should be equally first-class — and Buttercup's death makes the point:
  export is what users keep when a project ends.
- **Show-source description before saving.** consider (P06).
  `getSourceDescription(sourceID)` names where data came from in UI
  text. tam-ring diagnostics (P01 `printenv`) should name the store in
  use the same way, never "the vault".
- **Plain-language threat guidance in the README.** adopt (P06 docs).
  Buttercup tells users the primary password is the security level and
  warns against example-vault leaks. tam-ring docs owe the same candour
  about unlocked-store exposure.
- **v1→v2 upgrade called out.** consider (P06). README steers v1 users
  to v2 and marks v1 unmaintained — format migration as a documented,
  supported path, relevant to tam-ring store versioning (P02).

## Things to avoid

- **Electron vault on old hardware.** Research file already calls this
  the footprint counter-example; closure leaves it unmaintained too.
- **Companion-core opacity (from the desktop repo).** Crypto in a
  separate package means the GUI repo alone cannot be audited end to
  end; tam-ring keeps store+CLI in one tree.
- **Drop-in-the-bucket sync sources.** Each transport (Dropbox, Drive,
  WebDAV) is a conflict/partial-write surface; a vault-file sync needs
  the revision discipline Padloc shows, or none.
- **Dying as the migration plan.** No maintained importer/exporter
  contract survives closure; tam-ring formats must be documented well
  enough to outlive tam-ring (P06).

## Where to look

- `README.md`: closure banner, `.bcup` sources, v2 status, precautions.
- `LICENSE`: GPL-3.0 text.
- `source/main/services/export.ts`: CSV export flow, save dialog.
- `source/main/services/buttercup.ts` (imported `exportVault`,
  `getSourceDescription`): seam to the core library — read there next.
- GitHub: repo archived, HEAD cb98fe7 "Announce project closure".
