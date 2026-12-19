# Ideas from Figaro's Password Manager (FPM)

Deep-report ceiling: no living upstream source repository was
reachable. The CSV source is the SourceForge project page; the
project's own git endpoint did not answer as a repository
(2026-12-19), and no GitHub mirror was verified. What follows
is from the SourceForge project/files pages only — starter
notes, checked against those pages, not against source. Treat
every design claim below as unverified until source is in hand.

Checked against: SourceForge project page for FPM (last file
release `fpm-0.60.tar.gz`, 2003-12-27; page "Last Update"
2009-07-17), read 2026-12-19.

## What it is

- **Project:** Figaro's Password Manager (FPM), John Conneely
  (CSV attribution, marked partial there and still partial
  here — the page read did not settle named maintainers).
- **Language and licence (partial):** C/GTK GNOME application
  (CSV; not re-verified from source). The SourceForge page
  lists the licence as GPLv2 ("version 2.0 (GPLv2)" on the
  project page). Exact or-later wording is unresolved without
  the tarball's COPYING file.
- **Scope (per CSV/page):** a GNOME password manager storing
  entries in a Blowfish-encrypted XML database, grouped in
  categories, each entry able to launch a browser/app with
  hostname/username/password, copy to clipboard or primary
  selection, and a built-in password generator. An FPM2 fork
  continued separately (CSV).
- **Status:** dead. Last release era 2003 (0.60); page last
  updated 2009-07-17. CSV says the same; the pages agree.

## Ideas worth taking

- **Entry-as-launcher: open the thing the credential is for.**
  consider (P05). CSV: each entry could launch the browser/app
  passing hostname/username/password. tam-ring's equivalent is
  the helper contracts it already speaks (git credential
  helper, exec-with-env — research lesson 5): handing the
  credential to the program named by the entry, instead of
  making the user copy-paste. This idea depends on the
  consumer/helper decision (open question 4), hence consider.
  Unverified against source; see ceiling above.
- **Categories/folders over a flat list.** consider (P05).
  FPM and Revelation both group entries; grouping is cheap
  metadata. But grouping is also Revelation's typed-entry
  complexity arriving early — take the folder, question the
  types. Unverified against source.
- **Clipboard or primary-selection copy as first-class verbs.**
  consider (P09). An X11-era program treated "put it on the
  selection" as a primary output path, not a side effect.
  tam-ring's P09 output story should name its clipboard/
  selection behaviour as deliberately as FPM's page describes
  it. Unverified against source.

## Things to avoid

- **Passing secrets on a command line.** CSV flags it, and the
  launcher idea is where it bites: argv is world-readable via
  `ps`. If tam-ring ever launches a program with a credential,
  it must use environment, stdin, or a helper protocol — never
  argv. This half of FPM's design is rejected regardless of
  the unverified remainder.
- **Blowfish-encrypted XML as a format to emulate.** Blowfish
  plus hand-rolled XML crypto is a 2003 shape. tam-ring's
  format decision (open question 5) should start from pass/
  age/KDBX interop evidence, not nostalgia.
- **Reviving dead code as a dependency.** No maintained
  upstream, no verified licence text in hand, GTK1-era code.
  FPM is a history note; the FPM2 fork would need its own
  primary-source check before any claim.

## Where to look

- SourceForge project page `fpm` (licence line, last update).
- SourceForge file releases: `fpm-0.60.tar.gz` (2003-12-27) —
  the tarball is the only primary source; download and read
  its COPYING and code before promoting any note above from
  starter to checked.
- CSV row for FPM in
  `linux-authorization-credential-programs-2026-12-19.csv`
  (the interesting_ideas pointer this report started from).
