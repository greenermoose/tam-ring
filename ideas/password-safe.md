# Ideas from Password Safe

Checked against the source: Password Safe 1.26.1 (`version.wx`:
1.26.1 wxWidgets build; MFC build in `version.mfc`), commit 7fc863e
(2026-12-19), read 2026-12-19.

## What it is

- **Project:** Password Safe (pwsafe), Rony Shapiro (collective-work
  copyright 2003-2026 in `LICENSE`) and contributors
  (<https://github.com/pwsafe/pwsafe>). CSV's "principal developer
  partial" is resolved as far as the licence file goes: Shapiro
  holds the collective copyright; original authorship (Schneier et
  al., 2002) is historical record, not current maintenance.
- **Language and licence (verified):** C++ (wxWidgets off Windows),
  Artistic-2.0 (`LICENSE` read in-tree). Resolves the CSV line.
- **Scope:** one encrypted vault file (V3/V4 formats, Twofish), GUI
  plus command-line (`pwsafe`), many compatible clients since 2002.

## Ideas worth taking

- **A file format that outlives every GUI.** consider (format —
  Fred's open question). `src/core/PWSfileV3.*`/`PWSfileV4.*` plus
  `PWScore.cpp` keep reading old databases (V1 `0x0100` through V4)
  decades on; the 1.26.1 tree still converts V3 attachments to V4
  records on read (`PWScore.cpp` around line 529). If tam-ring picks
  a vault file, its upgrade path is a design requirement, not an
  afterthought — and a documented format/clients ecosystem is the
  trust feature.
- **HMAC integrity per record/attachment in V4.**
  consider (P02). `ItemAtt.cpp` verifies SHA-256 HMAC digests
  (`HMAC<SHA256,...>` at line 455) before trusting attachment data.
  tam-ring's GPG store gets integrity from OpenPGP; a future vault
  file needs the same "detect tampering before use" property stated
  explicitly, as pwsafe does.
- **Aliases and shortcuts as first-class entries.** consider (P04).
  V4 models an entry that merely points at another (alias/shortcut,
  `ItemData.cpp` UUID-type handling) so one secret can have several
  names without copying the plaintext. tam-ring's account names are
  already a namespace; aliases are the cheap version of "same token,
  two callers' names".
- **Policy per entry/group** (`PolicyManager.cpp`): length/classes/
  expiry rules stored with the data they govern. consider (P06).
  tam-ring analogue: per-account refresh lead times already exist in
  P01 config; pwsafe shows policy travelling with the secret.
- **CLI and GUI over one core** (`src/core` shared, wx and MFC and
  CLI front-ends). consider. The core/front-end split is the same
  discipline tam-ring needs between P02 store and any P07 picker.

## Things to avoid

- **wxWidgets/MFC GUI weight** and the dual-UI maintenance burden.
  Read `src/core/`; do not adopt the front-ends.
- **Twofish-only heritage.** V3/V4's cipher choice is frozen history;
  tam-ring should pick modern primitives and carry parameters in the
  file (cf. keepass.md) rather than inherit a 2002 cipher suite.
- **Legacy-format write-back surprises** (V3 attachments silently
  converted/dropped for old targets, `PWScore.cpp:516ff`). Downgrade
  paths must be loud.

## Where to look

- `src/core/PWSfileV3.*`, `PWSfileV4.*`, `PWSfile.cpp`: formats.
- `src/core/PWScore.cpp`, `ItemData.cpp`, `ItemAtt.cpp`: records,
  aliases, attachment HMAC.
- `src/core/PolicyManager.cpp`, `version.wx`, `LICENSE`.
