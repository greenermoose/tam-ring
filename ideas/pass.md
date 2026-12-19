# Ideas from pass

Checked against the source: password-store master, commit f554f79
(2026-10-27), read 2026-12-19. CSV said 1.7.4, slow-moving; the
checked-out tree is newer than that tag line.

## What it is

- **Project:** pass, by Jason A. Donenfeld
  (<https://git.zx2c4.com/password-store>). Principal developer as in
  the CSV; `COPYING` names Donenfeld 2012-2016.
- **Language and licence (verified):** Bash, GPL-2.0-or-later
  (`COPYING`: "either version 2 ... or any later version"; the script
  header in `src/password-store.sh` says GPLv2+). Resolves the CSV flag.
- **Scope:** one GPG-encrypted file per secret under
  `$HOME/.password-store` (default), path is the entry name, optional
  git versioning inside the store, clipboard copy with a timed clear.

## Ideas worth taking

- **`umask 077` by default.** adopt (P02). `PASSWORD_STORE_UMASK:-077`
  is the first line after the header in `src/password-store.sh`.
  tam-ring's store files should never be group/world-readable by
  accident of the caller's umask.
- **Git ceiling so a store inside another repo stays separate.**
  adopt (P02). pass unsets the caller's `GIT_*` variables and exports
  `GIT_CEILING_DIRECTORIES="$PREFIX/.."`. tam-ring calls git nowhere
  yet, but any future store-sync helper must not let a parent repo
  swallow the store (or vice versa).
- **Secrets on stdin/stdout, never argv.** adopt (P02, already the
  oama pattern). `cmd_insert`/`cmd_show` pipe through `gpg`; nothing
  secret is in `ps` output.
- **Per-directory `.gpg-id` recipient lists.** consider. Recipients
  are found by walking up from the entry's directory
  (`set_gpg_recipients` in `src/password-store.sh`), so a subtree can
  carry its own team. This is the pass-format sharing model; whether
  tam-ring's store is pass-format is Fred's open format question, so
  no verdict beyond consider.
- **Clipboard with a timed clear (`PASSWORD_STORE_CLIP_TIME`,
  default 45s in `clip()`).** consider (P04 app-password accounts).
  tam-ring prints tokens for mail tools rather than clipping them, but
  any future `show`-to-clipboard convenience should copy this expiry
  discipline, and clear only if the clipboard still holds our text.
- **Extensions directory.** consider (P06). pass loads extension
  scripts from `$PREFIX/.extensions` (`password-store-extensions`).
  A hook-shaped extension point, smaller than a plugin ABI.

## Things to avoid

- **Bash string-built command lines.** Thousands of expansions of user
  paths into `gpg`/`git` argv; safe enough in shell with quoting, but
  tam-ring is C17 and must keep the P06 rule (values in environment,
  never a built shell line).
- **Optional `.sig` signing only when `PASSWORD_STORE_SIGNING_KEY`
  is set** (`verify_file`). Unsigned recipient lists are the default;
  QtPass's signed `.gpg-id` (see qtpass.md) shows the stricter path.
- **`tree(1)` dependency for listing, `xclip`/`xsel` for clipboard.**
  Listing a directory should not need an external program.

## Where to look

- `src/password-store.sh`: `cmd_show` (358), `cmd_insert` (426),
  `cmd_generate` (502), `cmd_init` (311), `clip()` (157),
  `set_gpg_recipients`, `git_add_file()`.
- `COPYING`, `Makefile`: licence and the 1.7.x release line.
