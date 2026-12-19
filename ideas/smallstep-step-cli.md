# Ideas from smallstep step CLI

Checked against the source: step CLI v0.31.1 tag (`command/oauth/cmd.go`,
`command/ca/ca.go`) and `LICENSE` at HEAD, read 2026-12-19. This file covers
the whole `step` tool; the OAuth slice is shared with the CSV's separate
"step oauth" row, noted where relevant.

## What it is

- **Project:** `step`, by Smallstep Labs, <https://github.com/smallstep/cli>:
  "a zero trust swiss army knife" for X.509, SSH certs, JWT/OAuth, OATH OTP,
  ACME — and the client for step-ca.
- **Language and license:** Go. **Apache-2.0 verified in `LICENSE`** at HEAD.
- **Scope:** one binary, small verbs under groups: `step certificate`, `step ca`,
  `step crypto` (JWT/JWS/JWE/JWK, `otp`, `kdf`, `hash`), `step oauth`, plus SSH
  commands. Offline crypto operations work with no server; CA operations talk
  to step-ca or any ACMEv2 CA (README).
- **Status:** active (v0.31.1 latest release at check time). Principal
  developer: Smallstep Labs.

## Ideas worth taking

- **Header-printing one-shot OAuth for scripts.** adopt (P03/P04). `command/oauth/cmd.go`:
  `oauthCmd`, `newOauth(...)`, `Exchange`, and the four flow drivers
  `DoLoopbackAuthorization`, `DoManualAuthorization`, `DoDeviceAuthorization`
  (with `deviceAuthzTokenPoll`), `DoTwoLeggedAuthorization`, plus
  `DoJWTAuthorization`. It prints a curl-ready `Authorization` header — the
  exact stdout-token contract tam-ring P04 wants. The flow-driver split is
  the shape to mirror.
- **Discovery first, config second.** adopt (P03). `disco()` fetches the
  provider's OIDC discovery document instead of hard-coding endpoints per
  provider. tam-ring presets (P04) should prefer discovery where the
  provider offers it, with static endpoints as fallback.
- **One tool, grouped small verbs, boring exit codes.** adopt (P01 CLI shape).
  `command/ca/ca.go` registers subcommands declaratively; every operation is
  `step <group> <verb>`. tam-ring's command surface (`authorize`, `access`,
  `renew`, `show`, `printenv` — oama shape) should stay this flat and scriptable.
- **Offline crypto verbs with no daemon and no account.** adopt (P09-adjacent
  testability). `step crypto otp` (TOTP generation/verify), `kdf`, `hash`
  run locally on files/strings (README). tam-ring's TOTP/seed handling, if
  Fred scopes it in, should likewise be a pure local verb over the store,
  never a service.
- **Client for a CA it does not run.** consider (P05). `step ca` obtains,
  renews and revokes against step-ca *or any ACMEv2 server* (README). The
  transferable point is protocol-client discipline: speak ACME/OIDC as a
  client, assume nothing about the far end beyond the spec.

## Things to avoid

- **Swiss-army scope creep.** Certificates, JWE, NaCl, KDFs, ACME client,
  trust-store installer in one binary is a lot of surface for tam-ring,
  whose scope is holder/agent for app passwords and OAuth tokens. Borrow
  verb discipline, not the verb list.
- **Its loopback server details as-is.** `NewServer` uses an httptest-style
  server and `ServeHTTP`/`implicitHandler` handle callbacks; tam-ring (P03)
  holds its exact chosen port open itself (oama.md note) rather than
  close-then-reopen. Learn the flows, keep tam-ring's socket rule.
- **The Go toolchain as a tam-ring dependency.** Reference implementation
  only; tam-ring is C17 + libtam calling system tools.

## Where to look

- `command/oauth/cmd.go`: `oauthCmd`, `newOauth`, `disco`, `postForm`,
  `DoLoopbackAuthorization`, `DoDeviceAuthorization`, `Exchange`.
- `command/ca/ca.go`: subcommand registration pattern (`BetaCommand`).
- `README.md`: the full verb map (`certificate`/`ca`/`crypto`/`oauth`).
- `LICENSE`: Apache-2.0.
