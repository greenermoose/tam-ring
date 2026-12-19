# Ideas from Spectre (formerly Master Password)

Checked against the source: spectre.app/api main, commit
a508df65729c1912fd1cba563056ae6176297b15 (2026-11-15, author Maarten
Billemont, via GitLab API), read 2026-12-19. `README.md` (algorithm
sketch) and `c/spectre-algorithm_v3.h` read directly; the v3 body and
templates were listed, not exhaustively audited.

## What it is

- **Project:** Spectre algorithm/API, by Maarten Billemont
  (<https://gitlab.com/spectre.app/api>), split across api/cli/desktop/
  macos/ios/android/web repos (README "Components").
- **Language and license:** C reference API (plus Java/W3C interfaces).
  Licence resolved: `LICENSE` is GPL-3.0 text; headers say "GPL version
  3 or any later version" with trademarks excluded. CSV's "GPL-3.0"
  stands, refined to GPL-3.0-or-later per file header.
- **Scope:** stateless derivation, versioned (`spectre-algorithm_v0..v3`
  side by side in `c/`):
  `user-key = SCRYPT(user-name, user-secret)`,
  `site-key = HMAC-SHA256(site-name · site-counter, user-key)`,
  `site-password = PW(site-template, site-key)` (README sketch).
- **Security model, honestly:** as LessPass, but specified: nothing at
  rest to steal, nothing to revoke. Templates make outputs human-
  typable; counters make rotation possible. Stored-vault secrets
  (tokens, notes, TOTP) are outside the model by construction.

## Ideas worth taking

- **A versioned, written algorithm.** adopt (P01/P02 discipline). v0–v3
  implementations coexist (`c/spectre-algorithm_v3.h` exposes
  `spectre_user_key_v3`, `spectre_site_key_v3`, template password APIs),
  so old outputs remain reproducible forever. tam-ring's store format
  needs the same: version field, old versions readable, never guessed.
- **Purpose/context bound into the site key.** consider (P02).
  `keyPurpose` + `keyContext` parameters in `spectre_site_key_v3` stop a
  derived secret for one purpose being replayed for another — the same
  instinct as domain separation tam-ring should apply to token wrapping.
- **Templates as data, character classes as tables.** consider (P09).
  `spectre_type_template_v3` / `spectre_class_character_v3` separate
  "shape" from "entropy". If tam-ring ever generates passphrases for
  P09 prompts, this is the clean way to structure it.
- **Standardised inputs, one memorable secret.** consider. Full legal
  name + domain + counter 1 + "Long Password" template defaults mean
  only the user-secret is remembered. tam-ring analogue: sane preset
  defaults (P04 presets) so the common case needs no config archaeology.
- **C reference implementation others embed.** adopt (P02 spirit).
  Spectre's api repo "isn't built directly; consumed as a submodule" —
  a small, dependency-light core. tam-ring/libtam should stay that small.

## Things to avoid

- **Derivation for revocable tokens.** Same hard line as LessPass:
  OAuth refresh tokens must be random and revocable per account (P04).
- **scrypt parameter surprises across versions.** v0–v3 differ in
  details; copying the sketch without the matching version's exact
  construction yields incompatible passwords. Specification-first or not at all.
- **Name standardisation as a usability trap.** "Full legal name" is a
  brittle input; tam-ring config must not hinge on legal-name spelling.
- **Truncated-template entropy.** Human-typable templates cap entropy;
  fine for site passwords, wrong for machine secrets.

## Where to look

- `README.md`: derivation sketch, worked example, component repos.
- `c/spectre-algorithm_v3.h`: v3 API (user key, site key, templates, crypted/state variants).
- `c/spectre-algorithm_{v0,v1,v2,v3}.c`: versioned implementations side by side.
- `c/spectre-algorithm.h`: shared types (`SpectreCounter`, `SpectreKeyPurpose`).
- `java/.../MPAlgorithm.java`, `MPTemplate.java`: second implementation.
