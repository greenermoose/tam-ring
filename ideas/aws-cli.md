# Ideas from aws-cli

Checked against the source: aws-cli v2 branch, commit 71100ac
(2026-12-18; `awscli/__init__.py` reads `__version__ = '2.44.5'`),
read 2026-12-19. This is the vendor baseline tam-ring must
interoperate with, not a design to copy wholesale.

## What it is

- **Project:** AWS CLI v2, by Amazon Web Services
  (<https://github.com/aws/aws-cli>, `v2` branch).
- **Language and license:** Python, Apache-2.0 (verified in
  `LICENSE.txt` on the v2 branch; there is no root `LICENSE`).
- **Scope:** the whole AWS surface. The parts that matter here are
  IAM Identity Center support: `aws configure sso`, `aws sso
  login`/`logout`, shared `~/.aws/config` profiles with
  `sso_start_url`/`sso_account_id`/`sso_role_name`, browser PKCE
  login with a `--use-device-code` option, and botocore's cached
  SSO token refresh used by every SDK.

## Ideas worth taking

- **Interoperability is the contract.** adopt (P01, P04). Profiles
  in `~/.aws/config`, named SSO sessions, and the
  `credential_process` exit are how every AWS tool already finds
  credentials. tam-ring speaks these shapes where they apply instead
  of inventing parallel ones.
- **Device code as a login flag.** adopt (P05).
  `awscli/customizations/sso/login.py` accepts `use_device_code`
  alongside the browser flow — the browserless option is a first-
  class choice, previewed for VT/SSH users (P08).
- **Logout that actually clears the cached token.** adopt (P06).
  `awscli/customizations/sso/logout.py` exists as its own verb over
  `SSO_TOKEN_DIR = ~/.aws/sso/cache` (`utils.py`); "forget this
  account" (pizauth `revoke`) is a real operation with a real file
  removed.
- **Refresh is automatic and boring.** adopt (P04). botocore's
  credential chain refreshes the SSO token on use; no user-visible
  ceremony. tam-ring's renewal (P04) aims at the same invisibility,
  with expiry visible on request (Granted lesson).

## Things to avoid

- **The plaintext SSO token cache.** `~/.aws/sso/cache/*.json`
  holds bearer tokens readable by any process as the user; this is
  the anti-pattern Granted and aws-vault exist to fix. tam-ring
  encrypts/locks its store (P02) and says so.
- **Config written by wizards without review.** `aws configure sso`
  is fine interactively; tam-ring never rewrites user config as a
  side effect of fetching a token.
- **Python packaging weight.** aws-cli v2 ships a bundled runtime;
  tam-ring is C17 on libtam and must not follow.
- **Treating AWS semantics as the general account model.**
  Permission sets, `sso_region` vs `region`, and start URLs are AWS
  inventions; mail accounts (P01) share only the custody/output
  patterns.

## Where to look

- `awscli/customizations/sso/login.py`, `logout.py`, `utils.py`:
  PKCE/device-code login, logout, `SSO_TOKEN_DIR`.
- `awscli/customizations/sso/resolve.py`: how profiles resolve to
  SSO sessions.
- `README.rst`: supported Python versions and release posture.
- AWS CLI docs for `configure sso` (linked from README): the
  profile fields tam-ring must interoperate with.
