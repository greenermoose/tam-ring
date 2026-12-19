# Ideas from systemd-homed

Checked against the source: systemd v263, commit c3a9dda
(2026-12-19), read 2026-12-19. Licence verified from SPDX headers in
the source read (`LGPL-2.1-or-later`; see systemd-logind.md for the
method). Source read: `src/home/homed-manager.c` (skimmed for the
user-record verification path). LUKS/PAM mounting details below are
from the CSV row and homed's documented design, not re-read line by
line for this note.

## What it is

- **Project:** systemd, by the systemd project
  (<https://github.com/systemd/systemd>); homed is its portable
  home-directory manager.
- **Language and license:** C, LGPL-2.1-or-later (SPDX headers).
- **Scope:** a user's home as a signed *user record* plus an
  encrypted (LUKS) disk image that travels with it: `homectl` manages
  records, a PAM module authenticates and unlocks/mounts the home at
  login, and recovery keys exist for the locked-out case.
- **Status:** active (part of systemd v263, 2026-12-17).

## Ideas worth taking

- **Storage bound to a signed identity record.** consider (P02).
  `manager_verify_user_record` in `src/home/homed-manager.c` (:326)
  verifies the record's signature (`user_record_verify`, :343; a
  foreign key path at :359) before trusting its storage settings.
  The transferable pattern: tam-ring's encrypted store (P02) should
  carry its own small signed/verified metadata (which account, which
  wrapping keys) so a swapped or corrupted store is detected, not
  decrypted hopefully. Store format is Fred's open question, hence
  consider.
- **Recovery keys designed in from the start.** consider (P02, P06).
  homed's design assumes the owner will lose the primary passphrase
  and provides recovery keys as a first-class part of the record,
  not an afterthought. tam-ring's store needs the same: a documented,
  named recovery path (multi-recipient wrapping — user key plus
  recovery key) decided with P02, before anyone's tokens are inside.
- **Unlock at login via PAM, mount follows.** consider (P02). The
  PAM module authenticates, then the home unlocks as a consequence —
  one authentication, storage opened after. If tam-ring ever aligns
  its unlock with login (an open question; rootstock login is out of
  scope by default), this ordering is the safe shape: authenticate
  first, decrypt second, never prompt twice.

## Things to avoid

- **Adopting homed itself.** Migrating Tamlinux homes to LUKS images
  managed by homectl is a boot/login-class change (D156) and far
  outside tam-ring's scope; tam-ring must work with ordinary home
  directories.
- **Per-user daemon sprawl.** homed runs `systemd-homed` on the
  system bus with PAM integration; tam-ring (no-daemon per P02's
  oama model, unless Fred decides otherwise) should not grow a
  system service to hold one user's tokens.
- **Signed-record complexity at face value.** Full user-record
  signing serves multi-machine portability; tam-ring needs the
  integrity idea scaled down, not the record system.

## Where to look

- `src/home/homed-manager.c`: `manager_verify_user_record` (:326),
  `user_record_verify` (:343).
- `src/home/homed-home.c` and `src/shared/user-record.c`: record
  fields and storage binding (not read here; read before acting).
- `man homectl(1)` and `man pam_systemd_home(8)`: the operator-facing
  design, including recovery keys (not read for this note).
