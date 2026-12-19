# Ideas from Git Credential Manager

Checked against the source: git-ecosystem/git-credential-manager
`main` branch, commit bfddd82 (2026-12-16), read 2026-12-19.
Licence resolved: MIT. The fetched `LICENSE` file reads "Git
Credential Manager, Copyright © GitHub, Inc. and contributors,
MIT License"; GitHub's API licence detection reports NOASSERTION
for this repo, which the CSV already flagged. The LICENSE body
was read directly, so MIT is the finding and NOASSERTION is the
detector's miss.

## What it is

- **Project:** Git Credential Manager (GCM), by GitHub /
  git-ecosystem (<https://github.com/git-ecosystem/git-credential-manager>).
- **Language and license:** C# (.NET), MIT.
- **Scope:** a cross-platform Git credential helper supporting
  GitHub/GHES, Azure DevOps, GitLab, Bitbucket and generic OAuth
  hosts, with a provider registry, pluggable credential stores
  (Secret Service on Linux, Keychain, Credential Manager, gpg/pass
  files, DPAPI files, plaintext files, cache, none), and Entra
  broker support on some platforms. It replaced two earlier
  generations (Windows-only and Java-based) — institutional
  knowledge this design absorbed the hard way.
- **Status:** active (3.x); Linux support limited to
  .NET-supported distributions.

## Ideas worth taking

- **Provider registry plus store registry, both as named plug-ins.**
  consider (P02, P05). Host providers (GitHub, Azure DevOps, ...)
  and credential stores are separate registries selected by
  config (`credential.helper`, `GCM_CREDENTIAL_STORE`). That is
  the mature end of tam-ring's git story: tam-ring would be one
  store and one provider behind the same seams. Adopting the
  registry shape is a P05 decision, hence `consider`.
- **No default store on Linux, said out loud.** adopt (P02).
  `docs/credstores.md` states GCM ships with no default store
  on Linux and lists plaintext and passthrough/no-op among the
  explicit options. Weak options exist but are named, chosen by
  the user, and documented as weak — the research file's
  "loud, never silent" rule, implemented by a vendor.
- **Headless Secret Service reality documented.** adopt (P02,
  P08). The credstores doc covers SSH/headless use: an
  already-unlocked collection works without a GUI, but something
  must unlock it first, over the right D-Bus session bus. That
  is tam-ring's VT/SSH problem (P08) stated by someone who
  shipped it.
- **Generic OAuth as a provider, not a special case.** consider
  (P04, P05). `docs/generic-oauth.md` treats unknown hosts through
  the same OAuth machinery with user-supplied endpoints. If
  tam-ring's presets (P04) ever grow a generic rung, this is the
  shape: same flow, config-supplied endpoints.
- **Architecture written down before features.** adopt (P06).
  `docs/architecture.md`, `docs/hostprovider.md`,
  `docs/configuration.md` and `docs/environment.md` separate
  provider, store, settings sources (env vs git config) and
  precedence. tam-ring's P01 config precedence deserves the same
  document before the code hardens it.

## Things to avoid

- **The .NET runtime as a Tamlinux dependency.** GCM is the
  heavy end of the weight spectrum the research file flags
  (Electron/.NET/Java). tam-ring is C17; borrow the registries,
  not the runtime.
- **Broker/platform coupling.** Entra broker support (Company
  Portal, broker accounts) is Windows/macOS enterprise reality.
  It explains several design choices that should not leak into
  tam-ring's simpler model.
- **Plaintext store parity.** Listing plaintext beside Secret
  Service in one enum is honest for GCM's audience, but
  tam-ring's store (P02) should not offer a plaintext rung by
  default; see `git-credential-oauth.md` on the same trap.

## Where to look

- `docs/credstores.md`: every store, its selection config, the
  no-default-on-Linux statement, headless Secret Service notes.
- `docs/architecture.md`, `docs/hostprovider.md`: registry seams.
- `docs/configuration.md`, `docs/environment.md`: settings
  sources and precedence.
- `README.md`: platform matrix, host list, version notes.
- `LICENSE`: the MIT text behind the NOASSERTION detector miss.
