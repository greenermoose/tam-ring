# Ideas from Infisical

Checked against the source: Infisical platform v0.167.29 `LICENSE` + README,
and — because the CLI now lives in its own repo — Infisical/cli v0.46.3
(`packages/cmd/run.go`, `LICENSE`), read 2026-12-19. The CSV row points at the
monorepo; the split is recorded here rather than silently followed.

## What it is

- **Project:** Infisical, by Infisical Inc.: open-core secrets platform
  (projects/environments/folders, dynamic secrets, PKI, syncs, machine
  identities), <https://github.com/Infisical/infisical>; CLI at
  <https://github.com/Infisical/cli>.
- **Language and license:** TypeScript platform; Go CLI. **Licence split
  verified in both `LICENSE` files:** content under any `ee/` directory is
  under `ee/LICENSE` (proprietary); everything else is MIT ("MIT Expat").
  CSV flag resolved exactly as stated.
- **Scope:** a self-hostable web platform plus a CLI whose headline verb is
  `infisical run -- <cmd>`: fetch secrets for project/environment/path, inject
  as environment variables into one child process. Syncs push secrets to
  GitHub/AWS/etc. (README).
- **Status:** active (platform v0.167.29, CLI v0.46.3). Principal developer:
  Infisical Inc.

## Ideas worth taking

- **`run` injection done carefully.** adopt (P04 contract shape, local form).
  `cli/packages/cmd/run.go` (v0.46.3): `runRun` → `fetchAndFormatSecretsForShell`
  → `executeSingleCommandWithEnvs`/`executeMultipleCommandWithEnvs`
  (`exec.Command` with env built in-code, never exported into the parent
  shell). This is the exec-with-environment contract done right, and it is
  tam-ring's P04 shape without any server.
- **Reserved-env filtering and local-env precedence, made explicit.**
  consider (P04). `filterReservedEnvVars`, `formatSecretsForShell(...,
  preferLocalEnv)`, and the `secretOverriding` flag decide, in the open,
  what happens when the parent environment and the vault disagree — the
  collision every injector must answer. tam-ring should name its rule the
  same way (flag + doc), not inherit shell accidents.
- **Watch mode by ETag, restart-the-child.** consider (P06). `executeCommandWithWatchMode`:
  poll, compare `ETag`, log "[HOT RELOAD] Environment changes detected",
  restart the child. For tam-ring the resident watcher is probably wrong
  (one-shot model), but ETag-as-change-signal is a cheap, honest way to say
  "your secrets changed" without diffing secret values.
- **JSON/`--output` shaped fetching behind the injection.** consider (P04).
  `fetchSecrets`/`GetMultiPathSecretsParameters` separate *fetching* (a
  named set: project/environment/path) from *delivery* (env/file/print).
  tam-ring presets/sets should keep that seam: references in committable
  config, values only at the last moment.

## Things to avoid

- **The platform.** Dashboard, RBAC, SSO, syncs, dynamic-secret engines:
  a web service to run and secure, not a desktop component. tam-ring may
  *talk to* such a service only if Fred chooses that backend (open question).
- **Secrets in the child environment as the only delivery.** Env vars are
  visible to same-user processes (survey). Infisical also offers file
  delivery paths; tam-ring should keep env injection a named choice with
  its warning, alongside print/file forms.
- **Watch-mode daemon creep.** A polling loop that restarts children is a
  supervisor; tam-ring's lockfile one-shot model deliberately omits it.
- **`ee/` gravity.** Any feature that lives only under `ee/` is proprietary
  whatever the badge says; check the directory, not the README hero.

## Where to look

- `cli/packages/cmd/run.go` (Infisical/cli v0.46.3): `runRun`,
  `fetchAndFormatSecretsForShell`, `executeSingleCommandWithEnvs`,
  `executeCommandWithWatchMode`, `filterReservedEnvVars`.
- `LICENSE` in both repos: the `ee/` vs MIT split, verbatim.
- Platform README (Infisical/infisical): feature map (syncs, dynamic
  secrets, PKI) to treat as comparator, not scope.
