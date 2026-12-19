# Ideas from hydroxide

Checked against the source: emersion/hydroxide on Codeberg
(`master` branch), commit 02b3b6c (2026-10-25, "cmd/hydroxide: ask
user to complete human verification challenge"), read 2026-12-19.
Licence verified: MIT, fetched from `LICENSE` (MIT License,
Copyright (c) 2017 emersion). Principal developer: Simon Ser
(emersion) — the Codeberg owner record gives the full name.

## What it is

- **Project:** hydroxide, by Simon Ser
  (<https://codeberg.org/emersion/hydroxide>; the README's
  `git clone` line still says github.com, a migration leftover).
- **Language and license:** Go, MIT.
- **Scope:** a headless third-party ProtonMail bridge: IMAP,
  SMTP and CardDAV servers translating standard protocols into
  ProtonMail API requests, for power users running it on a
  server. Not OAuth: hydroxide logs into ProtonMail with the
  user's credentials (`hydroxide auth <username>`), receiving a
  generated 32-byte "bridge password" that encrypts the stored
  Proton credentials on disk and serves as the password mail
  clients use against the bridge. IMAP is explicitly
  work-in-progress ("Here be dragons").
- **Status:** active but casually maintained (the README carries
  the Casual Maintenance Intended badge); 35 releases.

## Ideas worth taking

- **Bridge password as a separate, generated secret.** consider
  (P02, P07+). The mail client never sees the real Proton
  password; it authenticates to hydroxide with a generated
  bridge password, and that same password is the encryption key
  for the stored upstream credential. Two separations in one
  move: client-facing credential ≠ upstream credential, and
  storage key = the secret the client already holds. tam-ring's
  bridge question (if any) should start here; hence `consider`.
- **Headless-first design.** adopt (P08). No GUI at all, CLI
  only, built for servers and SSH. The README rationale —
  "No GUI, only a CLI (so it runs in headless environments)" —
  is the P08 posture stated as a project rule.
- **One `auth` command, then a long-lived serve.** adopt (P04
  contrast). Enrolment (`hydroxide auth`) is a distinct,
  interactive step; serving afterwards needs no prompts. That
  enrol-then-run split mirrors tam-ring's authorize (P03) vs
  access (P04) separation, even though the credential differs.
- **Honest maturity labelling.** adopt (P06). The README warns
  IMAP is work-in-progress and the project is for power users,
  in the first screenful. tam-ring's own docs (P01 example
  config, P06 hardening notes) should label maturity the same
  way rather than letting users discover it.

## Things to avoid

- **Holding the user's primary password.** hydroxide stores
  Proton credentials (encrypted under the bridge password).
  That is a responsibility tam-ring must not take on for OAuth
  providers: tam-ring holds tokens (P02), never account
  passwords. The bridge-password trick reduces exposure to
  mail clients, not to the bridge host.
- **Reverse-engineered upstream APIs as a foundation.**
  hydroxide depends on Proton's private API behaviour, including
  human-verification challenges (the latest commit adds asking
  the user to complete one). Upstream breakage is a when, not
  an if. tam-ring's bridges, if ever built, inherit this risk
  visibly or not at all.
- **Unencrypted local connections.** The README-era warning
  that IMAP support "only supports unencrypted local
  connections" is fine on a private host and wrong anywhere
  else. A bridge that binds beyond loopback without TLS is a
  credential leak with a port number.
- **Stale clone instructions.** The README still clones from
  github.com while the project lives on Codeberg. Moved
  projects must update their front door; tam-ring's UPSTREAM
  records should carry the live URL, checked at read time.

## Where to look

- `README.md` (Codeberg `master`): rationale, the bridge
  password model, install and `hydroxide auth` flow.
- `LICENSE`: MIT text, Copyright (c) 2017 emersion.
- `cmd/hydroxide/main.go`: the auth command and human-
  verification prompt added at commit 02b3b6c.
- Codeberg repo record for emersion/hydroxide: default branch
  `master`, release counter, the github.com `original_url`.
