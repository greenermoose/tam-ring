# Ideas from Doppler CLI

Checked against the source: Doppler CLI 3.77.1 tag (`pkg/cmd/run.go`,
`pkg/controllers/secrets.go`) and `LICENSE` at HEAD, read 2026-12-19.

## What it is

- **Project:** Doppler CLI, by Doppler, <https://github.com/DopplerHQ/cli>:
  the official client for Doppler's hosted secrets service.
- **Language and license:** Go. **Apache-2.0 verified in `LICENSE`** at HEAD
  for the CLI; the hosted service behind it is proprietary SaaS (CSV split
  confirmed by structure: the repo is a client only). On-prem is enterprise.
- **Scope:** manage projects/configs/secrets remotely, and above all
  `doppler run -- <cmd>`: fetch a config's secrets and inject them into a
  child process. Also: file mounting, encrypted offline fallback cache,
  watch/dynamic-secret TTL refresh, secret syncs to other platforms (README).
- **Status:** active (3.77.1 latest release at check time). Principal
  developer: Doppler.

## Ideas worth taking

- **File mounting as a first-class delivery.** adopt (P04 delivery options,
  local form). `pkg/controllers/secrets.go`: `MountSecrets(secrets, mountPath,
  maxReads)`, `PrepareSecrets(...)` with `MountOptions` (format, path,
  max-reads), `RenderSecretsTemplate` for templated files. Apps that must
  not receive env vars get a file with a read budget instead — the survey's
  preferred mitigation, implemented. tam-ring's file delivery should have
  the same named options (path, format, lifetime).
- **Scoped service tokens: one project's one config.** consider (P04/P08).
  Doppler scopes tokens to a project+config, so a leaked CI token reads one
  named set, not the vault. tam-ring analogue: any long-lived token tam-ring
  itself mints (console-agent pairing, P08) should be set-scoped and
  expirable — dependent on Fred's agent questions, hence consider.
- **Offline fallback that is encrypted, passphrased, and loud.** consider
  (P06). `pkg/cmd/run.go` fallback flags (`--fallback`, `--fallback-only`/
  `--offline`, `--fallback-readonly`, `--no-exit-on-write-failure`) plus
  `controllers.FetchSecrets(..., fallbackOpts...)` and `readFallbackFile`:
  when the network is gone, the CLI serves a local encrypted cache and says
  so. tam-ring's honest version: a locked store *is* the offline path;
  if a cache ever exists it must be encrypted, staleness-labelled, and
  deletable (`doppler run`'s fallback-cleanup command is the pattern).
- **Dangerous-name validation before injection.** adopt (P04). `CheckForDangerousSecretNames`
  and `ValidateSecrets(... exitOnMissingIncludedSecrets ...)` refuse names
  that would break/poison a shell environment. Cheap, local, no downside:
  tam-ring should validate injected names the same way.

## Things to avoid

- **The SaaS.** Hosted SecretOps, syncs to GitHub/AWS/etc., audit dashboards:
  sending a desktop user's secrets to a vendor cloud is the opposite of
  tam-ring's local-first default (sync is Fred's open question — even then,
  user-chosen/self-hosted before vendor).
- **Shell-script installers and binary trust.** `curl ... install.sh | sh`
  (README) and standalone binaries are fine for CI, but Tamlinux installs
  from pinned sources with `make install`; keep it that way.
- **Fallback as silent staleness.** Doppler at least flags it; copy the
  flags, not any quiet path. A tam-ring that serves stale secrets without
  saying so has broken its core contract.
- **Dynamic-secret TTL machinery by default.** Refreshing short-lived
  secrets mid-run is a server feature; tam-ring refreshes at call time (P04).

## Where to look

- `pkg/cmd/run.go` (3.77.1): fallback flags, `initFallbackDir`,
  `getPassphrase`, the `run` command wiring.
- `pkg/controllers/secrets.go`: `MountSecrets`, `PrepareSecrets`,
  `FetchSecrets`, `CheckForDangerousSecretNames`, `RenderSecretsTemplate`.
- `LICENSE`: Apache-2.0 (CLI only). `README.md`: install routes + `run` docs.
