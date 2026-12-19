# Ideas from mutt_oauth2.py

Checked against the source: the script as shipped in Mutt's
contrib tree (`contrib/mutt_oauth2.py`, mutt `master`, head commit
b9f2a82 dated 2026-12-19; the script itself is version 2026-11-07),
read 2026-12-19. This corrects the CSV row, which said "no public
repo found": the canonical copy now lives in the Mutt repository.
Licence resolved from the file header: GPL-2.0-or-later ("either
version 2 of the License, or (at your option) any later version"),
Copyright (C) 2020 Alexander Perlis. Principal developer: Alexander
Perlis (original, 2020); the 2026-11-07 revision is by Aiden Woodruff.

## What it is

- **Project:** mutt_oauth2.py, a single-file Python 3 script
  (about 19 KB) that Mutt calls via `imap_authenticators` /
  `postponed`/`smtp_authenticators` hooks.
- **Language and license:** Python, GPL-2.0-or-later (file header).
- **Scope:** `--authorize` runs the browser (or device-code) flow
  and writes an encrypted token file; without it, each call decrypts,
  refreshes if expired, rewrites the file, and prints a SASL
  XOAUTH2 string for IMAP/POP/SMTP. Google and Microsoft
  registrations are built in; encryption is delegated to external
  pipes (example: `gpg --encrypt`/`--decrypt` on stdin/stdout).
- **Status:** historical script, still shipped in Mutt contrib and
  still updated (2026-11-07 revision); maintenance is by Mutt's
  contrib, not a project of its own.

## Ideas worth taking

- **Encryption pipes as the storage seam.** adopt (P02). `ENCRYPTION_PIPE`
  and `DECRYPTION_PIPE` are just argv lists talking stdin/stdout;
  the script neither knows nor cares whether gpg, age or anything
  else is behind them. tam-ring calls `gpg`/`secret-tool` as
  programs (P02); this script is the minimalist proof that the
  seam carries a whole token lifecycle.
- **One file format: a JSON token record, encrypted whole.**
  adopt (P02). Access token, refresh token, expiry and (since the
  2026 revision) client ID/secret live in one JSON object,
  encrypted as a unit. Blunt, inspectable-after-decrypt, and
  easy to reason about — the shape tam-ring's per-account record
  (P02) should stay close to.
- **Refresh-or-die message with the remedy attached.** adopt (P04).
  On a failed refresh the script prints the likely cause and the
  exact command to re-authorize ("Run script with --authorize").
  tam-ring's exit-status-plus-stderr (P04/P06) should carry the
  same "what to do next" text, not a bare error code.
- **Device-code endpoint in the built-in registrations.**
  adopt (P05). Both `google` and `microsoft` entries list a
  `devicecode_endpoint` beside the authorize endpoint, so the
  browserless path is data, not a separate code path. tam-ring
  presets (P04/P05) should do the same.
- **The honesty header.** consider (P01). The comment above the
  pipes says the token file must be encrypted because it holds
  multi-use bearer tokens needing no further verification. That
  one sentence is the security model, stated where the user
  edits the config. tam-ring's example config (P01) should
  carry equivalent plain words.

## Things to avoid

- **Every mail client shipping its own copy of this logic.** The
  research file's framing is right: mutt got a script, so did
  other clients, each with its own token file, refresh bugs and
  expiry handling. tam-ring exists so this logic lives once
  (P02-P04); mutt_oauth2.py is the cautionary tale and the
  stopgap, not the model.
- **Hard-coded `YOUR_GPG_IDENTITY` placeholder.** The shipped
  example cannot work until edited, and the failure mode is a
  gpg error deep in a refresh. tam-ring must not write config
  the user did not ask for (the oama lesson, P01).
- **No lock around the token file.** Two refreshes at once race
  on the same fixed-path file — the oama flaw repeated. tam-ring
  locks first (P02, P04).
- **Python in a Tamlinux repository.** This is a reference for
  behaviour only; tam-ring implements its share in C17 (Plan 68
  forbids Python in Tamlinux repos, tests included).

## Where to look

- `contrib/mutt_oauth2.py` in mutt (gitlab.com/muttmua/mutt):
  the header and pipe definitions (lines 1-54), the `registrations`
  table, `access_token_valid`/`update_tokens`, the `--authorize`
  loopback handler (`MyHandler`), `build_sasl_string`.
- Mutt manual, "OAuth2" section: how Mutt invokes the script.
- The 2020-08-07 original (same file's history): the version
  Fred's generation of copies descends from, including the older
  `urn:ietf:wg:oauth:2.0:oob` Google redirect.
