# B5: a crash could write decrypted secrets to a core dump

- **Status:** Fix available
- **Severity:** low
- **Affected versions:** 0.3.x to 0.4.7
- **Fixed in:** 0.4.8
- **Reported:** 2026-12-26, by a review
- **Found by:** R1

## What happens

`access`, `renew` and `authorize` hold tokens, a client secret or an app
password in memory while the process may still dump core. A crash, or
`Ctrl+\`, could put them in a stored core dump.

## What should happen

No core dump holds a secret. `password` already did this.

## Steps to reproduce

Run `tam-ring access` with a stand-in gpg that prints the owner of
`/proc/$PPID/environ`. It is the user, not root, so the process is
dumpable.

## Cause

Only `ring_password` turned `PR_SET_DUMPABLE` off.

## Fix and verification

`cmd_account` turns it off before the config is read, for every account
command. `tests/password.sh` checks `access` and `password`; it failed on
`access` before the fix. Not installed, so not checked in a build Fred
runs.
