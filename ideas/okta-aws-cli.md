# Ideas from okta-aws-cli

Checked against the source: okta-aws-cli, master commit bc85496
(2026-02-27), read 2026-12-19.

## What it is

- **Project:** okta-aws-cli, by Okta
  (<https://github.com/okta/okta-aws-cli>).
- **Language and license:** Go, Apache-2.0 (verified in
  `LICENSE.md`).
- **Scope:** the vendor-blessed Okta-to-AWS getter: three ways to
  obtain temporary IAM credentials — `web` (human device
  authorization), `m2m` (headless, private key), `direct` (OOB MFA /
  Direct Authentication) — emitted as environment statements, AWS
  credentials-file entries, or process-credentials JSON, driven by
  `~/.okta/okta.yaml` profiles.

## Ideas worth taking

- **Three output formats, chosen by flag, one fetch.**
  adopt (P04). `internal/output/` plus `internal/aws/aws.go`
  (`Credentials` with `Version`/`Expiration` JSON) render the same
  result as env export, credentials file, or `credential_process`
  JSON. tam-ring's delivery contracts (P04) should be decided the
  same way: format is presentation, fetch happens once.
- **`web`/`m2m`/`direct` split by who is present.** consider (P04,
  P08). The command taxonomy forces the question "is a human here,
  and with what factor?" — the same axis as tam-ring's graphical vs
  console agents (P07, P08). Headless (`m2m`) is walled off with an
  explicit warning to use real secrets management for the key.
- **Friendly IdP/role labels in config.** adopt (P01). README's
  "Friendly IdP and Role menu labels" lets config name what the
  picker shows users, separating display names from ARNs/IDs —
  tam-ring account names are display names too.
- **`list-profiles` and a `debug` config dump.** adopt (P06).
  `okta-aws-cli list-profiles` names the profiles in
  `~/.okta/okta.yaml`; `debug` validates it. Cheap, and exactly the
  `info`/`printenv` territory tam-ring already plans.
- **Backoff as a named module.** consider (P06).
  `internal/backoff/` isolates retry pacing for IdP calls; if
  tam-ring ever retries, it does so in one place with the
  transient/permanent split (pizauth), not inline everywhere.

## Things to avoid

- **Env-var output as the headline example.** The README's first
  usage block is `export AWS_SECRET_ACCESS_KEY=...` copy-paste into
  a shell — the same exposure aws-vault has. tam-ring prefers
  caller-captured stdout or `credential_process`.
- **Exporting credentials by printing `setx` commands** (Windows
  block in README): credentials in shell history and scrollback.
- **Okta-only assumptions.** Org domain, federation app ID and
  Direct Authentication are Okta vocabulary; borrow the command
  taxonomy and output formats, not the provider model.

## Where to look

- `internal/aws/aws.go`: the credentials struct and JSON shape.
- `internal/output/`, `internal/config/config.go`: format rendering
  and profile/config handling (incl. the format-implication rules).
- `internal/webssoauth/`, `internal/m2mauth/`,
  `internal/directauth/`: the three flows.
- `README.md`: command table, configuration, comparison section.
