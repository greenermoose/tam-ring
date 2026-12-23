# P10: Password store for Chromium and other programs (0.10.x)

- **Phase:** PH10
- **Status:** not planned (Fred, 2026-12-23). The 0.10.0 study is done and
  kept for reference; nothing else was started. See Decided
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

## What the study found (0.10.0, 2026-12-23)

Chromium loses saved cookies, which means being signed out of every site,
whenever it cannot get its key at start. That includes **cancelling the
passphrase**. It deletes them for good: they do not come back when the store
works again. Saved passwords stayed in every case and could be read again
with the old key.

| The store | Cookies |
| --- | --- |
| Works, or is locked and then unlocked, even 12 s later | kept |
| Has no default collection yet | kept |
| Is started by D-Bus on demand, even 5 s late | kept |
| Takes 2 s to answer | kept |
| Leaves the passphrase question open | kept; pages wait (85 s tested) |
| Stops while the question is open | kept; pages wait until a restart |
| **Reports the passphrase as cancelled** | **lost** |
| **Is missing, or has lost its entry** | **lost** |
| **Fails to read the entry, or stops while reading** | **lost** |
| **Takes 5 s to answer, or never does** | **lost** after about 3 s |

The results were the same for Chromium 159 on Arch, Alpine and Void and the
build Gentoo uses (run on Arch), except that the D-Bus start was tried on
Arch and Alpine only. Each case began with one cookie and one password.
`tests/browser_store.sh` repeats it with `tests/fake_secrets.c`.
Chromium asked for a plain session, so that part of the design holds.

The fake store speaks the standard interface, so other stores, such as
gnome-keyring, probably have the same effect. That was not tried.

Not tested: a visible window, a real login, sync, or what other programs do.

## Rules that follow

1. **Never report a cancel.** Keep the question open, and say in the window:
   unlock, or quit the browser to keep your logins. Quitting kept them.
2. **Say "unlocked" only once the entry is decrypted and in memory.** From
   then on every answer must come within 3 seconds.
3. **A damaged or missing entry keeps the question open** with an error. It
   never looks like an empty store.
4. **Check the store before starting the browser.** If the store is turned
   on but cannot run, the browser's launcher should stop with a message.
   Nothing inside the store can prevent that loss.

Rule 4 is the weak point. It protects only a browser started through our
launcher, and it needs a change in each rootstock's Chromium package.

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

## Versions

- **0.10.0 — find out what Chromium does (done 2026-12-23):** a fake store
  for the tests, and the results above. Cancelling does lose logins, so
  work stops here until Fred decides.
- **0.10.1 — the store:** one default collection; add, find, read, replace
  and delete entries; start on demand and exit when idle.
- **0.10.2 — unlock and lock:** ask through `tam-ring-pinentry`, follow the
  rules above, and lock on request and before sleep.
- **0.10.3 — turn on, turn off, move in:** `enable`, `disable` and `import`.
  `import` copies entries from a running store before the switch.
  `disable` warns that Chromium will lose its saved logins.
- **0.10.4 — daily use:** the launcher check (rule 4), Chromium on all four
  rootstocks, then Fred's own use.

## Acceptance

- A cookie saved with the store on survives a browser restart, a new login
  and a reboot, on Arch, Alpine, Void and Gentoo.
- `tests/browser_store.sh` run against the real store loses no cookie when
  the user cancels, waits, or quits the browser.
- With the store turned on but unable to run, our launcher does not start
  Chromium.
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

- **Lost logins** are the worst outcome. The rules reduce the risk but do
  not remove it: a crash at the wrong moment still signs the user out.
- **Too many prompts.** gpg-agent forgets the passphrase after a while.
  Measure how often Chromium asks before choosing a time.
- **A forgotten passphrase** loses the saved logins. `enable` must say so.
- **Unencrypted D-Bus messages.** The interface allows a plain and an
  encrypted session. Only the same user can join the session bus, so plain
  is proposed first, and Chromium uses it.
- **A loop with P05.** The `secret-tool` backend (0.5.1) must refuse to
  keep `tam-ring`'s own tokens in this store.

## Out of scope

Filling in web forms, syncing between computers, passkeys, and access for
sandboxed programs through the desktop portal.

## Open points

None while this is not planned. If it is taken up again, these come first:

1. **Should `tam-ring` provide the Secret Service at all?** Yes means a new
   program that guards secrets, to maintain and review, and a new way to be
   signed out of every site. No means relying on disk encryption, as in
   Tamlinux 0.8.11, which has neither.
2. **Which password unlocks it?** Proposed: the gpg passphrase, which needs
   no change to login. The login password would save a prompt, but means
   changing the login setup on every rootstock.
3. **When?** Proposed: after PH09.

## Decided

- 2026-12-23, Fred: do the Chromium study first.
- 2026-12-23, Fred, after the study: the password store is not planned. A
  store that fails signs the user out of every site. Encrypting the disk and
  backups protects saved logins from a copy without that risk.
- Background: the same day Fred dropped `oo7` from Tamlinux 0.8.11, naming
  `tam-ring` as our own solution, and asked for this plan.
