# Ideas from gimme-aws-creds

Checked against the source: gimme-aws-creds, master commit 019764a
(2026-06-02), read 2026-12-19.

## What it is

- **Project:** gimme-aws-creds, by Nike, Inc.
  (<https://github.com/Nike-Inc/gimme-aws-creds>).
- **Language and license:** Python 3.10+, Apache-2.0 (verified in
  `LICENSE`).
- **Scope:** an Okta-SAML-to-AWS getter: it signs in to Okta (Classic
  API flow or Identity Engine with device authorization), collects
  the SAML assertion, exchanges it via STS `AssumeRoleWithSAML` for
  short-lived AWS credentials, and writes a profile or prints JSON.
  Optional Alibaba Cloud RAM credentials use the same SAML path.

## Ideas worth taking

- **Pick the app and role visibly, every time by default.**
  consider (P04). gimme prompts for Okta application and role (or
  takes a configured per-profile `app_id`/`role_arn`); the user sees
  which identity they are about to receive before credentials exist.
  tam-ring shows account/scope/expiry the same way when a provider
  offers a choice.
- **Never store the IdP password unless asked, and then in the
  keychain.** consider (P05). Config can enable the system keychain
  via `keyring` (`gimme_aws_creds/okta_classic.py`, `config.py`
  "Disable the use of the system keychain to store the user's
  password"); the default prompts. Any stored password is the user's
  explicit choice, visible in config.
- **Two Okta flows behind one interface.** consider (P04).
  Classic (`okta_classic.py`) and Identity Engine
  (`okta_identity_engine.py`, device authorization flow) differ
  underneath; IdPs move, so tam-ring presets should expect quirks,
  not one clean OIDC path (research lesson 4).
- **JSON output and profile writing as separate modes.**
  consider (P04). `--action-store-json-creds`/: generating
  credentials as JSON and storing them are distinct actions; a
  getter that only prints forces every caller to re-implement
  storage.
- **Debug output masks secrets.** adopt (P06).
  `gimme_aws_creds/debug_formatter.py` redacts `password`,
  `SAMLResponse`, `device_token`, `api_key` substrings before
  printing debug logs. tam-ring's diagnostics adopt the same habit.

## Things to avoid

- **Screen-scraping an IdP as the only path.** The Classic flow
  drives Okta's web API/forms; it breaks when the IdP changes its
  pages (the README's own "troubleshooting" section is long).
  Prefer OIDC/device flows; SAML scraping is a last resort adapter.
- **A Python API and plugin surface as the contract.** Fine for a
  Nike-internal-turned-public tool; tam-ring is C17 and must not
  import Python (Tamlinux rule) or promise a library API.
- **Long-lived stored IdP passwords, even in a keychain, as a
  default.** It makes MFA prompts disappear and mistakes
  convenience for custody; if ever offered, it is Fred's explicit
  open question, not a default.

## Where to look

- `gimme_aws_creds/main.py`: action dispatch, credential generation.
- `gimme_aws_creds/okta_classic.py`, `okta_identity_engine.py`:
  the two IdP flows and keyring use.
- `gimme_aws_creds/config.py`, `debug_formatter.py`: config fields,
  secret masking.
- `README.md`: configuration parameters and the Identity Engine /
  device-authorization notes.
