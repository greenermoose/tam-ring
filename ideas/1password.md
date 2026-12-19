# Ideas from 1Password

No public source to check against: 1Password is proprietary with no public
repo, so this file is at the vendor-docs ceiling. Checked against vendor
support pages found 2026-12-19 (support.1password.com: Secret Key and
Emergency Kit pages, CLI secrets-provisioning page, passkey page). No
source files, licence text, or client code were available to read.

## What it is

- **Project:** 1Password, by AgileBits Inc. Cloud-synced vaults; Linux
  desktop app, `op` CLI, browser/mobile clients, SSH agent, developer
  secrets tooling.
- **Language and license:** not publicly disclosed; proprietary. CSV's
  "Proprietary" stands; there is no LICENSE file to resolve further.
- **Security model, honestly (vendor-stated):** two factors to derive the
  account key — your account password plus a machine-generated 128-bit
  Secret Key printed in the Emergency Kit. The Secret Key is not a second
  password to guess but entropy the server also knows per account, which
  throttles offline guessing of a leaked encrypted vault. That is a real
  design, and it is also why "just sync the vault file" cannot reproduce
  1Password: joining a new device needs the Secret Key out of band.

## Ideas worth taking

- **High-entropy account secret beside the password.** consider (P02/P06).
  A tam-ring "recovery/setup code" with real entropy (not a second chosen
  password) blunts offline attack on a stolen token store. Depends on
  Fred's format/sync decisions — consider, not adopt.
- **`op read`/`op run`/`op inject`: reference, then inject at use.**
  consider (P04/P06). Secrets are named (`op://vault/item/field`),
  fetched into one child process's environment, or templated into a
  config file. This is the cleanest mainstream statement of tam-ring's
  `exec <set> -- cmd` shape; env visibility to same-user processes stays
  the honest caveat.
- **Scoped service accounts instead of the master password in scripts.**
  consider (P06). Vendor guidance steers automation to service-account
  tokens with vault scoping. tam-ring analogue: a named, revocable,
  read-only subset — worth Fred's view before any adoption.
- **SSH agent + git commit signing from the vault.** consider (P09).
  Holding SSH keys in the credential store and signing through an agent
  is the user-visible win; the protocol work is ssh-agent's, not ours.
- **Passkey unlock noted as unavailable on Linux.** reject as a model.
  Vendor docs say passkey-unlocked accounts aren't compatible with Linux
  "at this time" — a reminder that unlock mechanisms must degrade to a
  password/pinentry path everywhere tam-ring runs (VT/SSH, P08).

## Things to avoid

- **Closed clients as a trust root.** No audit, no fork, no local trial
  without an account; tam-ring's answer must be inspectable source.
- **Vendor cloud as the only sync.** Account recovery, sharing, and
  travel mode are server products; none is a toggle tam-ring can copy.
- **Secret Key by post/PDF.** The Emergency Kit is good entropy hygiene
  and terrible workflow; tam-ring setup codes should be one-time,
  shown in the terminal, with shown-once semantics.

## Where to look

- support.1password.com: "find your Secret Key", Emergency Kit pages.
- support.1password.com CLI provisioning: `op run/read/inject`, service
  accounts for remote environments.
- support.1password.com/passkeys: Linux limitation, stated plainly.
- There is deliberately no source list here: nothing public to read.
