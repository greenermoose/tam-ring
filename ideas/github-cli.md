# Ideas from GitHub CLI (`gh auth`)

Checked against the source: cli/cli `trunk` branch, commit c74e78b
(2026-12-18), read 2026-12-19. Licence verified: MIT, fetched from
`LICENSE` on trunk ("MIT License, Copyright (c) 2019 GitHub Inc.").

## What it is

- **Project:** GitHub CLI (`gh`), by GitHub
  (<https://github.com/cli/cli>).
- **Language and license:** Go, MIT.
- **Scope:** `gh auth login/status/switch/logout/refresh/setup-git`,
  web and device OAuth flows, tokens kept in the system credential
  store with a `hosts.yml` file fallback, multiple accounts per
  host with an active-account switch. From v2.108.0, `gh auth
  login` defaults to expiring, auto-refreshed tokens where the
  host supports them.
- **Status:** active; `trunk` default branch, very recent commits.

## Ideas worth taking

- **Expiring tokens when the server offers them, plain tokens
  otherwise — and say which you got.** adopt (P04). In
  `internal/authflow/flow.go`, `AuthFlow(..., requestRefreshToken)`
  feature-detects `ExpiringTokens` support, warns when falling
  back to a non-expiring token ("Expiring tokens require GitHub
  Enterprise Server 3.23 or later. Requesting a non-expiring token
  instead."), and returns `AuthResult.Refreshable` only when the
  server issued a refresh token. tam-ring should make the same
  distinction visible rather than storing whatever arrived as if
  it were equivalent.
- **Multiple accounts per host, with an explicit switch.**
  consider (P01, P04). `gh auth switch` changes the active account
  per host; `gh auth status` shows each. tam-ring's account model
  is Fred's open question, so the switch UX is `consider`, but
  "account is named state the user can see and change" is the
  part to carry into P01's config validation.
- **Secure store by default, file fallback named as fallback.**
  adopt (P02). Tokens go to the OS credential store (keyring /
  Credential Manager / Keychain via go-keyring) with `hosts.yml`
  only as the fallback when no store is available. tam-ring's
  P02 order (gpg file or Secret Service) differs, but the rule —
  the weaker store is a labelled downgrade, never silent —
  matches the research file's plaintext-fallback warning.
- **Browser failure is a printed URL, not a dead end.** adopt
  (P03). `flow.go`'s `BrowseURL` prints the URL and prompts
  "Press Enter" when interactive, and on browser-launch failure
  prints the URL for manual entry. The copy-code-to-clipboard
  path (`isCopyToClipboard`) is the device-flow equivalent.
- **`setup-git` bridging to the git credential helper protocol.**
  consider (P05). `gh auth setup-git` configures git to ask `gh`
  for credentials, i.e. the vendor CLI speaks the existing helper
  protocol instead of inventing a git-only path. That is the
  interoperability shape tam-ring should prefer for its git story.

## Things to avoid

- **An embedded OAuth client secret.** `flow.go` carries
  `oauthClientSecret` in source with the comment that public-client
  secrets can be extracted; that is correct for a public client,
  but tam-ring must not copy the value or the pattern of treating
  it as a secret to protect. Client registration is Fred's open
  question (whose client ID?).
- **Token files that mix config and credentials.** `hosts.yml`
  can hold tokens when the file fallback is in play. tam-ring
  keeps metadata and secrets separate (P01/P02), so the fallback
  here is a warning example, not a model.
- **A full GitHub API CLI as the vehicle.** The auth code is a
  small slice of a very large tree. Nothing in tam-ring needs
  pull-request commands to borrow `authflow`'s shape.

## Where to look

- `internal/authflow/flow.go`: web/device flow, expiring-token
  detection, `AuthResult.Refreshable`, browser fallback text.
- `pkg/cmd/auth/login/login.go`, `pkg/cmd/auth/status/status.go`,
  `pkg/cmd/auth/switch/switch.go`: login modes, multi-account state.
- `internal/config/config_file.go` and the keyring wiring in
  `internal/config/`: store-versus-file token placement.
- `pkg/cmd/auth/setupgit/`: the git credential-helper bridge.
- <https://cli.github.com/manual/gh_auth>: the documented surface.
