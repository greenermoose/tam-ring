# Ideas from Password Gorilla

Checked against the source: Password Gorilla sources at commit
6728e85 (2026-03-07), read 2026-12-19. No release tag was
fetched in the shallow clone; `sources/CHANGES.txt` tops out
at 1.5 (2009) for the original line, with the zdia fork's
commits continuing past it.

## What it is

- **Project:** Password Gorilla, Frank Pilhofer originally;
  Zbigniew Diaczyszyn and Richard Ellis (zdia fork) later
  (<https://github.com/zdia/gorilla>).
- **Language and licence (verified):** pure Tcl/Tk (with
  bundled Tcl extensions: Blowfish, Twofish, itcl, tcllib).
  GPL-2.0-or-later: `sources/LICENSE.txt` is GPLv2 and both
  `README` and `sources/gorilla.tcl` headers state "either
  version 2 of the License, or (at your option) any later
  version" (Copyright 2005-2009 Pilhofer; 2010-2012
  Diaczyszyn/Ellis). This resolves the CSV's "not verified".
- **Scope:** single-file portable password database manager
  compatible with Password Safe formats 1/2 (Blowfish) and 3
  (Twofish), multiple safes openable, distributed as a
  Starkit/Starpack single executable.
- **Status:** historical; effectively discontinued upstream
  (CSV) with minimal fork maintenance — HEAD is a one-line
  Tcl 9 compatibility shim.

## Ideas worth taking

- **One file, tiny runtime, runs anywhere Tcl runs.** consider
  (P06). The Starkit single-executable distribution and the
  pure-Tcl core are the portability extreme of research
  lesson 7 (old-hardware floor). tam-ring is C, not Tcl, but
  the goal transfers: a credential tool a user can carry to
  an old machine and run without a desktop stack. Any
  store/sync decision (open questions 5-6) should be judged
  against this floor.
- **Clipboard auto-clear with a user multiplier.** consider
  (P09). `sources/gorilla.tcl` schedules clipboard clears
  (`clipboardClearId`, `autoclearMultiplier` in preferences)
  rather than clearing at one hard-coded instant. pass-otp
  uses a fixed 45s; Gorilla lets the user scale it. tam-ring's
  P09 output policy should expose the interval the same way.
- **Multiple databases at once.** consider (P02). Gorilla
  opens several safes in one session. Modern equivalent:
  tam-ring references resolved on demand from user-chosen
  files (research lesson 8), not one hard-coded vault path.
- **Key stretching named in the format story.** consider
  (P02, P06). CSV credits Gorilla with key stretching in its
  Password Safe 3 handling (`sources/pwsafe/pwsafe-v3.tcl`
  Twofish blocks); the transferable point is boring but vital:
  derive the vault key slowly and say the cost in the docs.
  Exact stretching parameters were not re-derived here.

## Things to avoid

- **Format-compat as a straitjacket.** Gorilla reads PWS1/2/3
  because users' safes are in them. tam-ring should import
  widely (Revelation's handlers are the model) without letting
  2005-era file formats dictate its own store.
- **ECB mode in the format core.** `pwsafe-v3.tcl` encrypts
  the master key in Twofish-ECB (line ~405) as the format
  dictates. tam-ring takes no format dictation; AEAD or a
  vetted backend only.
- **A GUI toolkit bundled with the crypto.** itcl/tcllib/
  itwofish in one tree is how 2009 shipped; it is also a large
  audit surface. tam-ring's small C core is the correction.
- **"Effectively discontinued" as an install recommendation.**
  Distros still package old releases (CSV). Read Gorilla for
  ideas; send users to maintained tools.

## Where to look

- `sources/gorilla.tcl`: main program, clipboard auto-clear
  (`clipboardClearId`, `autoclearMultiplier`).
- `sources/pwsafe/pwsafe-v3.tcl`: Password Safe 3 handling.
- `sources/pwsafe/pwsafe-v2.tcl`, `pwsafe-db.tcl`,
  `pwsafe-io.tcl`: format layers.
- `sources/LICENSE.txt`, `README`: licence and authorship.
- `sources/CHANGES.txt`: 1.4/1.5 history (PWS3 support, Find,
  lock behaviour).
