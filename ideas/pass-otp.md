# Ideas from pass-otp

Checked against the source: pass-otp 1.2.0 (`EXTENSION_VERSION`
in `otp.bash`), commit f944169 (2026-12-18), read 2026-12-19.

## What it is

- **Project:** pass-otp, Tad Fisher (original author; Alexandre
  Pujol is a current copyright holder in `otp.bash`)
  (<https://github.com/tadfisher/pass-otp>).
- **Language and licence (verified):** Bash. GPL-3.0-or-later:
  `LICENSE` is GPLv3 and `otp.bash` line 5 carries
  `SPDX-License-Identifier: GPL-3.0-or-later`. This resolves the
  CSV's "only/or-later varies" partial flag — the source at HEAD
  says or-later.
- **Scope:** a `pass` extension. An `otpauth://` line lives
  inside a regular pass entry (its own file or beside the
  password); `pass otp` validates the URI, generates the code
  with `oathtool`, optionally copies it to the clipboard
  (cleared after 45 seconds per README/usage), rewrites the
  HOTP counter in place, and can show/copy a QR form of the
  URI. Works with `pass` (age via passage too, per README).
- **Status:** active, slow-moving; HEAD 2026-12-18.

## Ideas worth taking

- **Secrets ride in the existing encrypted store; no new vault
  format.** consider (P02, P04). The token is one line —
  `otpauth://totp/Issuer:account?secret=...` — inside a normal
  GPG/age-encrypted pass file, optionally under an `otp:` key
  that is preserved on rewrite (`otp.bash`, README). This is the
  tam-ring-shaped TOTP design the CSV names. But tam-ring's
  store format is Fred's open question 5, so consider, not
  adopt: the transferable part is "reuse the store you have".
- **Strict URI validation before generation.** adopt (P04).
  `otp_parse_uri()` rejects a missing accountname, a non-base32
  secret, a missing HOTP counter, non-positive digits/period,
  and any algorithm outside SHA1/SHA256/SHA512 — each with a
  named error. tam-ring's TOTP parser should be this strict and
  this boring.
- **Read the secret interactively with retype, `-s` silent.**
  adopt (P04). `otp_read_secret()`/`otp_read_uri()` use `read -s`
  and a retype check; nothing secret is echoed or required on
  argv for the insert path. The escape hatch (`--echo`) exists
  and is named.
- **Clipboard with a timed clear.** consider (P06, P09). The
  code verb copies and clears after a fixed interval
  (`CLIP_TIME`, shown as 45 seconds in usage). Gorilla keeps a
  configurable multiplier on the same idea; tam-ring's prompt
  layer (P09) owns this decision with the clipboard story.
- **HOTP counter updated in the store, committed if git-backed.**
  consider (P02). Each generation rewrites the counter line
  (and commits when the store is a git repo, per README). The
  lesson: counter state is secret-adjacent data and belongs
  under the same lock as the store — see oama's lock warning.

Honest security model: confidentiality is exactly `pass`'s —
GPG or age encryption of the entry file, keyed outside the
tool. pass-otp adds no crypto of its own; it shells out to
`oathtool` for generation (`OATH=$(command -v oathtool)`). If
oathtool is invoked with the secret in argv, that invocation is
visible in `ps` on a multi-user system — the hazard oathtool's
own `-`/`@FILE` modes exist to avoid. tam-ring must check its
callee invocation, not just its store.

## Things to avoid

- **A new TOTP vault/format.** The whole point of this project
  is that none is needed. Reject any tam-ring design that
  starts from a bespoke OTP database.
- **Bash regex as a URI parser to copy verbatim.** The pattern
  in `otp_parse_uri()` works and is well tested, but tam-ring
  is C17; port the validation rules, not the regex.
- **QR display as a default.** `uri --qrcode` is opt-in. A QR
  of the secret on screen is a photo of the secret; keep it
  explicit.
- **Assuming `oathtool` is installed.** tam-ring either bundles
  its own HOTP/TOTP (a few dozen lines, RFC vectors above) or
  documents the dependency; silently degrading is not an option.

## Where to look

- `otp.bash`: `otp_parse_uri`, `otp_read_uri`,
  `otp_read_secret`, the code/uri/insert verbs, `CLIP_TIME`.
- `README.md`: usage, passff/browserpass interop, passage
  support.
- `tests/`: parsing and generation cases.
