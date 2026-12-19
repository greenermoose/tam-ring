# Ideas from Granted

Checked against the source: Granted, main commit 9b5e870
(2026-11-22), read 2026-12-19. Common Fate wound down; the CLI
continues under fwd:cloudsec.

## What it is

- **Project:** Granted, by fwd:cloudsec (formerly Common Fate)
  (<https://github.com/fwdcloudsec/granted>).
- **Language and license:** Go, MIT (verified in `LICENCE` — note the
  spelling; there is no `LICENSE` file).
- **Scope:** an AWS IAM Identity Center front-end: it discovers the
  accounts/roles a user may assume, runs the SSO login (browser
  authorization-code or device-code), caches the SSO token in the OS
  keyring, and hands credentials to other tools via the AWS
  `credential_process` contract or direct profile writes. It can
  also open multiple AWS consoles in separate browser profiles.

## Ideas worth taking

- **SSO token in the system keychain, never plaintext.**
  adopt (P02, P05). `pkg/securestorage/securestorage.go` wraps the
  99designs `keyring` library (`Retrieve`/`Store`/`Clear`/`ListKeys`
  over JSON payloads); `sso_token_storage.go` and
  `idc_user_code_storage.go` hold the SSO and device-code state.
  This is the exact anti-pattern the research names: plaintext SSO
  caches in `~/.aws/sso/cache` are what Granted exists to replace.
- **`credential_process` JSON output.** adopt (P04).
  `pkg/granted/credential_process.go` (`printCredentials`) emits the
  AWS process-credentials shape (`Version`, ids, `Expiration`) so
  SDKs call Granted on demand instead of anyone copying credentials
  into files. Same contract family as saml2aws/okta-aws-cli.
- **Expiry is a first-class output.** adopt (P04, P06). Granted can
  print the SSO token expiry as JSON; callers and users can see
  when a re-login is coming instead of failing mid-command.
- **Device-code login for browserless terminals.** adopt (P05).
  `pkg/idclogin/headless.go`, `poll.go`, `browser.go` split the
  flows; the headless one is the VT/SSH path.
- **Duplicate-profile guard when writing AWS config.**
  consider (P04). `pkg/granted/awsmerge/` and
  `updateOrCreateProfileWithCredentialProcess` in `credentials.go`
  edit `~/.aws/config` without clobbering unrelated profiles.

## Things to avoid

- **Browser-profile console juggling as core scope.** Opening many
  AWS consoles at once (`pkg/console/`, `pkg/browser/`) is a fine
  feature and entirely beside tam-ring's mail-and-scripts purpose.
- **A `keyring` abstraction that hides which backend answered.**
  Granted's storage layer is clean, but the user must still be able
  to learn where the token actually lives (aws-vault's lesson).
- **Assuming Identity Center semantics.** Account/role discovery,
  permission sets and `sso_*` profile fields are AWS inventions.
  tam-ring's accounts are mail/provider accounts (P01); only the
  custody/output patterns transfer.

## Where to look

- `pkg/securestorage/`: keyring wrapper and the three token stores.
- `pkg/idclogin/`: `browser.go`, `authcode.go`, `headless.go`,
  `poll.go` — flow split and polling.
- `pkg/granted/credential_process.go`, `credentials.go`,
  `tokens.go`: output contract and profile management.
- `LICENCE`, `README.md`: verified MIT; goals stated up front.
