# Ideas from git-credential-netrc

Checked against the source: git.git master, commit 2b8f67c,
`contrib/credential/netrc/git-credential-netrc.perl` (version 0.2 in
the file), read 2026-12-19.

## What it is

- **Project:** git-credential-netrc, a contrib helper in the Git
  project (<https://github.com/git/git>), by Ted Zlatanov
  (`tzz@lifelogs.com`, per its help text).
- **Language and license:** Perl — **unresolved conflict.** The
  helper's own help text says "License: BSD", while the Git tree
  `COPYING` is GPL-2.0-only and the file carries no licence header.
  The CSV's "GPL-2.0-only (Git tree; per-file check needed)" stands;
  do not treat either reading as settled without asking the author.
- **Scope:** a read-only (`get`-only) helper that answers Git's
  credential queries from `.netrc`/`authinfo`-style files, optionally
  GPG-encrypted (`.netrc.gpg`). One encrypted file can serve many
  tools (curl, wget, Emacs), not just Git.

## Ideas worth taking

- **Encrypted flat file as the headless floor.** consider (P02/P05).
  Where there is no D-Bus Secret Service (VT, SSH, old machines), a
  single GPG-encrypted file that other tools already understand is
  the fallback that actually works. tam-ring's GPG backend (P02) is
  the same instinct with a tam-ring-native format; netrc import/
  export compatibility is worth considering for interop, not as the
  native store.
- **Decrypted before parsing, never by the shell.** consider (P05).
  Files ending `.gpg` are decrypted (program from `gpg.program`
  config, default `gpg`) and piped into the parser; the password
  never touches a command line. Same rule as oama's gpg-on-stdin
  (ideas/oama.md): the decrypting program is named, its stdin/stdout
  are the channel.
- **First match across ordered files.** consider (P01). Multiple
  `-f` files are searched in order, first matching entry returned;
  defaults are `.authinfo.gpg`, `.netrc.gpg`, `.authinfo`, `.netrc`
  in $HOME. Layered read with explicit precedence is a fair import
  model — provided tam-ring's own config keeps its strict
  refuse-unknown, refuse-twice discipline (P01) for native files.
- **Permission-checking with an explicit override.** consider (P06).
  The helper refuses files with bad ownership/permissions unless
  `-k|--insecure` is given. tam-ring's P01 refusal of a world-readable
  config containing `client_secret` is the same shape: refuse by
  default, and make any override a named, deliberate flag.

## Things to avoid

- **Get-only as a design.** reject for tam-ring native storage. A
  helper that can read but never store/erase forces a second tool
  for the write half and makes revocation an edit-the-file exercise.
  Interop import: yes. Native model: no.
- **Token-mapping sprawl.** The `%tmap`/`%rmap` machinery accepts
  `port` for `protocol`, `login`/`user` for `username`, and silently
  ignores unknown query tokens. Forgiving input is convenient for a
  contrib script; tam-ring's config contract is the opposite (P01:
  unknown key is an error naming the key). Do not import the
  silently-ignore habit.
- **A new runtime language for one helper.** Perl is fine in Git's
  contrib tree; tam-ring writes C17 with libtam and Lua 5.5 scripts.
  The idea (netrc interop) travels; the implementation language does
  not.
- **The unresolved licence.** Nothing from this file should be
  copied until the BSD-vs-GPL-2.0 conflict is resolved; ideas only,
  which is all this note takes.

## Where to look

- `contrib/credential/netrc/git-credential-netrc.perl`: option
  handling, `%options{tmap}`, the `.gpg` decryption path, the
  first-match search.
- `Documentation/gitcredentials.txt`: the helper protocol it speaks.
- The netrc(5) format generally: `machine`/`login`/`password`
  entries shared with curl and other tools.
