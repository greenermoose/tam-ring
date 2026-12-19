# Ideas from step oauth

Checked against the source: smallstep/cli, master commit af04dfb
(2026-12-15); `step oauth` is one command in a large Go toolkit,
read 2026-12-19.

## What it is

- **Project:** step CLI (`step oauth`), by Smallstep
  (<https://github.com/smallstep/cli>).
- **Language and license:** Go, Apache-2.0 (verified in `LICENSE`).
- **Scope:** `step oauth` adds an OAuth 2.0 sign-in flow to any CLI
  app: authorization-code, out-of-band (OOB), JWT-bearer and refresh
  flows, printing an access token or an OIDC ID token, as a bare
  token or as an `Authorization` header. The rest of `step` (X.509,
  SSH certificates, ACME) is out of scope here.

## Ideas worth taking

- **`--header` and `--bare` output modes.** adopt (P04).
  `command/oauth/cmd.go` flags `--header` (full `Authorization`
  header), `--bare` (token only) and `--oidc` (ID token instead of
  access token): three one-line outputs for three script shapes,
  same idea as oauth2l, independently arrived at.
- **Refresh token as an explicit flow.** adopt (P04). The command
  takes `--refresh-token` and a token endpoint directly; tam-ring's
  `renew` is the same operation with a stored grant behind it.
- **OOB/device fallback named in the same command.** consider (P03,
  P05). `--authorization-endpoint` without `--token-endpoint` selects
  the OOB flow and the device flow is detected alongside
  (`isOOBFlow, isDeviceFlow` in `oauthCmd`); one command, flow chosen
  by flags, no separate tool.
- **`--prompt` values passed through.** adopt (P03). The `prompt`
  flag (`login`, `consent`, `select_account`) is documented in the
  command help with the spec's own words; tam-ring exposes
  `select_account`/`login` the same way when a provider needs
  re-authentication.
- **One-shot, no storage.** adopt (P04). step oauth obtains and
  prints; custody lives elsewhere. That split (tool fetches, store
  keeps) is tam-ring's `access` if the store stays encrypted (P02).

## Things to avoid

- **Client secret on the command line / flags as custody.**
  `--client-secret`-style flags are for a demo-grade one-shot tool;
  tam-ring keeps app credentials in config commands or the store.
- **OOB copy-paste as a primary flow.** It survives in step oauth
  for legacy providers; tam-ring's fallbacks are loopback and device
  code (P03, P05), not pasted codes.
- **The rest of the toolkit.** PKI/SSH-certificate machinery is a
  different product; tam-ring takes the oauth command's shape only.

## Where to look

- `command/oauth/cmd.go`: the whole command — flags, flow selection,
  `--header`/`--bare`/`--oidc` output, `oauthCmd`, `Validate`.
- README "step oauth" entry: flow list and the
  `step crypto jwt verify` companion for checking ID tokens.
