# Ideas from transcrypt

Checked against the source: transcrypt 2.3.3-pre (script `VERSION`),
commit 1b59c8e (2026-07-21), read 2026-12-19. `LICENSE` read: MIT
(Murty/Schaefer/Gilk), matching the CSV.

## What it is

- **Project:** transcrypt, by Aaron Bull Schaefer (elasticdog) and
  contributors.
- **Language and license:** Bash (one readable script, ~1000 lines),
  MIT. Needs git + OpenSSL (+ `column`); GnuPG optional for exporting
  configuration.
- **Scope:** like git-crypt, transparent clean/smudge encryption of
  chosen files in git, but symmetric-only: one shared password,
  OpenSSL `enc -aes-256-cbc` (default cipher, `-md MD5`), decrypting
  to plaintext in the worktree. Setup is interactive or flag-driven
  (`transcrypt`, `--init`, `--rekey`, `--upgrade`, `git ls-crypt`),
  and the script need not stay installed after configuring a repo —
  the filters call `openssl` directly.

## Ideas worth taking

- **One readable script, no compilation, no install-after-setup.**
  consider (P06). The whole design fits in a single Bash file a user
  can audit in an afternoon, and removing the tool leaves working
  filters. Tamlinux's ethos (Lua/shell, small C) points the same way
  for any git helper tam-ring might document: prefer a script a Fred
  can read over a binary he cannot.
- **Per-file deterministic salt via HMAC.** consider (P02, as a
  cautionary design). `get_salt()` in `transcrypt` derives each
  file's salt from HMAC-SHA256 keyed with `filename:password` over the
  content, taking the last 16 bytes — so unchanged files re-encrypt
  identically (git stays quiet) without a shared static salt. Same
  family as git-crypt's synthetic IV; cite both when explaining
  deterministic-but-not-leaking encryption for diffable files.
- **Safety checks before clobbering config, and a per-repo upgrade.**
  consider (P06). `transcrypt --upgrade` rewrites a repo's filters to
  the installed version (CHANGELOG "Steps to Upgrade"), and setup
  refuses to duplicate existing configuration. Any tam-ring helper
  that writes git config should copy that paranoia.
- **List what is protected.** consider (P06 docs):
  `git ls-crypt` enumerates encrypted files from `.gitattributes`.
  Cheap, and it answers "what would leak if this repo were pushed?".

## Things to avoid

- **The cryptography.** `openssl enc -aes-256-cbc -md MD5` with a
  password-derived key is unauthenticated, MD5-based KDF, CBC without
  a MAC, plus a hand-rolled `Salted__` prefix workaround for OpenSSL 3
  (`is_salt_prefix_workaround_required`). Fine for a 2011-era script;
  never copy into tam-ring, and say plainly why plaintext worktree +
  no integrity is only for low-stakes files.
- **One shared password for the whole repo.** Everyone who can
  decrypt can re-encrypt and share; no per-person revocation except
  rekeying everyone. git-crypt/ejson per-recipient keys are strictly
  better; the shared-password model is the weakness to name.
- **Password on the command line / in git config.** transcrypt stores
  the password in local git config (`transcrypt.password`) — local-only,
  but a reminder that tam-ring must never put secrets in config files
  it writes (P01 refuses ambiguous config instead).
- **Bash sprawl for security-critical paths.** One file is readable;
  it is still ~1000 lines of string handling around `openssl`. tam-ring
  stays C17 + `gpg`/`curl` programs.

## Where to look

- `transcrypt` (the script): `DEFAULT_CIPHER`, `get_salt()`,
  encrypt/decrypt filter functions, OpenSSL-3 salt workaround,
  `--rekey`/`--upgrade`, `validate_cipher()`.
- `README.md`: Salt Generation section, design comparison to git-crypt.
- `CHANGELOG.md`: per-repo upgrade procedure; `man/`: the man page.
