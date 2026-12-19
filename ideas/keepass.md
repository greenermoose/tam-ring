# Ideas from KeePass (original)

Ceiling: no public source repository was found or is claimed here.
Research is limited to the vendor's primary site (keepass.info,
read 2026-12-19: KeePass 2.62 released 2026-11-04, KeePass 1.44
released 2026-11-01) and to the KDBX format as implemented in
KeePassXC's open source (see keepassxc.md). That is the ceiling for
this report; nothing below is an invented repo or licence claim.

## What it is

- **Project:** KeePass Password Safe, by Dominik Reichl
  (vendor site, (c) 2003-2026 Dominik Reichl).
- **Language and licence:** C# (2.x, needs Mono/.NET off Windows),
  C++ (1.x). The CSV records GPL-2.0-or-later from secondary sources.
  The vendor homepage read for this report calls KeePass "open
  source (OSI certified)" and links full source, but no LICENSE file
  was retrieved from a primary repo, so the exact GPL variant stays
  **unresolved** — see Unresolved in the handoff.
- **Scope:** one encrypted KDBX database file (master password +
  optional key file/composite key), plugins and triggers in 2.x,
  sync by file copy/SFTP-style providers.

## Ideas worth taking

- **KDBX as the interchange format.** consider (format — Fred's open
  question). The vendor site states the file uses AES-256, ChaCha20
  or Twofish, and every KDBX reader (KeePassXC, AuthPass, KeeWeb,
  Secrets, passhole) proves the format outlives any one GUI. If
  tam-ring adopts or imports a vault file, KDBX is the format with
  the most independent implementations; if it adopts pass-format
  files instead, KDBX import is still the compatibility bridge.
- **Composite master key: password plus key file, plus Windows
  account in 2.x.** consider (P08/P09 unlock). Independent factors
  compose in the KDBX header/key-transform design rather than as
  separate unlock modes. Relevant to tam-ring's unlock-model
  question: factors should multiply, not offer alternate doors.
- **Plugins/triggers as extensions, not core.** consider (P06).
  KeePass 2.x's plugin API is why the ecosystem (browser, TOTP,
  sync) exists without forking the core. tam-ring's P06 hooks are
  the smaller, safer version of the same instinct.
- **Database settings travel inside the encrypted header/body**
  (KDF parameters, cipher, compression). adopt as a principle (P02):
  a tam-ring store should carry its own crypto parameters so the
  format can strengthen KDFs without a flag day. (The concrete KDBX
  header layout is in KeePassXC `src/format/`, see keepassxc.md.)

## Things to avoid

- **Mono/.NET on Linux.** KeePass 2.x on this platform means a heavy
  runtime for a password tool; the vendor's Linux story has always
  been third-party ports. Not a Tamlinux model.
- **File-copy sync as the whole story.** Copying one `.kdbx` over
  another loses concurrent edits; "sync" is Fred's open question,
  and the answer should not be "last writer wins" by default.
- **Treating "open source on SourceForge" as a checked licence.**
  Until the LICENSE text is read from the project's own distribution,
  tam-ring must not copy KeePass code — only the documented format.

## Where to look

- <https://keepass.info/> (version/news), `features.html`,
  `help/base/security.html` on the vendor site.
- KeePassXC `src/format/` (KDBX3/KDBX4 readers) for the format as
  implemented in the open; `keepass.info/help/v2` for vendor docs.
