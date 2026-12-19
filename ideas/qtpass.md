# Ideas from QtPass

Checked against the source: QtPass (Unreleased 2.0 in `CHANGELOG.md`;
no version file in tree), commit d3c3719 (2026-12-14), read 2026-12-19.

## What it is

- **Project:** QtPass, IJHack contributors
  (<https://github.com/IJHack/QtPass>).
- **Language and licence (verified):** C++ (Qt 6), GPL-3.0-or-later
  (`LICENSES/GPL-3.0-or-later.txt`; top-level `LICENSE` is GPLv3 text,
  `LICENSES/` splits the parts). Resolves the CSV's "GPL-3.0-or-later".
- **Scope:** a GUI front-end that owns no vault format: it drives
  `pass`/`gpg`/`git` as child processes (`src/imitatepass.cpp`,
  `src/executor.cpp`).

## Ideas worth taking

- **Signed `.gpg-id` recipient lists.** adopt (P02). QtPass can sign
  the recipient list for a store; `loadVerifiedRecipients` and
  `verifySignedList` in `src/imitatepass.cpp` refuse to encrypt to an
  unsigned/changed list ("Check .gpg-id file signature!"). A swapped
  `.gpg-id` is the classic pass-store attack (encrypt new entries to
  the attacker's key); tam-ring's store should verify who it encrypts
  to whenever recipients are named in a file. The 2.0 changelog notes
  the rollout pain (lists must name their store) — worth copying the
  caution as well as the mechanism.
- **Refuse linked/symlinked entry and recipient paths.** adopt (P02).
  `refuseLinkedPath(file + ".gpg")` and the `.gpg-id` link check in
  `imitatepass.cpp` stop a symlink from redirecting encryption or
  decryption outside the store.
- **`--no-encrypt-to` and explicit recipients on every encrypt.**
  adopt (P02), mirroring pass. `encryptArgs` in `imitatepass.cpp`
  comments say why: a user's `gpg.conf` `encrypt-to` must not add a
  silent extra recipient.
- **A GUI that shows the underlying store.** consider (P07/P09
  prompts). QtPass's file tree is the pass directory itself; nothing
  is hidden in a private database. If tam-ring ever grows a picker,
  it should present the same inspectable files.
- **Git always run with `-C <store>`** (`imitatepass.cpp`, git
  helpers). adopt as a rule for any future store-sync call: never let
  git discover a repo from the caller's working directory.

## Things to avoid

- **Qt and QProcess string plumbing as the product.** tam-ring is C17
  with libtam; QtPass is evidence for the front-end-over-pass idea,
  not a toolkit to adopt.
- **Profiles/multi-store GUI state in the front-end.** Store selection
  belongs in config (P01), not in a second settings database.
- **WSL path translation** (`translatePathForWsl`). Tamlinux-only
  scope; do not carry other platforms' path rules.

## Where to look

- `src/imitatepass.cpp`: `loadVerifiedRecipients`, `encryptArgs`,
  `refuseLinkedPath`, git helpers.
- `src/executor.cpp`: blocking child-process execution and cancel.
- `CHANGELOG.md` (Unreleased 2.0): signed-store upgrade notes.
- `LICENSES/`: licence split.
