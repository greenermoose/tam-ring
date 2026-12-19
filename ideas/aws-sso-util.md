# Ideas from aws-sso-util

Checked against the source: aws-sso-util, master commit 0f94708
(2024-06-02), read 2026-12-19. The repo moved from benkehoe to the
61418 org; `aws-sso-credential-process` is its predecessor.

## What it is

- **Project:** aws-sso-util, by Ben Kehoe / 61418
  (<https://github.com/61418/aws-sso-util>).
- **Language and license:** Python, Apache-2.0 (verified in
  `LICENSE`).
- **Scope:** utilities around AWS IAM Identity Center (formerly AWS
  SSO): populating `~/.aws/config` profiles from the roles you can
  actually assume, login/logout, looking up account/role identifiers,
  a `credential-process` mode for SDKs, and CloudFormation helpers.
  The reusable logic is the `aws-sso-lib` library in `lib/`.

## Ideas worth taking

- **Generate client config from discovered accounts.** consider
  (P01, P04). `aws-sso-util configure populate` writes one profile
  per assumable role with configurable names (`docs/configure.md`,
  `lib/aws_sso_lib/config_file_writer.py`), instead of making the
  user hand-transcribe account IDs. tam-ring analogue: a setup verb
  that discovers what a provider offers and writes the account
  entries, which the user then reviews — generation with review,
  never silent rewriting.
- **Identifier lookup as a tool.** adopt (P04).
  `lib/aws_sso_lib/lookup.py` resolves names to IDs and back; the
  same need appears as "which account is this token for?" in every
  provider. tam-ring's `info`-style output (P06) answers it.
- **Login/logout as explicit verbs over a shared cache.**
  consider (P04). It drives the same Identity Center token cache
  the AWS CLI uses, but exposes logout deliberately; where a cached
  login lives and dies should be a named verb, not a side effect.
- **Library/CLI split.** adopt (P04). `aws-sso-lib` carries the
  logic (`sso.py`, `browser.py`, `assignments.py`); the CLI is thin.
  tam-ring is one C program, but the split (core fetch/refresh vs
  command surface) is the same discipline.

## Things to avoid

- **Writing config the user did not ask to have written that way.**
  `populate` is opt-in here and must stay opt-in anywhere;
  tam-ring never writes a config file on first run (oama lesson).
- **Depending on the AWS CLI's cache internals.** Sharing
  `~/.aws/sso/cache` is interoperability by accident of format; a
  format change breaks it silently. tam-ring owns its store (P02)
  and exports to others' contracts instead.
- **Python as a delivered runtime.** Tamlinux forbids Python in its
  repositories; aws-sso-util is a design reference only.
- **Stale HEAD.** Master tip is dated 2024-06-02 despite later tags
  in the repo; verify currency before relying on any detail.

## Where to look

- `lib/aws_sso_lib/sso.py`, `assignments.py`: login and role listing.
- `lib/aws_sso_lib/config_file_writer.py`, `lookup.py`: profile
  generation and identifier resolution.
- `cli/src/aws_sso_util/`, `docs/configure.md`,
  `docs/credential-process.md`: command surface and contracts.
- `README.md`: the utility list and config-population quickstart.
