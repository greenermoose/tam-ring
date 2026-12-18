# B3: tam-ring-polkit sometimes fails at logout

- **Status:** Fix available
- **Severity:** medium
- **Affected versions:** 0.4.0 and earlier
- **Fixed in:** 0.4.1
- **Reported:** 2026-12-18, by Fred

## What happens

At some logouts tam-ring-polkit.service ends as failed, with
`atom: display: the compositor closed the connection` in the journal.
systemd then keeps the old session scope loaded, and tam-desktop cannot
start (tam-twig B3).

## What should happen

The service stops without a failure.

## Steps to reproduce

Run `tam-ring-polkit --preview` on a headless tam-pane, then stop the
compositor. The exit status is 1.

## Cause

The agent connects to the display at its first prompt. From then on, a
compositor that closes before systemd's SIGTERM arrives ends the main
loop with status 1, the same as a display error.

## Fix and verification

The agent asks tam-atom 0.5.2 whether the compositor closed the
connection and then exits 0. tests/polkit_cli.sh covers it.
