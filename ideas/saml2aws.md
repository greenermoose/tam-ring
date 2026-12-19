# Ideas from saml2aws

Checked against the source: saml2aws, master commit 65195ee
(2025-05-13), read 2026-12-19. Note the commit date: this is the
stalest tree in this batch, still the reference SAML implementation.

## What it is

- **Project:** saml2aws, by Versent
  (<https://github.com/Versent/saml2aws>).
- **Language and license:** Go, MIT (verified in `LICENSE.md`).
- **Scope:** logs in to a SAML IdP (ADFS, PingFederate, Okta,
  Keycloak, AzureAD, Shibboleth, OneLogin, JumpCloud, a
  Playwright-driven Chromium "Browser" provider, and more), takes
  the SAML assertion's AWS roles, exchanges it via STS
  `AssumeRoleWithSAML`, and writes an AWS profile, execs a command,
  or prints `credential_process` JSON.

## Ideas worth taking

- **One assertion, three deliveries.** consider (P04).
  `cmd/saml2aws/commands/login.go` writes a profile, and
  `PrintCredentialProcess` (line 462) emits the same credentials as
  process JSON; `saml2aws exec` is the third. tam-ring decides its
  delivery contracts (stdout, JSON, exec) once and serves all three
  from one fetch.
- **Named IdP accounts in config.** adopt (P01). `pkg/cfg` holds
  per-account IdP URL/provider/role settings with an `saml`
  default; multiple accounts coexist, which is tam-ring's account
  model with SAML labels.
- **SAML cache with a stated validity window.** consider (P02, P06).
  `pkg/samlcache/samlcache.go` caches the assertion at `0600` and
  checks its validity (`assertion_validity_template.gotmpl`) before
  reuse. Caching a short-lived assertion is legitimate; caching it
  unencrypted on disk (see below) is the part not to copy.
- **Provider-per-IdP modules.** consider (P04). `pkg/provider/`
  has one package per IdP (with README each); IdP quirks are
  quarantined where they belong. tam-ring presets (P04) are the
  same shape at smaller scale.
- **Honest README caveats.** adopt (P06). "Aside from Okta, most of
  the providers are using screen scraping" is printed in the
  project's own README. tam-ring documents its weak paths just as
  plainly.

## Things to avoid

- **The unencrypted SAML cache.** The README says it ("the cache is
  not encrypted"); `0600` permissions are the only protection, and
  anyone who can read the file owns the session until expiry.
  tam-ring encrypts at rest (P02) or keeps nothing.
- **Screen-scraping IdP login pages.** Brittle by construction; the
  Playwright Chromium provider additionally drags a browser into a
  credential tool. Prefer OIDC/device flows; SAML is an adapter for
  IdPs that offer nothing else.
- **Form-based password prompting as the only credential path.**
  MFA handling varies per provider and several are unsupported
  (README notes Auth0 MFA). tam-ring must not promise what the IdP
  will not do.
- **Slow cadence as a planning signal.** HEAD is from 2025-05;
  treat saml2aws as a design reference, not a dependency to build on.

## Where to look

- `cmd/saml2aws/commands/login.go`: login flow, `AssumeRoleWithSAML`,
  `PrintCredentialProcess`.
- `pkg/samlcache/samlcache.go`: cache file, permissions, validity.
- `pkg/provider/`: per-IdP login modules and their READMEs.
- `pkg/cfg/`, `pkg/creds/`: named-account config and credential
  input.
- `README.md`: supported IdPs, caveats, credential-process section.
