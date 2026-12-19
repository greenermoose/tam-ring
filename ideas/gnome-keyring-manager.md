# Ideas from GNOME Keyring Manager

Checked against the source: gnome-keyring-manager 2.20.0, commit
b6f08d3 (2010-06-07, "Updated Slovenian translation"), read
2026-12-19, from the GNOME Archive repo
(<https://gitlab.gnome.org/Archive/gnome-keyring-manager>). The CSV
"no public repo found" flag is resolved: the Archive group holds it.

## What it is

- **Project:** GNOME Keyring Manager, by the GNOME Love project
  contributors (Fernando Herrera, Mariano Suárez-Alvarez;
  `configure.ac` header), the first GUI for GNOME Keyring.
- **Language and license:** C (GTK 2, libglade). Licence verified
  per-file: `configure.ac` and the `src/*.c` headers state GPL-2.0-or-later
  ("version 2 ... or (at your option) any later version"); no
  top-level COPYING file ships, so the CSV "GPL/LGPL family
  (partial)" resolves to GPL-2.0-or-later for the code read.
- **Scope:** view/edit keyrings and stored secrets, create/delete
  keyrings and keys, and edit per-application ACLs on secrets
  (`src/gnome-keyring-manager-acl-display.c`). Talks to the daemon
  through libgnome-keyring (`#include <gnome-keyring.h>`).
- **Status:** dead; deprecated in GNOME 2.22 and replaced by
  Seahorse. Last commit 2010-06-07. Principal developers per
  `configure.ac`/AUTHORS-era headers: Herrera and Suárez-Alvarez.

## Ideas worth taking

- **Show the user every secret, keyring and attribute.** adopt
  (P06). The main/editor windows (`gnome-keyring-manager-keyring-editor.c`,
  `-attribute-display.c`) list items with their attributes editable
  in place. tam-ring's equivalent is a `show`/list command that
  names account, scope and expiry without opening a GUI (research
  lesson 3) — visibility first, encryption underneath.
- **Per-application ACLs displayed as a list the user can audit.**
  consider (P06). `GKMAclDisplay` renders `GnomeKeyringAccessControl`
  entries (application path plus read/write/deny) in a tree and
  emits `acl-changed`. As an *audit display* it is honest; as a
  security boundary it failed (below). tam-ring may show "which
  callers used this credential" (pizauth hooks) but must not present
  caller identity checks as protection.
- **Tutorial-grade codebase as documentation.** consider (P01).
  `README` frames the program as a gnome-love tutorial "helped by
  the hacker-trainers"; the code is small and linear. A small,
  readable reference implementation is worth more than a featureful
  one when the next maintainer arrives — same lesson as libgnome-keyring.
- **Attribute display separate from secret display.** consider (P05).
  Attributes (application, server, aria2-style match fields) are a
  separate widget from the secret value. tam-ring records should
  keep lookup metadata inspectable while the secret stays masked
  until an explicit reveal (P06 reveal gate).

## Things to avoid

- **Per-application ACL prompts keyed on executable path.** reject.
  The daemon keyed access control on the requesting program's path;
  any process can claim another's path, so GNOME removed the ACL
  mechanism as near-worthless. Do not rebuild this in tam-ring: a
  consent prompt is UX, not a boundary (research lesson 3). This is
  the single clearest negative lesson in this file.
- **Secret values editable in a general-purpose GUI text field.**
  The editor lets the user view and change secrets in place with no
  reveal gate or audit note. tam-ring prints tokens only on the
  stdout contract other tools need, and logs events (P06).
- **GTK 2 / libglade stack.** `data/gnome-keyring-manager.glade`,
  GOption-era utilities, dead since before GNOME 3. Nothing here is
  reusable code for a C17/libtam program; read it only as history.
- **Depending on a client library's convenience API as the spec.**
  It calls libgnome-keyring's typed getters; when that library was
  deprecated the GUI had nowhere to go. tam-ring should depend on
  documented protocols (Secret Service, its own file format), not on
  a vendor client library's shape.

## Where to look

- `src/gnome-keyring-manager-acl-display.c`: the ACL model and its
  display — read to avoid repeating it.
- `src/gnome-keyring-manager-keyring-editor.c`,
  `gnome-keyring-manager-attribute-display.c`: item/attribute editing.
- `src/gnome-keyring-manager-keyring-manager.c`: keyring list and
  default-keyring handling.
- `configure.ac` (licence header, version 2.20.0), `NEWS` (2.22-era
  deprecation trail), `README` (tutorial intent).
