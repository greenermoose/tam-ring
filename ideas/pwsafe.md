# Ideas from pwsafe (command-line)

Checked against the source: pwsafe CLI, commit 984fe38
(2025-06-04), read 2026-12-19. This is Nicolas S. Dade's
terminal client for Password Safe 1.9.x/2.0 databases — not the
wxWidgets Password Safe GUI, which has its own report
(`password-safe.md`).

## What it is

- **Project:** pwsafe (command-line), Nicolas S. Dade
  (<https://github.com/nsd20463/pwsafe>).
- **Language and licence (verified):** C++ (single main file,
  `pwsafe.cpp`, plus `nsd/` helpers); GPL-2.0-or-later —
  `COPYING` is GPLv2 and `README` states "either version 2 of
  the License, or (at your option) any later version"
  (Copyright 2004-2020 Nicolas S. Dade). Resolves the CSV's
  partial flag; the C language guess in the CSV is C++ at HEAD
  in the one case that matters (one `.cpp`).
- **Scope:** terminal-only manipulation of Password Safe
  databases at format versions 1.9.x/2.0: list, add/edit,
  `--exportdb`, `--mergedb=FILE` (interactive merge),
  `--passwd` (rekey), `--search`, and an `--askpass=PROGRAM`
  hook. Compatibility is deliberately frozen at the old
  formats; it does not read V3/V4.
- **Status:** historical, long-lived, tiny; HEAD 2025-06-04 is
  an internal string-handling fix ("several secstring fixes").

## Ideas worth taking

- **Askpass hook: the prompt is a separate program.** adopt
  (P09). `pwsafe.1.in`: "-A, --askpass=PROGRAM — Use external
  PROGRAM to request the database password(s); /usr/bin/
  ssh-askpass is one such program." The store never draws its
  own prompt. tam-ring's P09 (pinentry/askpass) is exactly this
  seam, and pwsafe proves it composes with a plain CLI store.
- **A credential holder needs a scriptable CLI face.** consider
  (P01, P05). Every operation is a flag on one binary
  (`--exportdb`, `--mergedb`, `--passwd`, `--search`), usable
  from scripts and cron. tam-ring's verb CLI is the same bet;
  keep exit statuses and stdout/stderr discipline scriptable.
- **Merge as an explicit, interactive verb.** consider (P06).
  `--mergedb` merges another database with common entries
  resolved interactively, named in the man page example with an
  explicit `--dbversion 2`. Sync-by-file-transfer with a human
  merge step is still a shape tam-ring should keep available
  beside any automatic story (format/sync are Fred's open
  questions 5-6, so consider).
- **Secret-string handling as a named concern.** consider
  (P06, P09). The latest commits are "secstring fixes" in the
  `nsd/` helpers: the project keeps re-litigating how secrets
  sit in memory. tam-ring should budget for the same review in
  its prompt/output paths rather than discover it later.

## Things to avoid

- **Frozen format compatibility as a feature.** Reading only
  Password Safe 1.9/2.0 is this tool's stated niche and its
  ceiling. tam-ring must never freeze its format at birth;
  MyPasswordSafe (`mypasswordsafe.md`) is the cautionary tale.
- **Interactive merge as the only merge.** Fine here because
  the alternative is nothing; tam-ring has a lock and can do
  better. Keep the human-visible merge, add the safe default.
- **Single-file C++ with in-tree helpers reimplemented per
  project.** The `nsd/` secstring code is GPL-2.0-or-later and
  project-specific; take the askpass idea, not the code.
- **Confusing this with the GUI Password Safe.** Different
  repo, different formats (V1/V2 vs V3/V4), different licence
  (GPL-2.0-or-later vs Artistic-2.0). Cite precisely.

## Where to look

- `pwsafe.1.in`: `--askpass`, `--exportdb`, `--mergedb`,
  `--passwd` documented interface.
- `pwsafe.cpp`: the whole CLI surface.
- `nsd/`: secstring helpers (read for the problem, not the code).
- `README`, `ChangeLog`, `TODO`: scope and frozen-format intent.
- `test/`, `test.dat`, `testv2.dat`: fixture databases.
