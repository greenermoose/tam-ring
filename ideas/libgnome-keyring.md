# Ideas from libgnome-keyring

Checked against the source: libgnome-keyring 3.12.0, commit 23438cc
(2021-06-18, "DOAP: Update non-working maintainer email address"),
read 2026-12-19, from <https://gitlab.gnome.org/GNOME/libgnome-keyring>.
The CSV "no public repo / LGPL partial" flags are resolved below.

## What it is

- **Project:** libgnome-keyring, GNOME project (maintained in the
  Stef Walter era).
- **Language and license:** C. Licence verified: top-level `COPYING`
  is the GNU Library General Public License version 2 (LGPL-2.0);
  `COPYING.GPL` also ships. Resolves the CSV flag to LGPL-2.0.
- **Scope:** the client library applications used to reach
  gnome-keyringd: first over the daemon's own binary protocol on a
  socket, later reimplemented over the Secret Service D-Bus API
  (`library/gkr-session.c` performs the D-Bus session-key agreement
  with `org.freedesktop.secrets` objects). `README` states plainly:
  "This project is deprecated and has been superseded by libsecret".
- **Status:** deprecated since 3.11.92 (`NEWS`); last release 3.12.0
  (2014 build fixes); HEAD only a maintainer-email fix (2021).

## Ideas worth taking

- **Design the wire protocol first; keep the client library thin.**
  adopt (P02, P05). The library's history is the evidence: the
  daemon's private binary protocol forced every client into this
  library, and when the protocol changed the library was rewritten
  underneath a stable ABI (`library/gnome-keyring.c` over
  `gkr-session.c`'s D-Bus calls). tam-ring should publish its own
  on-demand file/stdout contracts and treat any Secret Service mode
  as the documented freedesktop protocol, so clients never depend
  on tam-ring internals.
- **Secure memory for secrets in the client.** consider (P02).
  `egg/egg-secure-memory.c` (borrowed by libsecret/gcr later) locks
  secret pages and wipes them. If tam-ring ever holds a daemon-side
  session (open question Q2/Q3), mlock-and-wipe for in-memory keys
  is the pattern; for a run-and-exit command the OS reclaims memory
  at exit and this matters less — hence consider.
- **A session-key agreement instead of sending secrets raw.**
  consider (P02). `gkr-session.c` negotiates a session key with the
  service (variant-typed D-Bus replies, `algorithm` string) before
  encrypting secret parameters (`gkr_session_encrypt` path). The
  Secret Service's own "plain" algorithm shows the honest version:
  on a trusted local bus, name the weaker option plainly rather
  than dressing it up. Dependent on Q2 (bus ownership) — consider.
- **Deprecate loudly, in the README and NEWS.** adopt (P06). The
  README's first paragraph tells users to move to libsecret;
  `NEWS` records "now deprecated" at 3.11.92. tam-ring's own
  migration notes (lesson 10) should follow this: one canonical
  place says what replaces what.

## Things to avoid

- **ABI-compatible shims that accumulate hacks.** reject. Keeping
  `gnome_keyring_*` signatures alive over a wholly different
  protocol meant subtle mismatches (no change notifications, brittle
  attribute handling) shipped for years. If tam-ring changes its
  contract, version it (pizauth's `info -j` version field) instead
  of shimming.
- **A private daemon protocol as the only interface.** reject.
  Control-socket discovery (`gnome_keyring_daemon_*` helpers in
  `gnome-keyring.c`) tied every app to one daemon implementation.
  The freedesktop Secret Service spec exists precisely so KeePassXC,
  KWallet and gnome-keyring can substitute for each other.
- **GLib/GObject/val-a bindings as the transport.** (see
  `GnomeKeyring-1.0-custom.vala`). tam-ring is C17 with libtam and
  calls `secret-tool` as a program (oama pattern); no GObject.
- **Continuing to patch a deprecated library.** Commits after
  3.12.0 are translations and build fixes only. Dead client code in
  other projects is a consumer-side risk tam-ring should not create
  for its own users: publish the format/protocol, not just a library.

## Where to look

- `library/gkr-session.c`: D-Bus session establishment and secret
  encryption over Secret Service.
- `library/gnome-keyring.c` / `.h`: the public API surface that had
  to survive a protocol swap (and the hacks that entailed).
- `egg/egg-secure-memory.c`: locked/wiped secret memory.
- `README`, `NEWS`: deprecation wording and timeline; `COPYING`:
  LGPL-2.0 text.
