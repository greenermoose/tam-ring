# Ideas from LastPass CLI (lpass)

Checked against the source: LastPass/lastpass-cli master, commit
4b761f642723db40f73038942f8ca19d3a638924 (2026-11-25), read 2026-12-19.
`lpass.c` (header, command table, alias expansion) and the file list
(`agent.c`, `kdf.c`, `session.c`, `blob.c`, `cmd-export.c`, `cmd-import.c`,
`cmd-sync.c`) inspected; full KDF/blob audit not claimed.

## What it is

- **Project:** LastPass CLI, by LastPass (community-maintained in recent
  years; CSV marks the maintenance model partial and no primary source
  here settled who merges today).
- **Language and license:** C. Licence resolved from `lpass.c` header and
  `COPYING`: GPL-2.0-or-later, with the OpenSSL linking exception
  ("link ... with the OpenSSL library under certain conditions"). CSV's
  "GPL-2.0-or-later with OpenSSL exception" is correct.
- **Scope:** small native CLI over the LastPass cloud vault:
  `login/logout/passwd/show/ls/mv/add/edit/generate/duplicate/rm/status/
  sync/export/import/share`, plus a local agent (`agent.c`) and session
  cache (`session.c`). Depends on libcurl, libxml2, OpenSSL/LibreSSL,
  optional pinentry and clipboard tools (`README.md`).
- **Security model, honestly:** the CLI is thin and auditable; the trust
  question is the service (including its breach/recovery history), not
  this code. An unlocked agent/session is a same-user bearer — the
  honest tam-ring caveat as well.

## Ideas worth taking

- **One small C binary, Unix-shaped verbs.** adopt (P01-P04 shape).
  `show/ls/generate/export` done with pipes and exit codes; no daemon
  library tree. This is tam-ring's size class.
- **Command aliases from config.** consider (P01). `expand_aliases()` in
  `lpass.c` rewrites argv from `alias.<name>` config before dispatch.
  Cheap and loved by users; tam-ring should only add it if config stays
  single-assignment (P01 refuses repeats, unlike a free-form alias file).
- **Optional pinentry for the password prompt.** adopt (P09). `README.md`
  lists pinentry as optional; tam-ring-pinentry (P09) is the same seam:
  prompt program is replaceable, secret never on argv.
- **Export/import as plain commands.** adopt (P06). `cmd-export.c` /
  `cmd-import.c` make leaving the service a supported path, not a favour.
  tam-ring dump/restore should be equally boring.
- **Agent + session split.** consider (P05/P06). `agent.c` holds the
  session so scripts don't re-enter the password; tam-ring has no daemon
  by design, so the transferable part is only "unlock state is named,
  inspectable, and killable" (`status`/`logout`).

## Things to avoid

- **Cloud vault as only store.** Sync (`cmd-sync.c`) is mandatory to see
  your own passwords; tam-ring stays local-first.
- **libxml2 HTML-scraping heritage.** Parsing the web vault's XML blobs
  is a compatibility burden tam-ring's own format avoids.
- **Clipboard via external xclip/xsel/pbcopy.** Optional in lpass, but
  tam-ring should own clipboard clearing/timing in one place (P09).
- **Versioned `{--help|--version}` only global surface.** Fine here;
  tam-ring additionally needs `printenv`-style config diagnosis (P01).

## Where to look

- `lpass.c`: GPL+OpenSSL exception header, command table, `expand_aliases`.
- `COPYING`, `LICENSE.OpenSSL`: licence texts.
- `agent.c/h`, `session.c/h`, `kdf.c`, `pbkdf2.c`, `blob.c/h`: session/KDF core.
- `cmd-export.c`, `cmd-import.c`, `cmd-sync.c`, `cmd-share.c`: IO verbs.
- `README.md`: dependencies (curl/xml2/pinentry/clipboard).
