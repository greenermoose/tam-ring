# Ideas from oauth2c

Checked against the source: oauth2c, master commit ddf1a12
(2026-09-23), read 2026-12-19.

## What it is

- **Project:** oauth2c, by SecureAuthCorp (formerly Cloudentity)
  (<https://github.com/SecureAuthCorp/oauth2c>).
- **Language and license:** Go, Apache-2.0 (verified in `LICENSE`).
- **Scope:** a one-shot diagnostic CLI covering nearly every grant
  type (authorization code, hybrid, implicit, password, client
  credentials, refresh token, JWT bearer, token exchange, device),
  every client-auth method (secret basic/post/JWT, private-key JWT,
  TLS client auth), PKCE, PAR (RFC 9126), JARM, DPoP (RFC 9449) and
  rich authorization requests. It prints each request it makes; it
  stores nothing between runs.

## Ideas worth taking

- **Show every request.** adopt (P03, P04). oauth2c's point is
  visibility: the exact authorize/token requests, endpoint by
  endpoint. tam-ring's enrolment/debug output should show the flow,
  scopes and endpoint used for an account, never the secrets.
- **Discovery first, overrides second.** adopt (P01, P04).
  `internal/oauth2/well_known.go` reads the
  `pushed_authorization_request_endpoint` and friends from
  `/.well-known/openid-configuration`; explicit endpoint flags
  override. tam-ring presets should work the same way.
- **PKCE is a switch, not an assumption.** adopt (P03).
  `ClientConfig.PKCE` in `internal/oauth2/oauth2.go`, applied in
  `request.go`; a provider that rejects PKCE can be diagnosed rather
  than guessed at.
- **PAR and DPoP named as options.** consider (P04). `RequestPAR`
  (`oauth2.go:132`) and `DPoPSignRequest` (`dpop.go:27`, `dpop+jwt`
  proof with thumbprint) exist behind flags. tam-ring takes them only
  if a real provider Fred uses needs them; sender-constraining is a
  genuine gain where supported.
- **Token exchange and JWT bearer in one tool.** consider (P04).
  `cmd/oauth2_token.go` covers exchange/JWT-bearer grants; useful for
  diagnosing an IdP, not for daily mail use.
- **Loopback callback with optional TLS.** consider (P03).
  `WaitForCallback` (`oauth2.go:216`) and `--callback-tls-cert/key`
  flags; tam-ring keeps plain loopback HTTP (pizauth reasoning) but
  the fixed `--callback-addr` is the `http_listen` idea again.

## Things to avoid

- **Implicit and password grants.** Supported here for completeness;
  tam-ring must not offer grants the modern guidance retires.
- **Secrets as command-line flags.** `--client-secret` puts the value
  in `ps` output and shell history. tam-ring takes secrets from
  config commands/store (oama pattern), never argv.
- **No persistence, no refresh custody.** oauth2c is a probe; it
  teaches protocol coverage, not storage. Do not copy its
  "print and exit" as tam-ring's whole model.
- **The flag surface as config design.** ~80 flags is a diagnostic
  tool's shape. tam-ring's config is a file with per-account fields
  (P01), not a flag per knob.

## Where to look

- `internal/oauth2/oauth2.go`: `RequestAuthorization`, `RequestPAR`,
  `RequestToken`, `WaitForCallback`.
- `internal/oauth2/request.go`, `dpop.go`, `well_known.go`: PKCE,
  DPoP, discovery fields.
- `cmd/oauth2_authorize_code.go`, `cmd/oauth2_device.go`,
  `cmd/oauth2_token.go`: per-grant command wiring.
- `README.md`: the full flag list is the coverage checklist.
