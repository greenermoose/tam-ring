# Ideas from git-credential-store

Checked against the source: git.git master, commit 2b8f67c,
`builtin/credential-store.c` and
`Documentation/git-credential-store.adoc`, read 2026-12-19.

## What it is

- **Project:** git-credential-store, part of the Git project
  (<https://github.com/git/git>).
- **Language and license:** C. GPL-2.0-only (Git tree `COPYING`).
- **Scope:** the simplest possible credential helper: credentials as
  plaintext URLs (`https://user:pass@example.com`, one per line) in
  `~/.git-credentials` or `$XDG_CONFIG_HOME/git/credentials`. The
  file's permissions are tightened, but the content is unencrypted.
  Its own manual leads with the warning: "Using this helper will
  store your passwords unencrypted on disk, protected only by
  filesystem permissions."

## Ideas worth taking

- **The manual's honesty as a template.** consider (P06). Every
  tam-ring fallback that is weaker than the encrypted store should
  carry the same first-paragraph warning, in the manual and at the
  point of use — not a footnote. The store helper exists for decades
  because it is simple; tam-ring's equivalents (if any) should be
  equally explicit about what they are not.
- **Lock the file during read-modify-write.** adopt (P02). Even this
  minimal helper takes `hold_lock_file_for_update_timeout` with a
  configurable timeout (`credentialstore.lockTimeout`, defaulting
  from the deprecated `lockTimeoutMs`) and dies with a clear message
  if it cannot get the lock. tam-ring's per-account lock (P02)
  already follows this; the timeout-with-named-error shape is worth
  keeping wherever tam-ring rewrites a whole file.
- **First match wins, erase everywhere.** consider (P01). Lookup
  reads files in precedence order and returns the first match;
  `erase` removes matching entries from *all* files. For tam-ring
  config/import layers: reads may layer, revocation must not be
  layerable — `revoke` (P06) must clear every place a secret was
  written, or it has not revoked anything.
- **URL-escaping on write.** consider (P02). `store_credential_file`
  URL-encodes username, password and host (`strbuf_addstr_urlencode`)
  so delimiters in a password cannot corrupt the line format. Any
  tam-ring plain-text interchange format (import/export, dump) needs
  the same discipline: encode structurally, never concatenate.

## Things to avoid

- **Plaintext passwords on disk, protected only by permissions.**
  reject. This is the anti-pattern tam-ring exists to replace;
  permissions stop other users, not a backup, a sync folder, a
  stolen disk or any same-user process. If tam-ring ever offers a
  plaintext mode it must be opt-in, loudly named, and never a
  silent fallback when an encrypted backend fails.
- **Credentials embedded in URLs as the storage format.** The line
  format leaks secrets into shell history, `ps`, error messages and
  editor files (the manual even warns "Do not view or edit the file
  with editors" — advice no format survives). tam-ring records stay
  structured values passed on stdin/stdout, never URLs.
- **"No other kinds of lines allowed" formats.** A file that breaks
  on a comment line will break in users' hands. tam-ring formats
  should fail with a named error at a named line, or skip inert
  lines deliberately — not silently ignore ("some may be silently
  ignored" is the worst of both).

## Where to look

- `Documentation/git-credential-store.adoc`: the warning, file
  precedence, storage format.
- `builtin/credential-store.c`: `parse_credential_file`,
  `store_credential_file`, lock handling in `store_credential`.
- `Documentation/gitcredentials.txt`: the helper protocol every
  helper shares.
