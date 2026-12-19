# Ideas from Azure CLI (`az login`)

Checked against the source: Azure/azure-cli `dev` branch, commit
9e47218 (2026-12-19), read 2026-12-19. Licence resolved: MIT, per
the GitHub repository licence record and the "Licensed under the
MIT License" header in `src/azure-cli-core/azure/cli/core/_profile.py`
the raw `LICENSE.txt` fetch returned 404 in this pass, so the MIT
finding rests on those two primary statements, not a fetched licence body.

## What it is

- **Project:** Azure CLI, by Microsoft
  (<https://github.com/Azure/azure-cli>).
- **Language and license:** Python, MIT.
- **Scope:** `az login` (browser authorization-code flow or device
  code), `az account get-access-token` for scripts, and a shared
  MSAL token cache under `~/.azure/` that the Azure SDKs also read
  through `DefaultAzureCredential`. One login serves both the CLI
  and programs using the SDKs.
- **Status:** active; the default branch is `dev`.

## Ideas worth taking

- **Device-code fallback as a first-class login mode.** adopt (P05).
  `az login` offers `--use-device-code` for headless/SSH use, the
  same fallback oama and pizauth carry. `can_launch_browser` and
  `is_github_codespaces` helpers in
  `src/azure-cli-core/azure/cli/core/util.py` decide when to suggest
  it, which is the part worth copying: detection, not just a flag.
- **One cache, shared with SDKs, named plainly.** consider (P02,
  P04). The CLI and `DefaultAzureCredential` read the same MSAL
  cache, so "log in once" works across tools. tam-ring's matching
  question — does tam-ring own the cache, or write into a cache
  others own? — is Fred's open question on bus/formats, so this is
  `consider`. What is adoptable now is the honesty: the cache path
  and sharing are documented behaviour, not an accident.
- **`get-access-token` with audience and expiry reporting.** adopt
  (P04). `az account get-access-token` prints a token for a named
  resource with `--resource`, and can report expiry. That is the
  expiring-credentials JSON shape (audience, expiry, token) that
  P04's stdout contract needs, from a vendor that had to make it
  scriptable.
- **Account/tenant/subscription as visible state.** consider (P01,
  P04). `_profile.py` keeps the active subscription, its tenant,
  and the home tenant as inspectable fields, and `az account show`
  prints them. Which account, which tenant, which audience —
  shown without visiting the portal — is the visibility instinct
  the research file asks for; the subscription model itself is
  Azure-specific and stays behind `consider`.
- **Separate the profile file from the token cache.** adopt (P01).
  `azureProfile.json` holds account/subscription metadata while
  MSAL holds tokens. Metadata the user can inspect and edit is not
  mixed into the secret store (the research file's
  metadata/secret separation lesson, in production form).

## Things to avoid

- **A Python monorepo of 100+ command modules.** The auth ideas
  above live in `azure-cli-core`; the surrounding tree is a cloud
  CLI, not a credential tool. tam-ring takes the contracts, not
  the weight.
- **ADFS and legacy-cloud special cases sprawling into the core.**
  `_detect_adfs_authority` and per-cloud endpoint variation are
  vendor history. tam-ring's presets (P04) should stay a short
  table, not a compatibility layer.
- **Silent cloud/tenant switching.** Active-cloud state is global
  mutable state; a tool that changes it changes every later
  invocation. tam-ring resolves per call instead (P01).

## Where to look

- `src/azure-cli-core/azure/cli/core/_profile.py`: account,
  tenant, subscription model; cache file names.
- `src/azure-cli-core/azure/cli/core/auth/`: MSAL credential
  adaptor shared with the SDKs.
- `src/azure-cli/azure/cli/command_modules/profile/custom.py`:
  `login` and `get_access_token` implementations.
- Microsoft Learn reference pages for `az login` and
  `az account get-access-token`: the documented flags.
