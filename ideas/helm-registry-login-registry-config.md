# Ideas from Helm registry login

Checked against the source: helm/helm main, commit c2ea120,
`pkg/cmd/registry_login.go` (Helm v4 line), plus the Helm registries
documentation, read 2026-12-19.

## What it is

- **Project:** Helm (`helm registry login`/`logout`), CNCF Helm
  project (<https://github.com/helm/helm>).
- **Language and license:** Go. Apache-2.0 (LICENSE verified),
  confirming the CSV licence.
- **Scope:** OCI registry authentication for Helm charts. `helm
  registry login <host>` collects a username/password (prompt, `-u/
  -p`, or `--password-stdin`) and writes a Docker-style
  `registry/config.json` (path overridable via
  `HELM_REGISTRY_CONFIG`); the file can also carry credential-helper
  references, and Helm can reuse Docker's config through ORAS. It is
  plumbing, not a store: the JSON file is the record.

## Ideas worth taking

- **Password from stdin is the documented path; argv is warned
  against.** consider (P02/P06). `getUsernamePassword` prefers
  `--password-stdin`, and the `-p` path prints
  `using --password via the CLI is insecure. Use --password-stdin`
  (log/slog Warn) at the moment of use. tam-ring's rule (secrets on
  stdin, never argv; oama/pizauth notes) should be enforced the same
  way: accept the convenient form only with a loud warning, or
  refuse it.
- **The config path is an environment override, named once.**
  consider (P01). `HELM_REGISTRY_CONFIG` overrides the default
  `~/.config/helm/registry/config.json` location, so an external
  store (or tam-ring) can be pointed at without moving files. tam-ring
  already has `-c/--config` (P01); the lesson is that *state* paths
  consumers write to should likewise be overridable by one named
  mechanism, not scattered constants.
- **Reuse Docker's config and helpers instead of a new format.**
  consider (P05). Helm registry auth goes through ORAS like Docker:
  the same `config.json`, the same `docker-credential-*` helpers.
  If tam-ring speaks that protocol (ideas/docker-credential-pass.md),
  Helm works with no Helm-specific code in tam-ring. Interop by
  protocol, not by partnerships.
- **Silent terminal echo-off prompts.** consider (P08/P09). The
  adapted ORAS `readLine(silent=true)` disables echo via termios
  and restores it with a defer. tam-ring's console prompt (P08) and
  askpass (P09) do the same with `tam_tty`; the restore-on-every-exit
  discipline (including error paths) is the part to keep.

## Things to avoid

- **Plaintext `config.json` as the record.** reject as a tam-ring
  store. `helm registry login` writes base64 credentials into a
  config file for the same historical reason as Docker; on Tamlinux
  that file must reference a helper (tam-ring) instead of holding
  the secret. Helm's format is a consumer interface to honour, not
  a storage design to copy.
- **Credential collection inside every client.** Helm prompts,
  Docker prompts, podman prompts — each tool re-implements login.
  tam-ring's value is the opposite: one prompt path (P07–P09
  agents) behind many clients. Do not grow a `--password` flag per
  tam-ring subcommand.
- **Cert-file and insecure flags on the login command.** `--cert-
  file`/`--key-file`/`--ca-file`/`--insecure`/`--plain-http` belong
  to registry transport policy, not credential storage. tam-ring
  should not absorb per-registry TLS weakening options into its
  account config; P01's strict schema would (rightly) refuse them.

## Where to look

- `pkg/cmd/registry_login.go`: `newRegistryLoginCmd`,
  `getUsernamePassword`, `readLine`.
- `pkg/action` registry login: where the config file is written.
- Helm docs, "Registries" / advanced topics: `HELM_REGISTRY_CONFIG`,
  Docker-config reuse via ORAS.
