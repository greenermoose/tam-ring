# B4: tam-ring-polkit stays with a login session that has ended

- **Status:** Fix available
- **Severity:** high
- **Affected versions:** 0.4.4 and earlier
- **Fixed in:** 0.4.5
- **Reported:** 2026-12-26, by Fred

## What happens

`pkexec` on the desktop shows no prompt. It ends with "Error creating
textual authentication agent". tam-ring-polkit.service is still active.

## What should happen

The prompt appears for as long as the desktop runs.

## Steps to reproduce

1. Log in on one console, then on a second one.
2. Start the desktop from the second console.
3. Log out of the first console.
4. Run `pkexec /usr/bin/true` in a desktop terminal.

## Cause

The agent runs under the user's service manager, outside any login
session. It asked logind for the user's main session once, at start.
Both logins have type tty, so logind kept the older one as the main
session. When that login ended, logind chose the other one. polkitd then
looked for an agent there and found none.

## Fix and verification

The agent watches the user's file in `/run/systemd/users`, where polkitd
finds the main session, and registers again when that session changes.
logind sends no D-Bus signal when a login ends but leaves processes
behind, so the signals alone are not enough.

`tests/test_polkit_session.c` runs the agent on a private bus with a
stand-in logind and polkitd. It fails with the 0.4.4 agent.

Fred tried a real logout on bosgame on 2026-12-26, with 0.4.5 in
~/.local/bin. He logged out of the older login (tty3), and the agent
registered again with the desktop's login (tty1) in the same second.
`pkexec /usr/bin/true` showed the prompt and finished silently. This stays
"Fix available" until the version in Tamlinux 0.8.12 is checked.
