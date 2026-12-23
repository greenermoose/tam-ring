# P10: Password store for Chromium and other programs (0.10.x)

- **Phase:** PH10
- **Status:** proposed 2026-12-23, not started; waits for Fred's answers
  under Open points
- **Versions:** 0.10.0–0.10.4

## Goal

Let Chromium keep the key to its saved logins in `tam-ring`, so that a
copied disk or backup does not give those logins away. Other programs that
use the same standard interface, the Secret Service
(`org.freedesktop.secrets` on D-Bus), can use it too.

## Why

Tamlinux runs no password store. Tested on 2026-12-23 with the Chromium
builds for Arch, Alpine, Void and Gentoo, using a cookie:

- **With no store,** Chromium works and gives no warning, but scrambles the
  cookie with a publicly known key.
- **With a store running,** it encrypts the cookie with a private key.
- **Adding a store later is safe.** The old cookie still worked.
- **Removing a store is not.** Chromium dropped the cookie.

Tamlinux already starts Chromium with `--password-store=gnome-libsecret`,
so the browser needs no change.

## What it protects

It protects against someone who copies the disk or a backup but does not
know the passphrase. It does not protect against a program running as the
same user: while the store is unlocked, any such program can read it. The
documentation must say so plainly. Disk encryption stays worthwhile.

## Design

- **A separate program, `tam-ring-secrets`.** The `tam-ring` command stays
  free of D-Bus, as `arch/principles.md` requires.
- **Runs only when needed.** D-Bus starts it on the first request, and it
  exits when idle. That works on systemd, OpenRC and runit alike.
- **Same encryption as the token store.** Each secret is one gpg-encrypted
  file, mode 0600. gpg-agent asks for the passphrase and remembers it.
- **Names are not secret.** Each entry's label and search attributes are
  stored unencrypted, so a search does not ask for the passphrase.
- **Off until the user turns it on.** `tam-ring-secrets enable` writes the
  D-Bus file in the user's own folder. It refuses if another store, such
  as gnome-keyring, already answers.
- **Never says "not found" when it means "locked".** Chromium could take
  the first as a reason to make a new key and lose every saved login.

## Versions

- **0.10.0 — find out what Chromium does:** a fake store for the tests that
  can be empty, locked, cancelled or stopped halfway. Record what Chromium
  does to existing logins each time. If cancelling the passphrase loses
  logins, stop and bring that to Fred before building more.
- **0.10.1 — the store:** one default collection; add, find, read, replace
  and delete entries; start on demand and exit when idle.
- **0.10.2 — unlock and lock:** ask through `tam-ring-pinentry`, handle
  cancel, and lock on request and before sleep.
- **0.10.3 — turn on, turn off, move in:** `enable`, `disable` and `import`.
  `import` copies entries from a running store before the switch.
  `disable` warns that Chromium will lose its saved logins.
- **0.10.4 — daily use:** Chromium on all four rootstocks, then Fred's own
  use.

## Acceptance

- A cookie saved with the store on survives a browser restart, a new login
  and a reboot, on Arch, Alpine, Void and Gentoo.
- Cancelling the passphrase, or stopping the store, never loses a login
  that was saved before.
- `secret-tool` can store, find, read and delete an entry.
- With gnome-keyring running, `enable` refuses and changes nothing.
- `import` from gnome-keyring keeps Chromium's saved logins.
- No secret appears in arguments, output, logs or an unencrypted file.
- The program links no GTK, GLib, GIO, Qt or GNOME library, and
  `make sanitize` passes with a throwaway gpg key.

## Dependencies

- PH09's `tam-ring-pinentry` (0.9.0) comes first. Without it the desktop
  has no passphrase window: Arch's graphical ones need GTK or Qt.
- `libtam-dbus` needs a way to claim a D-Bus name; it has none today.
- `libdbus-1`, and `gpg` at run time. `gpg` is not in Tamlinux's declared
  package lists, so check each rootstock.
- The user needs a gpg key. Most new users have none, so `enable` must
  offer to make one.

## Risks

- **Lost logins** are the worst outcome, so 0.10.0 studies them first.
- **Too many prompts.** gpg-agent forgets the passphrase after a while.
  Measure how often Chromium asks before choosing a time.
- **A forgotten passphrase** loses the saved logins. `enable` must say so.
- **Unencrypted D-Bus messages.** The interface allows a plain and an
  encrypted session. Only the same user can join the session bus, so plain
  is proposed first. 0.10.0 checks that Chromium accepts it.
- **A loop with P05.** The `secret-tool` backend (0.5.1) must refuse to
  keep `tam-ring`'s own tokens in this store.

## Out of scope

Filling in web forms, syncing between computers, passkeys, and access for
sandboxed programs through the desktop portal.

## Open points

In the order they matter:

1. **Should `tam-ring` provide the Secret Service at all?** Yes means a new
   program that guards secrets, to maintain and review. No means relying on
   disk encryption, as in Tamlinux 0.8.11.
2. **Which password unlocks it?** Proposed: the gpg passphrase, which needs
   no change to login. The login password would save a prompt, but means
   changing the login setup on every rootstock.
3. **When?** Proposed: after PH09. The 0.10.0 study needs neither PH09 nor
   gpg and could be done sooner.

## Decided

- Nothing yet. On 2026-12-23 Fred dropped `oo7` from Tamlinux 0.8.11, naming
  `tam-ring` as our own solution, and asked for this plan.
