# Ideas from Vault Agent

Checked against the source: Vault v1.19.0 tag, `command/agent.go`
(`AgentCommand.Run` at line 175, `loadConfig`, `reloadConfig`),
`command/agent/config/config.go`, `command/agent/template/template.go`, read
2026-12-19. Same repo/binary/licence as Vault (BUSL-1.1); the CSV keeps a
distinct row because the local-agent role is distinct, and this file follows suit.

## What it is

- **Project:** Vault Agent, part of HashiCorp Vault,
  <https://github.com/hashicorp/vault> (docs: Vault Agent and Proxy).
- **Language and license:** Go. **BUSL-1.1** (same `LICENSE` as Vault; the
  agent file header at v1.19.0 carries `SPDX-License-Identifier: BUSL-1.1`).
- **Scope:** a client-side daemon beside one application: auto-auth (it
  proves machine identity once and keeps a token), lease/token renewal,
  response caching/proxying, Consul-Template rendering of secrets to files,
  and process-supervisor mode (renders to the child's environment and
  restarts/supervises it). Config is HCL stanzas (`auto_auth`, `template`,
  `cache`, `vault`).
- **Status:** active as part of Vault. Principal developer: HashiCorp.

## Ideas worth taking

- **Separate the prover from the dumb app.** consider (P04/P05, dependent on
  Fred's agent-vs-store question). The agent's whole shape — authenticate
  by platform signal, hold/renew the credential, materialise it for apps
  that know nothing — is the closest server-vault piece to tam-ring's shape
  (survey agrees). Flagged consider, not adopt, because whether tam-ring
  fetches from external vaults at all is Fred's open question 1.
- **One-shot materialisation beats export-into-shell.** consider (P04).
  Supervisor mode hands secrets to the child environment; template mode
  writes files. tam-ring's `exec <set> -- cmd` / print-token contracts are
  the same instinct in one-shot form; Vault Agent confirms the pattern at
  production scale.
- **Config reload without restart, pid file, signal handling.** consider
  (P06). `AgentCommand.reloadConfig`/`reloadLogLevel`/`reloadCerts`,
  `storePidFile`/`removePidFile`, `notifySystemd` are the unglamorous
  daemon hygiene tam-ring needs only if Fred chooses a resident shape; the
  one-shot model (oama) needs none of it. Recorded as conditional.
- **Template rendering to files (with a post-render command).** consider
  (P04). `command/agent/template/template.go` renders Consul-Template markup
  to disk and can run a command after rendering. tam-ring analogue: a
  documented `tam-ring render`-style file delivery for apps that cannot
  take environment variables — file delivery is also the survey's mitigation
  for env visibility. Format/syntax choice stays Fred's.

## Things to avoid

- **A resident daemon by default.** Caching proxy, metrics/quit HTTP
  handlers (`handleMetrics`, `handleQuit`), systemd notify — all exist to
  serve a long-lived process. tam-ring's one-shot-plus-lock model avoids
  this supervision surface entirely (pizauth.md makes the same cut).
- **HCL configuration.** tam-ring config is INI-style per P01; importing an
  HCL parser for a desktop holder is weight without a reader.
- **Auto-auth methods as a menu to copy.** AppRole, Kubernetes, cloud IAM
  logins are datacenter attestation schemes. The one transferable method is
  "prove something the platform already knows" — which for tam-ring is
  Fred's unlock-model question, not a method to import.
- **BUSL-1.1 code reuse.** Learn the separation; do not copy source into a
  distribution core.

## Where to look

- `command/agent.go` (v1.19.0): `AgentCommand.Run`, config loading/reload,
  pid file, systemd notify, metrics/quit handlers.
- `command/agent/config/config.go`: `auto_auth`/`template`/`cache` stanzas.
- `command/agent/template/template.go`: rendering secrets to files.
- Vault docs, Agent and Proxy section: auto-auth methods, caching/proxy,
  process-supervisor mode (docs checked via search results; file layout for
  auth/cache subpackages at v1.19.0 not fully verified — see unresolved).
