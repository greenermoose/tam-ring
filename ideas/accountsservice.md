# Ideas from AccountsService

Checked against the source: AccountsService master, commit
82b11420 (2026-12-17), read 2026-12-19. Exact release version not
verified (`meson.build` takes it from `./generate-version.sh`).

## What it is

- **Project:** AccountsService, freedesktop.org (GNOME-origin),
  <https://gitlab.freedesktop.org/accountsservice/accountsservice>.
- **Language and license:** C. **Unresolved conflict:** the
  `COPYING` file fetched is the GPLv3 text, while `src/user.c`
  carries a "GPL version 2 or later" header (Copyright 2004-2024
  Red Hat, Canonical, GNOME Foundation et al.). The CSV said
  "GPL-3.0-or-later (partial)". Both texts are present in the
  tree; which governs any given file needs a per-file SPDX
  sweep before any code were taken (none is proposed). This
  report carries the conflict rather than resolving it.
- **Scope:** a system D-Bus daemon listing/manipulating local
  user accounts (real name, avatar, account type, expiration)
  on top of shadow-utils (`useradd`/`usermod`/`userdel`),
  polkit and logind. Display managers and control centres
  consume it. It holds **no secrets** beyond password hashes
  via shadow.
- **Status:** active (last activity 2026-12-18).

## Ideas worth taking

- **Public account metadata and secrets live in different
  services.** adopt (P01). AccountsService proves the split:
  identity, avatar and session-type data are safe to expose on
  the system bus with no authentication beyond polkit checks on
  writes; tokens never belong there. tam-ring config/`printenv`
  should likewise be safe to show (account names, expiry) while
  the store stays separate and encrypted (P02).
- **Polkit-gated writes, free reads.** consider (P07, P08).
  `src/user.c` includes `<polkit/polkit.h>` and the daemon checks
  polkit for mutations (password change, account type) while
  queries stay open. If tam-ring ever runs a privileged helper,
  this is the shape — though tam-ring's polkit agents (P07/P08)
  are prompt agents, not a system daemon.
- **`user-classify.c`: derive class from data, do not store it.**
  consider (P01). System vs human vs admin is computed from uid
  ranges and group membership rather than a stored flag that can
  drift. tam-ring presets could similarly derive defaults from
  the account entry instead of duplicating them per setting.
- **Icon/avatar size cap at the boundary.** consider (P01).
  `#define ICON_FILE_MAX_SIZE 1048576` in `src/user.c`: untrusted
  file input is bounded where it enters a daemon. tam-ring's
  config and store parsing (P01 validation, pizauth style) should
  cap sizes the same way.

## Things to avoid

- **Running as root on the system bus.** AccountsService is a
  system daemon calling `useradd`/`usermod`. tam-ring is a
  per-user program; nothing in P01-P09 needs root, and the
  research file's unlock question must not be answered by
  "become a system service".
- **Shelling out to shadow-utils as the storage layer.**
  `usermod(8)` semantics (locking, `/etc` writes) are a system
  concern. tam-ring's store is a user file under a lock (P02).
- **Treating the licence as settled.** See the COPYING-vs-header
  conflict above; do not copy code from this tree without a
  per-file check recorded in UPSTREAM.md.

## Where to look

- `README.md`: scope, libraries (GLib, polkit, shadow-utils).
- `COPYING`: GPLv3 text (conflicts with headers — see above).
- `src/user.c`: GPLv2+ header, polkit use, icon size cap, keyfile.
- `src/user-classify.c`: derived account classes.
- `src/daemon.c`, `src/main.c`: system-daemon entry points.
- `data/` (D-Bus interface XML): the public metadata surface.
