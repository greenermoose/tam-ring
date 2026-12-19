# Ideas from passage

Checked against the source: passage master, commit 4e4c5ae
(2024-08-30), read 2026-12-19. No release version in the tree;
the commit is the version examined.

## What it is

- **Project:** passage, by Filippo Valsorda
  (<https://github.com/FiloSottile/passage>), a fork of pass.
- **Language and licence (resolved from primary source):** Bash,
  GPL-2.0-or-later. There is no top-level LICENSE file; `COPYING`
  is pass's text ("either version 2 ... or any later version") and
  `src/password-store.sh` carries the GPLv2+ header. That resolves
  the CSV's NOASSERTION flag: GitHub shows "Other" only because the
  licence file is named COPYING.
- **Scope:** pass with age instead of GnuPG. Store at
  `~/.passage/store`, identities at `~/.passage/identities`, nearest
  `.age-recipients` per folder.

## Ideas worth taking

- **Nearest `.age-recipients` walking up the tree.** consider.
  `find_recipient` in `src/password-store.sh` (around line 71) climbs
  from the secret's directory to the store root looking for
  `.age-recipients`; if none is found the identities file is used.
  Folder-scoped sharing with a per-user fallback, in four lines of
  shell. Format/backend choice is Fred's open question (P02 decided
  gpg because age has no agent and cannot decrypt unattended without
  an unprotected identity file), so this stays consider, as an
  interop/sharing pattern rather than a backend proposal.
- **Password-protected identity file as the unlock.** consider
  (P08/P09). The README's documented setup encrypts the age identity
  with `age -p` and derives `.age-recipients` from its public half
  (`age-keygen -y`). One password unlocks the store through the
  existing age/passphrase prompt path, no agent needed. This is the
  honest counterpoint to P02's age refusal and worth Fred seeing.
- **Hardware plugin recipients (age-plugin-yubikey).** consider
  (P08). Recipients can be PIV-backed keys from a plugin binary, with
  plain age keys alongside as recovery. Plugin recipients keep the
  file format unchanged; tam-ring picks up keys through gpg-agent
  instead, so this is a model, not a mechanism to copy.
- **`PASSAGE` environment switch for extensions.** consider (P06).
  Extensions compatible with both stores branch on one variable
  instead of sniffing paths. Cheap interop hygiene.

## Things to avoid

- **Plaintext identities file as the documented simple setup.**
  `age-keygen >> ~/.passage/identities` + `age -i` means anyone who
  reads the disk reads the store. Fine when the store is synced to a
  less-trusted place than local disk (the README's own framing),
  wrong as a default on a personal machine.
- **`init` unavailable; move/copy always re-encrypts** (README).
  Acceptable for a fork, but re-encryption is where recipient bugs
  bite; tam-ring should not inherit the gap silently.
- **Fork drift from pass.** passage is a patched copy of
  `password-store.sh`; fixes must be ported by hand. tam-ring interop
  should be by file format, not by vendoring a shell fork.

## Where to look

- `src/password-store.sh`: `PREFIX`/`IDENTITIES_FILE` (lines 12-13),
  the `.age-recipients` climb (line 71ff), encryption calls.
- `README`: setups (plain, password-protected, YubiKey), fzf
  integration, pass migration script.
- `COPYING`: the licence resolution above.
