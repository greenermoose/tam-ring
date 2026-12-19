# Ideas from Leapp

Checked against the source: Leapp, master commit 663d619
(2025-09-02), read 2026-12-19. Release staleness in the CSV (0.26.1
in 2024) is not contradicted by anything I read; the tree has later
commits, so treat "release-stale, company status uncertain" as the
CSV states it.

## What it is

- **Project:** Leapp, by Noovolari
  (<https://github.com/Noovolari/leapp>).
- **Language and license:** TypeScript (Electron desktop app plus a
  CLI), MPL-2.0 (verified in `LICENSE`).
- **Scope:** a desktop GUI (with CLI) for multi-account cloud
  sessions: one-click generation and automatic rotation of
  short-lived credentials across many access strategies (AWS SSO
  provisioning, direct credentials, Azure, plugins), OS-vault
  encrypted local storage, and multi-console browser extensions.

## Ideas worth taking

- **A visible session list with one-click generation.**
  consider (P06). Leapp's core screen is the list of sessions and
  their state; generating credentials is an action on a named
  session, not a config edit. tam-ring's account list and expiry
  view (P06) borrow the visibility, not the GUI.
- **Automatic rotation of short-lived credentials, stated as a
  promise.** consider (P04). "Automatic short-lived credentials
  rotation" (README) is the same contract as refresh-on-use, phrased
  as the user-facing guarantee tam-ring should also make — and bound
  (lead time, visible re-auth when refresh dies).
- **Sessions provisioned from AWS SSO rather than hand-made.**
  consider (P04). Same lesson as aws-sso-util's `populate`: discover
  what the IdP grants, present it, let the user pick. (PLUGIN SDK
  under `packages/core/src/plugin-sdk/` is the extensibility shape;
  if tam-ring ever plugins, named interfaces like these are the bar.)

## Things to avoid

- **Electron.** A Chromium runtime to hold credentials is the exact
  weight Tamlinux's old-hardware floor rejects (research lesson 7).
  The tam-dock/tam-last surfaces, if any, are native and small.
- **OS-vault storage described as "encrypted" without a custody
  story the user can inspect.** Leapp stores in the OS System Vault;
  tam-ring's store choice is Fred's open question, and whatever
  answers it must be nameable in one line.
- **A plugin ecosystem as a substitute for a small core.** Leapp's
  strategies-plus-plugins breadth is why it is hard to audit what a
  given session actually does. tam-ring's P01-P09 scope stays narrow.
- **Uncertain maintenance.** Do not build on, wrap, or copy code from
  a tree whose company status the CSV already flags; ideas only.

## Where to look

- `packages/core/src/services/session/aws/aws-session-service.ts`:
  session provisioning and credential generation.
- `packages/core/src/plugin-sdk/`, `packages/cli/src/commands/session/`:
  plugin interfaces and the CLI's session verbs.
- `README.md` feature list; linked docs on the system vault and
  credential generation/rotation.
