# Ideas from Mozilla NSS certificate/key databases

Checked against the source: NSS master, commit 06c1c667
(2026-12-19, "handle memory allocation errors in nssList_Add"),
read 2026-12-19, from <https://github.com/mozilla/nss> (blobless
clone; files read via `git show`).

## What it is

- **Project:** Mozilla NSS (Network Security Services), Mozilla/NSS
  team. The CSV "MPL-2.0 family (partial)" is resolved: top-level
  `COPYING` states NSS is available under MPL-2.0, with GPL/LGPL
  combination notes (MPL 3.3).
- **Language and license:** C (plus NSPR). MPL-2.0, verified in
  `COPYING`; per-file headers repeat the MPL-2.0 notice (e.g.
  `lib/softoken/legacydb/dbmshim.c`).
- **Scope (the part that matters here):** the softoken key/certificate
  store. Historically `cert8.db`/`key3.db` in Berkeley DB (DBM):
  public certificates and trust in the cert DB, private keys (blind-
  encrypted under a password-derived key) in the key DB. The modern
  form is `cert9.db`/`key4.db` in SQLite, with the DBM files kept
  readable through a legacy shim.
- **Status:** actively developed (HEAD 2026-12-19, pushed daily);
  the DBM on-disk form is legacy/dead. Principal owner: Mozilla NSS
  team (`readme.md`, `doc/src/community.md`).

## Ideas worth taking

- **Split public metadata from secret material.** adopt (P02).
  Certificates/trust live in `cert9.db`; private keys in `key4.db`
  behind PKCS#11 token objects (`lib/ckfw/`, `lib/softoken/`). The
  public half can be backed up, shared or inspected freely; only the
  key half needs the password. tam-ring records should follow the
  same split: account/scope/expiry metadata readable, token values
  encrypted (research lesson 10).
- **One-way migration with the old format kept readable.** adopt
  (P02). `lib/softoken/legacydb/dbmshim.c` and `lib/ckfw/dbm/`
  read legacy DBM blobs (even spilling oversize blobs to files)
  while new writes go to SQLite. NSS never required a flag day:
  open old profile, migrate, keep working. tam-ring's format story
  (Q5) should plan the same: import/convert in place, report, never
  silently drop.
- **Concurrent multi-process access designed in from the start.**
  consider (P02). The move DBM→SQLite was forced by Firefox's
  multi-process model: Berkeley DB locking fought concurrent
  readers/writers. tam-ring's equivalent is the P02 lock file plus
  atomic rename; the NSS lesson is to treat "two callers at once"
  (mbsync + msmtp) as a design input, not an afterthought.
- **PKCS#11 token abstraction over the store.** consider (P02/P05).
  `lib/ckfw/` presents certs/keys as PKCS#11 objects to all clients,
  so one token implementation serves every consumer. If tam-ring
  ever offers a PKCS#11 or Secret Service face (Q2), a single token
  core with thin protocol faces is the right shape — hence consider,
  dependent on Fred's bus question.
- **Tools that operate on the database directly.** adopt (P06).
  `cmd/certutil`, `cmd/pk12util`, `doc/nroff/*.1`: the format is
  inspectable and exportable (PKCS#12) without the application.
  tam-ring's dump/restore (P06, pizauth pattern) is the same idea:
  an exit ramp that works when the program does not.

## Things to avoid

- **The PKCS#11/Cryptoki object model as tam-ring's own design.**
  reject. It exists to interpose hardware tokens and FIPS modules;
  for a local token store it is heavy machinery (sessions, objects,
  templates) with a large audit surface. Borrow the token *split*,
  not the API.
- **Password-encrypted key DB with no second factor and a weak
  classic KDF story.** reject as a model. The legacy `key3.db`
  scheme (SHA-1-era padding) is a cautionary tale: format decisions
  made in 1999 constrained the store for decades. tam-ring's
  encryption (P02, gpg or age — Q5) must be chosen so the KDF and
  cipher can rotate without a format break.
- **Shipping the legacy reader forever.** `lib/dbm/` (a full Berkeley
  DB 1.85 reimplementation) is thousands of lines kept alive for
  migration. tam-ring should time-box compatibility readers and
  say when they go (see the libgnome-keyring deprecation model).
- **NSS/NSPR as a dependency.** reject. A crypto library for TLS/
  X.509 is far beyond tam-ring's token-store needs; libtam plus gpg/
  secret-tool subprocesses is the established pattern (oama).

## Where to look

- `COPYING`: MPL-2.0 with GPL/LGPL combination notes (licence resolution).
- `lib/softoken/legacydb/dbmshim.c`, `keydb.c`; `lib/ckfw/dbm/`: the
  legacy-DBM reading layer and blob spill logic.
- `lib/softoken/`, `lib/pk11wrap/`: key DB and PKCS#11 wrapping.
- `cmd/certutil/`, `cmd/pk12util/` and `doc/nroff/certutil.1`,
  `pk12util.1`: direct-operation tools and their documented contracts.
- `doc/src/legacy/`: historical internals notes on the cert/key DBs.
