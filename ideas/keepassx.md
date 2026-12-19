# Ideas from KeePassX

Checked against the source: KeePassX 0.4.3-era master, commit
1682ab9 (2019-01-21, "Fix build with Qt 5.11"; repo archived, last
push 2024-08-13), read 2026-12-19. Its successor is KeePassXC;
notes here are about this codebase, not KeePassXC.

## What it is

- **Project:** KeePassX by Felix Geyer and contributors
  (<https://github.com/keepassx/keepassx>), a native C++/Qt port of
  the Windows KeePass password safe.
- **Language and license:** C++ (Qt 5), CMake, libgcrypt. Licence
  verified in `COPYING`: GPL-2-or-GPL-3 for the program, with
  per-file exceptions listed (BSD-3-clause for
  `cmake/GNUInstallDirs.cmake`, GPL-2 for some icons, and separate
  `LICENSE.BOOST-1.0`/`LICENSE.BSD`/`LICENSE.CC0`/`LICENSE.LGPL-*`
  files). That resolves the CSV flag to "GPL-2 or GPL-3, third-party
  files differ".
- **Scope:** one AES-256 encrypted database file (`README.md`),
  GUI only, no CLI, no Secret Service provider, no sync. Reads and
  writes the KeePass/KDBX-compatible format (`src/format/`).
- **Status:** dead. Development stopped, repo archived; KeePassXC
  (a 2016 fork) succeeded it. Principal developer: Felix Geyer
  (`COPYING` copyright lines, 2010-2012).

## Ideas worth taking

- **A documented single-file format beats the application.** consider
  (P02). `src/format/KeePass2*.cpp` reads/writes a format KeePass on
  Windows also speaks, so the database outlived this program and was
  carryable by a fork. For tam-ring the format choice itself is
  Fred's open question (research file Q5) — flag as consider, not
  adopt, until he decides; the transferable point is "documented,
  independently implementable file, with test fixtures"
  (`tests/` in this repo).
- **Composite key: password plus key file, combined before stretching.**
  consider (P02). `src/keys/CompositeKey.cpp` (`addKey`, `rawKey`,
  `transform`) hashes the parts together, then `transform(seed,
  rounds)` runs the combined key through the cipher `rounds` times
  with the database's seed, then SHA-256. Password-or-file alone is a
  weaker unlock story than password-and-file; tam-ring's unlock model
  (Q3) decides whether a second factor is offered.
- **Benchmark the transform rounds on the user's machine.** adopt
  (P02). `CompositeKey::transformKeyBenchmark` spins two threads
  counting transform rounds for a target time and takes the minimum.
  A fixed rounds count ages badly; a short benchmark at setup/expiry
  gives the same "about a second" unlock on fast and slow hardware.
- **Key transformation stream separate from the entry cipher.**
  consider (P02). `src/format/KeePass2RandomStream.*` and
  `src/crypto/SymmetricCipher*` (gcrypt backend) are separate
  abstractions: the inner stream protects fields, the outer cipher
  protects the file. tam-ring need not copy Salsa20, but separating
  "protect the store file" from "protect individual values" is a
  clean seam if P06 dump/restore ever exposes single entries.
- **Inactivity auto-lock as a first-class setting.** consider (P06).
  `src/core/InactivityTimer.*` (event filter, timeout, `activate`/
  `deactivate`) locks the GUI after idle time; `MainWindow.cpp`
  wires the configured timeout. tam-ring has no GUI event loop, so
  this maps to logind lock/sleep signals (research lesson 2) rather
  than an idle timer — hence consider.
- **Visible, editable entries; nothing hidden in the store.** adopt
  (P06). Groups, entries, attachments and comments are all shown and
  searchable (`src/core/Entry*.cpp`, `Group.cpp`). A token store made
  of records the user can list and inspect matches tam-ring's
  `show`-style commands; confidentiality should come from encryption,
  not obscurity of layout.
- **Import from other managers' XML (PwManager/KWallet).** consider
  (P05). KeePassX shipped importers for rival formats. tam-ring's
  migration story (research lesson 10) needs the same: named,
  one-way importers with a report of what was skipped, not silent
  name-carrying.

## Things to avoid

- **GUI-only, no CLI face.** Everything requires the Qt app running.
  Scripts and mail tools cannot use it headlessly. tam-ring's whole
  point is a command other programs call.
- **Dead-end Qt/libgcrypt stack and a frozen codebase.** Last
  functional commit 2019, a Qt 5.11 build fix on top. A credential
  store that cannot be rebuilt on current libraries is a liability;
  if tam-ring ever read KDBX it should read it through a maintained
  implementation, not this code.
- **Whole-file rewrite on every save with no concurrency story.**
  `src/format/KeePass2Writer.cpp` rewrites the encrypted file under
  one GUI process. Two tam-ring callers (mbsync + msmtp) make that
  shape lose updates; tam-ring takes a lock instead (P02/P04, as in
  oama's warning).
- **Broken/insecure legacy formats kept readable.** `KeePass1Reader`
  support drags pre-AES key handling along. Import-only, loudly
  marked, is the ceiling for legacy formats.

## Where to look

- `src/keys/CompositeKey.cpp`, `PasswordKey.*`, `FileKey.*`: unlock
  composition, transform, benchmark.
- `src/format/KeePass2.h`, `KeePass2Reader/Writer.cpp`,
  `KeePass2XmlReader/Writer.cpp`, `KeePass2RandomStream.*`: format.
- `src/crypto/SymmetricCipherGcrypt.cpp`, `CryptoHash.cpp`: cipher
  backend seam.
- `src/core/InactivityTimer.*`, `Database.*`, `Config.*`: auto-lock
  and settings.
- `COPYING`: the licence exceptions list (the model for tam-ring's
  own third-party accounting).
