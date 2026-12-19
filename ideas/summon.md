# Ideas from summon

Checked against the source: cyberark/summon master, commit b3c4ead,
`README.md` (the site docs are unmaintained; README is authoritative),
read 2026-12-19.

## What it is

- **Project:** summon, by CyberArk (<https://github.com/cyberark/summon>).
- **Language and license:** Go. **MIT** (LICENSE verified:
  "Copyright (c) 2020 CyberArk Software Ltd") — this corrects the
  CSV's "Apache-2.0 (unverified)"; the licence conflict is resolved
  in favour of MIT by the LICENSE file itself.
- **Scope:** a provider-agnostic injector. A `secrets.yml` maps env
  var names to `!var <id>` references (with `:default=`, `:file`
  modifiers). Summon asks a *provider executable* for each id,
  exports the values to a child process (or writes files, or streams
  them), then exits. It ships a built-in Conjur provider as fallback
  when the provider directory is empty; with exactly one provider
  binary present it is auto-selected, with two or more it errors and
  demands `--provider`.

## Ideas worth taking

- **The provider contract is `id in, value on stdout`.** consider
  (P05/P06). Any language can be a provider; summon's core knows
  nothing about Conjur, Vault or envchain. For tam-ring this cuts
  both ways: tam-ring could *be* a summon provider (one small
  adapter), and its own fetch surface could follow the same rule —
  a dead-simple interface other tools can wrap without a library.
- **Auto-selection refuses ambiguity.** consider (P01/P06). One
  provider binary: use it. Zero: built-in fallback. Two+: exit with
  an error naming the choice required. This is P01's
  refuse-the-ambiguous-config instinct applied to executable
  discovery, and it avoids the silent wrong-backend failure mode
  that plagues keyring libraries (research-file libraries section).
- **File delivery as a first-class alternative to env.** consider
  (P06). `!var:file` "writes temp file and passes path" instead of
  exporting the value, and stream mode pushes secrets to the
  child's stdin/files rather than its environment. File delivery
  mitigates (does not eliminate) the same-user readability of env
  vars; a tam-ring exec/provider surface should offer both and say
  so plainly.
- **Committable references, secrets only at run time.** consider
  (P01). `secrets.yml` in git contains ids like
  `!var production/db/password`, never values. This is the
  `tam-ring://` reference idea from the research file, proven in
  production for years: config names *where* a secret lives; the
  store is consulted at the moment of use, under tam-ring's lock
  and error classes (P02/P04).

## Things to avoid

- **YAML + Go tags as the reference syntax.** reject the format.
  summon's `!var:default='x':file` chain is clever and unreadable,
  parsed by a custom YAML tag layer. tam-ring config is INI parsed
  strictly (P01); if tam-ring grows references they should be plain
  values in that schema (e.g. a named account/set), not a tag DSL.
- **The built-in cloud provider inside the injector.** reject.
  summon now bundles a Conjur provider with five auth methods
  (API key, JWT, AWS IAM, Azure, GCP, cert) — the injector grew a
  vault. tam-ring must keep its core small (research-file lesson 7)
  and treat external vaults as optional providers behind the same
  contract, never compiled-in surface.
- **Unmaintained docs site as contract.** The README itself says
  cyberark.github.io/summon "is no longer maintained". When the
  contract is the product, the contract's documentation *is* the
  maintenance obligation; tam-ring's man pages (P06.2) carry that
  weight instead.

## Where to look

- `README.md`: `secrets.yml`, `!var` modifiers, provider discovery
  rules, the built-in Conjur provider's auth table.
- `command/command.go` and `resolver/`: reference resolution and
  provider invocation (stdout value vs stream mode).
- `provider/` directory: what a minimal provider executable looks
  like.
