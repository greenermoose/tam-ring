# Ideas from LessPass

Checked against the source: lesspass/lesspass master, commit 3aaa959
(short), read 2026-12-19. `packages/lesspass/src/crypto/` (`pbkdf2.ts`,
`algo.ts`, `index.ts`) and `README.md` read directly. GitHub API was
rate-limited in this slice; full SHA/date unverified here.

## What it is

- **Project:** LessPass, contributors (README contact lesspass.com; CSV's
  "principal not verified" stands — no single maintainer is named in the
  files read).
- **Language and license:** TypeScript web/extension/mobile now
  (`packages/lesspass`, `-web-component`, `-mobile`); README still
  teaches `pip install lesspass` for the CLI. Licence resolved:
  `LICENSE` is GPL-3.0; mobile is dual MPL-2.0/GPL-3.0 (README "License").
  CSV's split is correct.
- **Scope:** stateless derivation — no vault. Site password is computed
  from master password + site + login + counter + options (PBKDF2,
  `crypto/pbkdf2.ts` via WebCrypto). Optional profile server syncs only
  the generation options; README now says new registrations are closed
  and users should self-host.
- **Security model, honestly:** security is the master password's
  entropy times the PBKDF2 cost, recomputed on every use. There is
  nothing to steal at rest — and nothing to revoke, rotate, or attach
  a note/TOTP seed/app-password to. Both halves are the design.

## Ideas worth taking

- **Derivation as a mode, with the caveats printed.** consider (P01/P09).
  Research file already frames this: rotation, revocation, notes, TOTP
  seeds, and app passwords do not fit derivation. If tam-ring ever
  offers it, LessPass shows the honest packaging (options are the only
  synced state). Not adopt: tam-ring's job is token storage (P02-P04).
- **Counter for rotation.** consider. Incrementing the counter derives a
  new site password without a vault rewrite — the one rotation story
  stateless designs have. tam-ring's rotation is re-issuing tokens (P04);
  the counter idea matters only if derivation is ever added.
- **Entropy estimate shown to the user.** consider (P09).
  `crypto/entropy.ts`/`calcEntropy` quantifies generated passwords.
  tam-ring's prompts could likewise show strength/lifetime plainly.
- **Algorithm agility in one small table.** adopt (P01 validation spirit).
  `algo.ts:getAlgorithm` maps names to WebCrypto hashes with SHA-256
  default — small, but note it *silently* defaults unknown names;
  tam-ring must refuse instead (P01).
- **Self-host is now the documented path.** consider (P06). A hosted
  service closing registration and pointing users to self-host is the
  lifecycle lesson: derivation needs no server at all until profiles
  are wanted.

## Things to avoid

- **Derivation for non-password secrets.** OAuth refresh tokens are
  random, revocable, and auditable; deriving them from a password makes
  revocation impossible. This is the hard line for tam-ring.
- **PBKDF2-only with user-chosen iterations.** Low iteration counts are
  one config slip away; a stored vault can raise costs silently,
  derivation cannot help already-issued passwords.
- **Silent algorithm fallback.** `getAlgorithm` returns SHA-256 for any
  unknown string — convenient, wrong for a security tool.
- **Browser-extension-first UX.** Ctrl-Shift-L clipboard flow serves
  the web; tam-ring serves the terminal/VT (P08) first.

## Where to look

- `README.md`: stateless pitch, CLI via pip, server closure notice, licences.
- `packages/lesspass/src/crypto/pbkdf2.ts`: WebCrypto PBKDF2 derivation.
- `packages/lesspass/src/crypto/algo.ts`: hash-name mapping (and its fallback).
- `packages/lesspass/src/crypto/{hmac,entropy,string}.ts`: rest of the pipeline.
- `packages/lesspass-mobile/.../Crypto.java`: mobile twin (AGPL boundary aside).
