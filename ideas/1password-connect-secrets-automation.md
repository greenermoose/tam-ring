# Ideas from 1Password Connect / Secrets Automation

Checked against the source: Connect Go SDK commit fd5648e
(2026-11-30) and operator commit cba4e96 (2026-12-08), read
2026-12-19; Connect server itself is proprietary with no public
repo, ceiling there is vendor docs at 1password.dev/connect.

## What it is

- **Project:** 1Password Connect (Secrets Automation), by AgileBits.
- **Language and license:** server language undisclosed, proprietary.
  The public SDKs and operator are MIT (verified in each repo's
  `LICENSE`: "Copyright (c) 2021 1Password" / 2020) — but the SDK
  README is explicit that use of the APIs/services is governed by
  1Password's API Terms, so MIT covers the client code only.
- **Scope:** a self-hosted Connect server (two containers: API and
  sync) holds a copy of chosen 1Password vaults and serves them over
  a REST API (`GET /v1/vaults`, item CRUD, files, activity). Clients
  authenticate with a Bearer access token scoped to an explicit
  vault list (up to 100 vaults per token). Service accounts give the
  `op` CLI and SDKs programmatic access with read/write/share perms
  per vault. The Kubernetes operator reconciles `OnePasswordItem`
  resources and deployment annotations into native Secrets.

## Ideas worth taking

- **Scoped machine credentials, never the master password.** consider
  (P05). Scripts and pipelines get a token that can touch named
  vaults only — exactly the shape tam-ring's `client_secret_cmd` /
  `*_cmd` config already points at (see `oama.md`). If tam-ring
  fetches from an external vault later, ask for that preset: a
  per-vault, revocable token, not a user's credentials in a script.
- **Inject at the moment of use.** consider (P04, P05). The operator
  materialises a Secret only where an annotation asks, and the CLI
  injects env values per command. tam-ring's `access` contract
  (secret on stdout for one caller, then exit) is the same instinct:
  no standing decrypted copies.
- **Vault-by-vault allowlists on the token itself.** consider (P01,
  P05). The server enforces which vaults a token may name; the
  caller cannot widen it. tam-ring's config analogue: an account's
  backend reference names one store, and tam-ring refuses extras.
- **A small client library contract.** consider (P05). `connect/client.go`
  (`NewClient`, `NewClientFromEnvironment` reading `OP_CONNECT_HOST` /
  `OP_CONNECT_TOKEN`, `GetItem`, `GetVaults`, …) is a tidy shape to
  mirror for any future external-vault backend: host + token in,
  items out, errors typed.

## Things to avoid

- **A synced plaintext-adjacent copy.** Connect keeps the granted
  vaults' items available to serve; whoever holds a token reads them.
  That is a deliberate, stated trust boundary — fine for a server
  room, wrong as tam-ring's own store on a personal laptop.
- **Bearer tokens in environment variables as the only story.**
  `OP_CONNECT_TOKEN` in env is convenient and leaks into every child
  process and core dump. tam-ring should prefer file/secret-command
  references (P01/P05) and say so.
- **The Kubernetes operator.** Reconciling annotations into Secrets
  is cluster machinery; tam-ring has no cluster. Read it only for
  the injection pattern above.
- **Treating the MIT SDK licence as a platform licence.** The server
  is proprietary SaaS-linked software; nothing server-side can be
  built into or shipped with Tamlinux.

## Where to look

- `connect-sdk-go/connect/client.go`: client interface, env
  constructors, Bearer header in `buildRequest`.
- `connect-sdk-go/onepassword/items.go`, `vaults.go`: item model.
- `onepassword-operator/internal/controller/`: annotation-driven
  materialisation (`ItemPathAnnotation`, finalizers, restart).
- 1password.dev/connect (manage-connect, security, api-reference):
  token scoping, vault allowlists, API surface.
