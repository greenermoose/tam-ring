# Ideas from oauth2-proxy

Checked against the source: oauth2-proxy master, commit b5f2ba9
(pushed 2026-12-19), latest release v7.15.6, read 2026-12-19.

## What it is

- **Project:** oauth2-proxy (CNCF Sandbox), oauth2-proxy project,
  <https://github.com/oauth2-proxy/oauth2-proxy>.
- **Language and license:** Go. `LICENSE` fetched and verified:
  MIT. GitHub licence API agrees (MIT).
- **Scope:** a reverse proxy / middleware that puts OAuth2/OIDC
  sign-in in front of web apps: generic OIDC plus provider
  presets (Google, Microsoft Entra ID, GitHub, login.gov, ...),
  session cookies, and identity header injection
  (`X-Auth-Request-*`) for upstreams. Server-side, often in
  containers; not a desktop token agent.
- **Status:** active (7.15.x in 2026; pushed 2026-12-19).

## Ideas worth taking

- **Generic OIDC core, provider presets as configuration.**
  consider (P04). README: "generic OIDC client or a specific
  implementation for Google, Microsoft Entra ID, GitHub..."
  tam-ring's presets (adopted from oama/pizauth) are the desktop
  version of this split; oauth2-proxy is evidence the split
  scales to many providers without per-provider code paths.
- **Sessions encrypted at rest, ticket in the cookie.**
  consider (P02, P04). `docs/docs/configuration/sessions.md`:
  the Redis backend stores sessions encrypted under a per-session
  secret; the browser carries only `{CookieName}-{ticketID}.{secret}`
  (128-bit random ticket, 128-bit secret). The transferable idea
  is per-entry encryption keys, which sops-style wrapping (P02)
  already gestures at — but tam-ring's store format is open.
- **Cookie storage cannot lock; refresh conflicts force
  re-authentication — said out loud.** adopt (P02, P04 style).
  The same doc warns the default cookie backend "cannot lock
  sessions and while updating and refreshing sessions, there can
  be conflicts". tam-ring's lock-first refresh (the oama
  avoid-list) is the corrective; keep documenting the failure
  mode either way.
- **Header injection as the upstream contract.** consider (P06).
  Injecting `X-Auth-Request-Email` etc. is how upstreams learn
  identity without speaking OIDC. tam-ring's exec/env contract
  (P06 hooks) is the local analogue: hand the *child* a finished
  credential, never make it parse tokens.
- **`--cookie-secret` mandatory when state lives client-side.**
  adopt (P01 style). oauth2-proxy refuses to encrypt cookies
  without an explicit secret. tam-ring should likewise refuse
  to write a token store it cannot encrypt, rather than falling
  back to plaintext silently.

## Things to avoid

- **Being a proxy.** tam-ring vends tokens to local processes;
  it does not terminate HTTP sessions for web apps. No cookies,
  no Redis, no upstream servers.
- **Session lifetime config surface.** Cookie/session expiry,
  refresh timers and Redis TTLs solve a multi-user web problem
  tam-ring does not have (on-demand calls, P04).
- **Go + container runtime weight in the core.** tam-ring is
  C17 + libtam + curl; oauth2-proxy is a large Go service
  (~20 MB repository). Read for provider/session shape only.

## Where to look

- `README.md`: reverse-proxy vs middleware modes, providers.
- `docs/docs/configuration/sessions.md`: cookie vs Redis stores,
  ticket format, lock conflict warning.
- `pkg/apis/options/options.go`: configuration surface
  (email domains, trusted proxies, inject headers, providers).
- `pkg/providers/`: generic OIDC and per-provider implementations.
- `LICENSE`: verified MIT.
