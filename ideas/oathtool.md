# Ideas from oathtool (OATH Toolkit)

Checked against the source: OATH Toolkit 2.6.14 (`NEWS`, release
2026-01-27), commit 55598d9 (2026-01-27), read 2026-12-19. The
CSV lists the upstream as the same Codeberg project; the
in-tree README points at codeberg.org/oath-toolkit.

## What it is

- **Project:** OATH Toolkit, Simon Josefsson and contributors
  (<https://codeberg.org/jas/oath-toolkit>; in-tree README also
  names codeberg.org/oath-toolkit/oath-toolkit).
- **Language and licence (verified):** C. Split licence, exactly
  as the CSV says: `oathtool` and the toolkit are GPL-3.0-or-later
  (`COPYING`, README "License" section), while `liboath` and
  `libpskc` are LGPL-2.1-or-later (`COPYING.LESSERv2`) and may be
  used under GPLv3+ at the holder's choice.
- **Scope:** `liboath` (HOTP RFC 4226, TOTP RFC 6238),
  `libpskc` (PSKC RFC 6030 key containers), the `oathtool` and
  `pskctool` command-line tools, and `pam_oath`. tam-ring cares
  about the first three.
- **Status:** active, slow-moving (2.6.14, 2026-01-27).

## Ideas worth taking

- **Read the secret from stdin or a file, not only argv.**
  adopt (P04). `oathtool/oathtool.ggo` says it plainly: KEY `-`
  reads standard input, `@FILE` reads a file, and a hex argument
  is "not recommended on multi-user systems" because argv is
  visible in `ps`. Any tam-ring TOTP path must offer the stdin
  route and document the argv route as exposed.
- **Step size, start time and `--now` as options.** adopt (P04).
  `oathtool.ggo` exposes `--time-step-size` (default `30s`),
  `--start-time`, `--now` and `--window` (validate against N
  neighbouring codes). Testability and clock-skew tolerance are
  built into the interface, not bolted on. tam-ring's code
  generator, if any, should accept the same knobs for tests.
- **`--window` for validation.** consider (P04). Generating and
  validating are separate verbs (`oathtool.c` dispatches on
  `maybe_read_input` and the hotp/totp modes); validation looks
  at neighbours so a slightly-off clock still verifies. Most
  tam-ring use is generation only, so consider.
- **PSKC as the documented container format.** consider (P02,
  P05). `libpskc` exists because interoperable secret
  containers matter for migration. tam-ring's format decision
  (open question 5) stays Fred's; PSKC is the evidence that a
  standard container was worth standardising.
- **Self-tests shipped and run by `make check`.** consider
  (P06). `liboath/tests/` and `oathtool/tests/` carry RFC test
  vectors. TOTP is short enough that vectors are the spec.

## Things to avoid

- **Secrets on the command line as the normal path.** The tool
  itself warns against it. pass-otp inherits this hazard when
  it shells out (see `pass-otp.md`); tam-ring must not.
- **pam_oath as a model for tam-ring.** It is a login-stack
  module; tam-ring explicitly does not own rootstock login.
  Its usersfile handling (`liboath/usersfile.c`) is PAM-shaped
  and stays there.
- **Linking liboath without noting the licence pair.** LGPL
  for the library, GPL for the tool. Fine to link; check the
  boundary before copying code into a differently-licensed
  tree (tam-ring's own licence choice is Fred's, not ours).
- **Hex-encoded secrets as an interchange format.** Supported
  for scripting convenience; base32 (`-b`) is the format otpauth
  URIs and users actually carry.

## Where to look

- `oathtool/oathtool.ggo`: the option surface, including stdin
  and @FILE secret input.
- `oathtool/oathtool.c`: dispatch, `maybe_read_input`.
- `liboath/hotp.c`, `liboath/totp.c`, `liboath/oath.h.in`: the
  engine pass-otp and others call.
- `liboath/usersfile.c`: PAM-boundary file format (read to
  know what not to copy).
- `libpskc/`: PSKC container support.
- `README`, `NEWS`: licence split and release history.
