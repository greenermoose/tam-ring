# Ideas from Bitwarden Secrets Manager

Checked against the source: bitwarden/server commit 416c90a
(2026-12-18), read 2026-12-19. Licence split resolved from the
repo's own `LICENSE.txt`/`LICENSE_FAQ.md` (see below) — the CSV's
"AGPL core; some parts Bitwarden License" is confirmed and sharpened.

## What it is

- **Project:** Bitwarden Secrets Manager, by Bitwarden, Inc.
- **Language and license:** C# server (`.NET`), TypeScript clients.
  Server core is AGPL-3.0; the Secrets Manager implementation lives
  under `bitwarden_license/src/Commercial.Core/SecretsManager/` and
  is under the source-available Bitwarden License v1.0, which
  requires a paid subscription for production use. So the CSV's
  "open-core elements" understates it: Secrets Manager itself is
  not the AGPL part. `LICENSE.txt`: default AGPL, and "Bitwarden
  Licensed code is found only in the /bitwarden_license directory."
- **Scope:** developer secrets (separate from the password vault),
  organised as Projects holding versioned Secrets, with people and
  machine accounts ("service accounts") granted access via access
  policies. Machines authenticate with an access token
  (client id + client secret → token); the CLI (`bws`) and SDKs
  fetch/inject in CI. SaaS or self-hosted (Docker).

## Ideas worth taking

- **Machine accounts separate from people.** consider (P05). A
  service account + access token (`CreateAccessTokenCommand.cs` in
  Commercial.Core) is the credential a script holds — revocable,
  per-project, never a person's login. This is the pattern to ask
  for if tam-ring fetches from an external vault, and a good model
  for any tam-ring "app credential" preset.
- **Secret versions, not overwrites.** consider (P06). Every Secret
  has versions (`SecretVersion.cs`, controllers under
  `src/Api/SecretsManager/`); rotation keeps history and rollback.
  tam-ring's store could keep the same discipline cheaply: a rotated
  refresh token replaces, but a backup/dump records what changed.
- **Access policies as data.** consider (P01). Grants are explicit
  rows (who/what ↔ which project, read/write), editable after the
  fact. tam-ring's INI is the local version of that: named accounts,
  named backends, nothing implicit.
- **End-to-end encryption with the server as a dumb store.**
  consider (P02). Bitwarden encrypts client-side; the server holds
  ciphertext. If tam-ring ever syncs (Fred's open question), this is
  the honest shape: sync carries ciphertext, keys never leave the
  machine. Stated as `consider`, not a sync decision.

## Things to avoid

- **Running the server.** A .NET multi-service server (identity,
  billing, notifications, SQL) is far outside P01–P09 and old
  laptops. Nothing to bundle; at most a backend tam-ring could read.
- **The Bitwarden License parts.** Secrets Manager production use
  needs a subscription; its code cannot be copied into Tamlinux.
  Only the AGPL core is open, and even that is the wrong weight.
- **Storing the client secret hashed with bare SHA-256** as a
  pattern to copy: `CreateAccessTokenCommand.GetHash` is a single
  unsalted SHA-256 of a 30-char secret. Fine to read about, not a
  model for tam-ring (which stores no such secrets at all).
- **Conflating the password vault and developer secrets.** Bitwarden
  keeps them as separate products with separate keys; tam-ring
  should likewise not grow an all-purpose vault by accident.

## Where to look

- `LICENSE.txt`, `LICENSE_FAQ.md`: the AGPL vs Bitwarden License split.
- `bitwarden_license/src/Commercial.Core/SecretsManager/Commands/AccessTokens/CreateAccessTokenCommand.cs`
  and `.../Commands/ServiceAccounts/`: machine-account lifecycle.
- `src/Api/SecretsManager/Controllers/`: projects, secrets, versions,
  access policies surface.
- `src/Infrastructure.EntityFramework/SecretsManager/Models/`:
  `ServiceAccount`, `Secret`, `SecretVersion`, `AccessPolicy`.
