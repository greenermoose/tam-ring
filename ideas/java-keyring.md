# Ideas from java-keyring

Checked against the source: javakeyring/java-keyring `master`
commit 4fa618e (2023-09-24), read 2026-12-19. Last push
2023-09-30; maintenance is thin despite CI badges.

## What it is

- **Project:** java-keyring, javakeyring contributors (origin
  east301, Bitbucket lineage)
  (<https://github.com/javakeyring/java-keyring>).
- **Language and license:** Java (JNA bindings); BSD-3-Clause,
  verified in `LICENSE` (Copyright 2012 east301; 2016-2023 Rex
  Hoffman and contributors; three-clause redistribution text).
  Resolves the CSV conflict: GitHub's `NOASSERTION` detection is
  a detector miss, not a licence ambiguity — the file is BSD-3.
- **Scope:** small `Keyring.create()` API —
  `setPassword(domain, account, secret)`,
  `getPassword(domain, account)`, `deletePassword` — over macOS
  Keychain, Windows Credential Manager, and on Linux either
  Secret Service via the swiesend library or KWallet (README
  "Implementation"). Maven Central 1.0.1-era. Stale upstream
  (2023), still the Java long tail many tools vendor.
- **Principal developer:** Rex Hoffman and contributors
  (maintainer of the GitHub copy); origin east301.

## Ideas worth taking

- **Say "insecurely" in the summary.** adopt (P06). The README
  opens: "provides a simple java API to store passwords and
  secrets *insecurely* in native OS keystores", then spends its
  longest section on when that is and is not true (macOS bundle
  signing, Ventura app-management, and the Linux reality). THIS
  is the honest security model tam-ring should state plainly:
  on Linux with an unlocked Secret Service collection, any
  same-user process can read entries (see secret-service.md,
  CVE-2018-19358). tam-ring docs should carry the same candour
  in the first paragraph, not a security-policy appendix.
- **One API, named storage type.** consider (P01, P05).
  `keyring.getKeyringStorageType()` tells the caller which store
  answered, and the README's bootstrap pattern throws an error
  naming that store ("The credential is stored under
  '<domain>|<account>' with a password that is currently
  'ChangeMe'"). tam-ring diagnostics should likewise always be
  able to answer "which store holds this, under what name".
- **Linux = Secret Service via swiesend, else KWallet.**
  consider (P05). The README names both paths and notes KWallet
  "needs seeded with an existing wallet". On Tamlinux (no KDE
  session, no seeded wallet) Java tools will take the Secret
  Service branch; tam-ring conformance tests should include
  this client in a no-wallet environment and record which
  branch answers.
- **Fail with instructions, seed a dummy.** consider (P06).
  The documented pattern catches `PasswordAccessException`,
  sets a `ChangeMe` dummy, and tells the user exactly where to
  fix it. tam-ring's first-run/exit-status design (P01 `printenv`
  naming the expected config path) follows the same instinct:
  never a bare failure, always the next step.
- **Closeable session object.** adopt (P02). `try (Keyring
  keyring = Keyring.create())` scopes the store session to the
  block. tam-ring's one-shot lock-file model already has this
  shape; keep store handles explicitly scoped, never global.

## Things to avoid

- **Depending on a 2023-stale library.** Last push 2023-09-30;
  its own README lists "outstanding work": Windows session/locking
  races ("reads may not follow writes"), no Spring/CDI binding,
  unconverted Windows errors. tam-ring must not build on it;
  treat it as a conformance client to test against, pinned.
- **JNA/native-binding sprawl.** `jkeychain`, Wincred, JNA —
  the footprint counter-example for old hardware (research
  lesson 7). No Java in tam-ring's core, ever.
- **macOS-centric security advice transplanted to Linux.** The
  README's careful macOS criteria (signed bundle, Developer ID,
  no `get-task-allow`) do not transfer: Linux Secret Service
  has no per-app ACL prompt by default. tam-ring must not imply
  equivalent protection on Tamlinux.
- **Dummy-password seeding as a pattern to copy literally.**
  Writing `ChangeMe` then telling the user to change it creates
  a known-credential window. tam-ring should fail closed with
  instructions instead of seeding guessable values.

## Where to look

- `README.md`: "insecurely" summary, Security Concerns (macOS
  criteria, Linux via swiesend/KWallet), Usage and dummy-value
  pattern, Outstanding work list.
- `LICENSE`: BSD-3-Clause text, verified (resolves NOASSERTION).
- `src/main/java/com/github/javakeyring/`: `Keyring`,
  `PasswordAccessException`, platform backends.
- Maven Central `com.github.javakeyring/java-keyring`: pinned
  artefact for conformance tests.
- Sibling client: swiesend/secret-service (see secret-service.md).
