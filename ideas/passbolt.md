# Ideas from Passbolt

Checked against the source: passbolt/passbolt_api master, commit
c77ea0a8f6b81590a3e5329045334dba3c024118 (default branch confirmed by
`git ls-remote`; earlier `main` guesses 404'd), read 2026-12-19.
`README.md`, `LICENSE.txt`, and the OpenPGP service file list inspected;
no full crypto audit claimed.

## What it is

- **Project:** Passbolt (Community Edition API), by Passbolt (Luxembourg;
  CSV's "company - partial" resolves to the vendor behind `passbolt.com`).
- **Language and license:** PHP (CakePHP API; PHPStan level 6 / Psalm
  level 4 badges in README) with JavaScript clients elsewhere. Licence
  resolved: `LICENSE.txt` on master is AGPL-3.0. CSV's "AGPL-3.0
  (Community Edition API)" is correct; Pro features live outside this repo.
- **Scope:** team password manager — user-owned OpenPGP keys,
  end-to-end encryption, groups/folders/policies, audit/events,
  self-hosted (Docker/Kubernetes/distro packages) or vendor cloud,
  browser/mobile/CLI/desktop clients.
- **Security model, honestly:** each secret is OpenPGP-encrypted to the
  sharing recipients' keys; the server stores ciphertext and metadata
  (who shares with whom, when). Group membership *is* a secrets
  decision. "Audited multiple times annually" is the vendor's claim in
  its README, not verified here.

## Ideas worth taking

- **Per-recipient encryption for shared secrets.** consider (P02/P06).
  `ResourcesShareService` / OpenPGP traits (`OpenPGPCommonUserOperationsTrait`)
  re-encrypt to each recipient's key — the server never sees plaintext.
  tam-ring is single-user locally; sharing enters only via Fred's
  decision, hence consider.
- **Key validation as a healthcheck.** adopt (P06 spirit).
  `PublicKeyValidationService`, `PublicKeyCanEncryptCheckService`,
  `PublicKeyRevocationCheckService`, and the keyring healthcheck treat
  "is this key usable/safe to encrypt to" as a first-class query.
  tam-ring `doctor`-style checks (P06) should verify its GPG recipient
  the same way before storing.
- **Revocation is a designed state.** consider (P06). Keys carry
  revocation handling (`PublicKeyRevocationCheckService`) rather than
  failing at encrypt-time. tam-ring key rotation/revocation deserves a
  named path before v1 freezes formats.
- **Export as a governed plugin.** consider (P06). `PassboltCe/Export`
  sits beside `ExportPolicies` — export exists, is policy-gated, and is
  off the core path. tam-ring dump (P06) should be similarly explicit.
- **Server stores metadata, clients own secrets.** adopt (P02 honesty).
  Passbolt states the split plainly; tam-ring docs should too (what a
  stolen store reveals: account names, timestamps, nothing else).

## Things to avoid

- **Running/depending on a team server.** Groups, policies, directory
  sync, email digests — a product, several products actually. Out of
  tam-ring's local-first scope.
- **Packaged test GPG keys in-tree.** `config/gpg/unsecure.key` and
  `unsecure_private.key` exist for install convenience; tam-ring must
  never ship a usable default secret.
- **PHP/CakePHP stack and AGPL code reuse.** Ideas transfer; code does not
  land in a C17/GPL tree without licence care.
- **Metadata blindness.** OpenPGP sharing leaks the social graph by
  design; acceptable for teams, worth naming for any tam-ring sharing.

## Where to look

- `LICENSE.txt`: AGPL-3.0. `README.md`: positioning, audits claim, clients.
- `src/Service/OpenPGP/`: generate/validate/revocation/encrypt-check services.
- `src/Utility/OpenPGP/`: backend interface, factory, Gnupg backend.
- `src/Service/Resources/ResourcesShareService.php`: sharing re-encryption.
- `plugins/PassboltCe/Export*`: governed export + policies.
