# Ideas from Revelation

Checked against the source: Revelation 0.5.6 (`version` in
`meson.build`), commit cc33186 (2025-11-17), read 2026-12-19.

## What it is

- **Project:** Revelation, Erik Grinaker originally; later
  maintained by Mikel Olasagasti Uranga (CSV)
  (<https://github.com/mikelolasagasti/revelation>).
- **Language and licence (verified):** Python 3 / GTK3;
  GPL-2.0-or-later (`COPYING` is GPLv2; `src/lib/entry.py`
  header states "either version 2 ... or (at your option) any
  later version", Copyright 2003-2006 Erik Grinaker).
- **Scope:** GNOME password manager. Typed entries in folders
  stored in one AES-encrypted XML database (`.rvl`), with
  import/export data handlers for rival formats.
- **Status:** original development ceased 2007 (CSV); a fork
  revived it and remains lightly maintained (0.5.6; HEAD
  2025-11-17, flatpak/portal modernisation).

## Ideas worth taking

- **Typed entries over free-form notes.** consider (P02, P05).
  `src/lib/entry.py` defines real entry classes —
  `CreditcardEntry`, `CryptoKeyEntry`, `DatabaseEntry`,
  `DoorEntry`, `EmailEntry`, `FTPEntry`, `GenericEntry`,
  `PhoneEntry`, `ShellEntry`, `RemoteDesktopEntry` — over a
  small field-type system (`DATATYPE_FILE/EMAIL/PASSWORD/
  STRING/URL`). tam-ring secrets are mostly tokens with
  audience/expiry metadata; typed records are the right
  instinct, but entry-shape is part of Fred's format decision
  (open question 5), hence consider.
- **Import/export breadth as the trust feature.** consider
  (P05, P06). `src/lib/datahandler/` has a handler per rival
  format: `pwsafe.py`, `fpm.py`, `gpass.py`, `keepassxc.py`,
  `splashid.py`, `netrc.py`, `csvfile.py`, `text.py`, `xhtml.py`.
  A manager users can leave is a manager users can join.
  tam-ring's exit ramp (research lesson 6) should be this
  deliberate, handler-per-format.
- **Integrity inside the encryption, checked on open.**
  consider (P02, P06). `datahandler/rvl.py` prefixes the
  plaintext with its SHA-256 digest before AES-CBC encryption
  (line 466 area) and verifies it on decrypt (line 503), with
  PBKDF2-HMAC-SHA1 at 12,000 iterations over a 64-bit salt for
  the legacy format. The shape — digest-then-decrypt, fail
  loudly — transfers; the parameters (12k/SHA1) are dated and
  must not.
- **Revival is possible when the format is documented.**
  consider (P06). A project dead since 2007 got a maintained
  fork because `.rvl` could be read by strangers. Format
  documentation is succession planning.

Honest security model: the current handler still carries a
legacy mode (AES-ECB wrapping of the IV, lines 318-351) beside
the PBKDF2 mode — compatibility code that a modern design
should read as a warning about upgrade paths, not a pattern.

## Things to avoid

- **LUKS-in-the-loop as daily unlock.** CSV credits Revelation
  with LUKS container support; nothing in the handlers read
  here implements it in the `.rvl` path (unresolved — see
  notes). Whatever its merits, a block-device unlock story is
  not tam-ring's P02 store and would fight old hardware.
- **Ten entry types by default.** Each type is UI and importer
  surface forever. tam-ring should start from token-shaped
  records and add types only when a consumer needs them.
- **Python/GTK as the reference implementation.** Fine as a
  readable spec of formats; tam-ring ships C17/Lua per
  Tamlinux convention.
- **ECB anything.** The legacy ECB wrap is there to open old
  files. New code in tam-ring gets AEAD or encrypt-then-MAC
  thinking (GPG/age backend decision), never ECB.

## Where to look

- `src/lib/entry.py`: typed entries and field types.
- `src/lib/datahandler/rvl.py`: database crypto, both modes.
- `src/lib/datahandler/`: one file per import/export format.
- `src/lib/data.py`, `src/lib/io.py`: store load/save flow.
- `meson.build`: version and dependencies (GTK3, PyGObject,
  pycryptodomex, libpwquality per README).
