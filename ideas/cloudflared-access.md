# Ideas from cloudflared access

Checked against the source: cloudflare/cloudflared `master`
branch, commit 73fc76d (2026-12-17), read 2026-12-19. Licence
verified for the client: Apache-2.0, fetched from `LICENSE`.
The Cloudflare edge service the client talks to is proprietary;
the CSV's split ("Apache-2.0 (client; Cloudflare edge service
proprietary)") is confirmed as the right framing.

## What it is

- **Project:** cloudflared, by Cloudflare
  (<https://github.com/cloudflare/cloudflared>) — the Cloudflare
  Tunnel client. This note covers only its `access` subcommands.
- **Language and license:** Go, Apache-2.0 (client).
- **Scope:** `cloudflared access login <app-url>` runs a browser
  sign-in against the application's identity provider and stores
  a JWT scoped to that user, that application, and a
  session duration set by the administrator. `access token`
  prints the JWT for scripts; `access curl` injects it as a
  header; `access ssh` (and `ssh-gen` short-lived certificates)
  proxies TCP/SSH to Access-protected origins.
- **Status:** active; see `cmd/cloudflared/access/cmd.go` for
  the command tree at the commit above.

## Ideas worth taking

- **Login per application, token scoped per application.**
  consider (P04). The login URL is the application, and the
  resulting JWT carries that application's audience and the
  admin-set session lifetime. That is the per-application grant
  shape tam-ring's account model must decide on (Fred's open
  question), so `consider` — but the scoping discipline, token
  audience equals the thing you logged in for, is the part to
  keep regardless of the answer.
- **The login/token/curl split.** adopt (P04). Three verbs with
  three jobs: acquire (`login`), emit (`token`, stdout only,
  with `--quiet`/`--no-verbose` variants), and use-on-your-behalf
  (`curl` adds the header itself). tam-ring's P04 surface
  (access/printenv, plus exec in later plans) should keep those
  jobs as separate verbs rather than flags on one command.
- **Headless login prints the URL.** adopt (P03, P08). The
  `login` description in `cmd.go` states the browser launches
  normally, but "for headless systems, a url is provided".
  Same rule as gh's flow: browser-open failure degrades to a
  printed URL the user can open elsewhere.
- **SSH short-lived certificates as a delivery shape.**
  consider (P09 boundary). `access ssh-gen` mints a short-lived
  cert and prints the exact `~/.ssh/config` stanza (Match host
  with `ProxyCommand cloudflared access ssh`). Printing copyable
  client config for the minted credential is a tidy pattern for
  any tam-ring integration that hands credentials to another
  tool (P05 git helper config included).

## Things to avoid

- **Vendor edge dependency.** Every token here is meaningful
  only inside Cloudflare Access; the client is open, the
  authorization decision is a proprietary service. tam-ring
  must not let a vendor's session policy become its own
  lifetime model by osmosis.
- **Service-token secrets on the command line.** The `access
  ssh` flags take `--service-token-id` and
  `--service-token-secret` as arguments, visible in process
  listings. tam-ring never accepts secrets as argv (P02 pipes
  and files only); this is the anti-pattern in a maintained tool.
- **Sentry baked into a credential tool.** `cmd.go` imports
  sentry-go with a hard-coded DSN. Crash reporting that phones
  home from an auth tool is a posture tam-ring should reject
  outright (P06): failures go to the user's journal and exit
  status, nowhere else.
- **A tunnel daemon's weight for a token tool.** cloudflared is
  a large Go program; the access verbs are a slice of it.
  tam-ring takes the verb split and the scoping, not the tree.

## Where to look

- `cmd/cloudflared/access/cmd.go`: `Commands()` — login, curl,
  token, ssh, ssh-gen definitions, flags, the SSH config template.
- `token/` package: JWT storage and retrieval behind
  `access token`.
- `README.md`: Tunnel client scope, `access help` pointer.
- Cloudflare One docs, Access application/login pages:
  session duration and IdP behaviour the client relies on.
