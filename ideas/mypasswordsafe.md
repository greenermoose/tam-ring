# Ideas from MyPasswordSafe

Checked against the source: MyPasswordSafe at commit 3a5bed4
(2013-08-24) — no version tag in the shallow clone; the tree
self-describes as the Qt3 work-alike (`README.markdown`), read
2026-12-19. Dead-tree report: HEAD is the evidence.

## What it is

- **Project:** MyPasswordSafe, Nolan Eakins / Semantic Gap
  (<https://github.com/sneakin/mypasswordsafe>).
- **Language and licence (verified):** C++ on Qt 3;
  GPL-2.0-or-later (`README.markdown` legal section and
  `COPYING` GPLv2; README states version 2 "or (at your option)
  any later version", Copyright 2004 Semantic Gap).
- **Scope:** a Qt work-alike compatible with pre-2.0 Password
  Safe files: Blowfish-encrypted database, its own Blowfish
  and SHA-1 implementations in `src/crypto/`, passphrase
  dialogs, clipboard handling.
- **Status:** dead. Last formal release 2004 (CSV); HEAD
  2013-08-24 ("Added a unit test for PassPhraseDlg"). Sporadic
  commits to ~2011 per CSV; the clone agrees nothing moved
  after 2013.

## Ideas worth taking

- **Format compatibility is a promise that compounds.** consider
  (P05, P06). MyPasswordSafe existed to open pre-2.0 Password
  Safe files on Qt desktops (`src/crypto/bfproxy.*` wraps the
  Blowfish core for the file format). The transferable idea is
  the obligation: if tam-ring ever claims compatible files, it
  owes readers for old versions too — or says plainly that it
  does not. tam-ring's format decision (open question 5) should
  price this in before claiming interop.
- **Crypto self-tests in the tree.** consider (P06).
  `Blowfish::selfTest()` (`src/crypto/blowfish.cpp`) and the
  passphrase-dialog unit test at HEAD show a small project
  testing its primitives. tam-ring equivalents belong in P06
  regardless of format choice.
- **A work-alike can outlive its toolbar.** consider (P06).
  The value here was never the Qt UI; it was "your old
  Password Safe file still opens". Revelation's revival makes
  the same point positively. Documented formats are how
  strangers rescue users.

## Things to avoid

- **Compatibility without keeping up.** The cautionary tale,
  stated plainly: compatible with pre-2.0 files, stranded when
  the format and its security expectations moved to V3/V4.
  Users' safes stopped opening in current tools. tam-ring must
  either track its format forward with migrations or document
  one-way import and stop claiming residency.
- **Hand-rolled Blowfish/SHA-1 as the crypto story.**
  `src/crypto/blowfish.cpp` and `sha1.cpp` are competent
  period implementations; in 2026 tam-ring uses vetted
  libraries/backends (GPG/age, per the open format decision),
  never fresh cipher code.
- **Qt 3, qmake, dead mailing lists.** `MyPasswordSafe.pro`
  and the SourceForge list addresses in README are archaeology.
  reject as a build shape; the repo is a specimen, not a base.
- **Downplaying memory hygiene by policy.** CSV records that
  the project's FAQ explicitly downplayed locked memory. That
  claim was not re-verified from the FAQ text in this read
  (unresolved below); either way, tam-ring keeps secrets out
  of swap-reachable, lingering buffers as a stated property,
  not an apology.

## Where to look

- `README.markdown`: licence, Qt3 build, contact archaeology.
- `src/crypto/blowfish.cpp`, `src/crypto/bfproxy.cpp`,
  `src/crypto/sha1.cpp`: the format crypto and its self-test.
- `src/encryptedstring.*`, `src/clipboard.*`: secret handling
  and clipboard behaviour of the era.
- `doc/manual.html`: intended user model (unread here).
- `test/`: passphrase dialog test from the final commit.
