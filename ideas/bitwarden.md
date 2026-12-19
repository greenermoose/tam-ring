# Ideas from Bitwarden (clients and CLI)

Checked against the source: bitwarden/clients main, commit
f16227fe3714f06768fb207ef7f40ba87412cb35 (2026-12-19), read 2026-12-19.
CLI README and `apps/cli/src/tools/export.command.ts` read directly;
full crypto audit is out of scope and not claimed.

## What it is

- **Project:** Bitwarden clients (web, browser, desktop, CLI `bw`), by
  Bitwarden Inc. (<https://github.com/bitwarden/clients>).
- **Language and license:** TypeScript/Node.js (Angular/Electron). Licence
  resolved from `LICENSE.txt`: dual — GPL-3.0 by default, Bitwarden License
  v1.0 only under `bitwarden_license/`; headers decide per file. CSV's
  "GPL-3.0 / bitwarden_license under Bitwarden License v1.0" is correct.
  Do not copy code without checking which side of that line a file sits on.
- **Scope:** end-to-end-encrypted cloud vault, self-hostable server
  (separate repo), `bw` CLI with `login/unlock/list/get/sync/export/serve`.
- **Security model, honestly:** account password derives the vault key;
  the server stores ciphertext. A synced, unlocked session is only as
  strong as that session's device; `BW_SESSION` in the environment is a
  bearer secret — harmless to print in scripts, fatal to leak.

## Ideas worth taking

- **`bw serve` REST API over the unlocked vault.** consider (P04/P05).
  A local API lets tools fetch secrets without re-unlocking or scraping
  CLI output. tam-ring's equivalent is its own one-shot verbs; a daemon
  API stays consider because tam-ring has no daemon (P01-P04 model).
- **Session-token unlock, not password-in-every-call.** adopt (P04).
  `bw unlock` prints/exports a session key; later calls reuse it. tam-ring
  analog: unlock once per invocation context, never store the master
  password in config (P01 validates, P04 uses).
- **Biometric/desktop unlock before password fallback.** consider (P09).
  `apps/cli/README.md`: interactive `bw unlock` tries the desktop app's
  biometric unlock first, falls back to password prompt;
  `--passwordenv/--passwordfile` and `BW_NOINTERACTION=true` skip it.
  tam-ring-pinentry (P09) can mirror that ordering and those skips.
- **Encrypted export is a first-class format.** adopt (P06). In
  `export.command.ts`, passing a password with `--format json` silently
  means `encrypted_json` — tam-ring should instead name it plainly, but
  keeping dump/restore encrypted (pizauth model) is right.
- **Policy can forbid personal-vault export.** consider (P06). The CLI
  checks `DisablePersonalVaultExport` before exporting. Single-user
  tam-ring has no org policy; the transferable idea is a config switch
  that makes export refuse, loudly.
- **Self-documenting CLI (`bw <cmd> --help` everywhere).** adopt (P01).
  Cheap in C with the same discipline.

## Things to avoid

- **The monorepo + Electron + RxJS state machine.** `libs/common` crypto,
  organisation, and state-bridge machinery is enterprise scope;
  tam-ring is one C17 binary plus helpers.
- **Cloud account as the only sync story.** tam-ring stays local-first;
  sync choice is Fred's open question.
- **Session key in environment as the long-term model.** Convenient, but
  every child process of the shell inherits it (`tam-ring exec` scoping
  is the narrower form).
- **Dual-licence boundary.** Copying an idea is fine; copying code risks
  dragging Bitwarden-License files into a GPL tree.

## Where to look

- `LICENSE.txt`, `LICENSE_GPL.txt`, `LICENSE_BITWARDEN.txt`: the split.
- `apps/cli/README.md`: install forms, biometric unlock ordering.
- `apps/cli/src/tools/export.command.ts`: export formats, policy check.
- `apps/cli/src/vault/sync.command.ts`, `apps/browser/src/platform/sync/`:
  sync service shape (browser foreground sync).
- `libs/common/src/key-management/`: account cryptography state.
