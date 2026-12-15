# P07: Graphical PolicyKit authentication agent (0.7.x)

- **Phase:** PH07
- **Status:** in progress. The agent has run in the Tamlinux session since
  0.7.20. Open: record the live `pkexec` checks under Acceptance (target
  version 0.7.0)
- **Versions:** 0.7.0

## Goal

Provide Tamlinux's own zero-GTK, zero-GNOME graphical PolicyKit
authentication agent (`tam-ring-polkit`) for `tam-pane`, replacing
`polkit-gnome-authentication-agent-1`.

## Decided (2026-12-04)

- **Modal backdrop:** full-screen translucent dim scrim (`#00000080`,
  `exclusive_zone = -1`) on `ATOM_LAYER_OVERLAY` with exclusive keyboard
  focus and a centered Tamarack-styled dialog card.
- **Standalone binary:** `tam-ring-polkit` is a dedicated sibling binary
  supervised directly by `systemd --user` (`tam-ring-polkit.service`
  under `tam-pane-session.target`), keeping `tam-ring` (CLI) strictly
  `libc` + `libtam.a`.

## Versions

- **0.7.0 — graphical PolicyKit agent (`tam-ring-polkit`):**
  - System D-Bus agent (`src/polkit_dbus.c`) built on `libtam-dbus`
    (`tam_dbus_export_async` + `tam_dbus_send`): resolves the session
    subject via `$XDG_SESSION_ID`, logind `GetSessionByPID`, logind
    `User.Display`, or `unix-process` fallback; registers
    `/org/tamlinux/Ring/PolkitAgent`; handles `BeginAuthentication`
    (queued) and `CancelAuthentication`; re-registers automatically if
    `polkitd` restarts; unregisters cleanly on `SIGTERM`/`SIGINT`.
  - PAM helper client (`src/polkit_helper.c`): connects to
    `/run/polkit/agent-helper.socket` (polkit 125+ socket activation on
    Arch) with automatic fallback to spawning
    `/usr/lib/polkit-1/polkit-agent-helper-1`; parses `PAM_PROMPT_ECHO_OFF`,
    `PAM_PROMPT_ECHO_ON`, `PAM_TEXT_INFO`, `PAM_ERROR_MSG`, `SUCCESS`,
    and `FAILURE`; wipes every password buffer with `explicit_bzero`.
  - Native `tam-atom` overlay UI (`src/polkit_ui.c`): full-screen
    translucent scrim + centered card, multi-identity dropdown when
    needed, masked secret entry (`atom_entry_secret_set`), inline PAM
    info/error messages for password, fingerprint (`pam_fprintd`) and
    FIDO2 (`pam_u2f`), retry on failure, `Enter` to submit, `Escape` to
    cancel.
  - `systemd/tam-ring-polkit.service.in` installed under
    `share/systemd/user/` as `tam-ring-polkit.service`, its `ExecStart`
    rendered from `BINDIR` so the unit starts the binary installed
    beside it under any `PREFIX` (fixed in 0.3.3; it had named
    `/usr/bin/tam-ring-polkit`, which neither the product nor a
    development install provides).
  - `--preview` and `--screenshot FILE` modes for visual inspection and
    headless `tam-pane` testing.

## Acceptance

- `make test` and `make sanitize` pass, including mock-socket helper
  tests, offscreen render check, and headless `tam-pane` overlay focus
  smoke test.
- `readelf -d build/tam-ring-polkit` lists only `libc`, `libm`, and
  `libdbus-1` (no GTK, GLib, GIO, Qt, or GNOME libraries).
- Live `pkexec /usr/bin/true` on `bosgame` shows the centered card over
  the full-screen scrim on the active monitor with immediate keyboard
  focus, handles wrong-password retry, Escape cancel, and valid
  authentication cleanly.

## Dependencies

- `libtam` 0.24.2+ (`libtam.a` + `libtam-dbus.a` with
  `tam_dbus_export_async` and `tam_dbus_send`)
- `tam-atom` (`libatom.a` with `atom_entry_secret_set`)
- `libdbus-1`
- Runtime: `polkitd` and `polkit-agent-helper-1`

## Risks

- `systemd --user` services lack `XDG_SESSION_ID`: mitigated by
  querying `org.freedesktop.login1.User.Display` over the system bus.
- Arch polkit 125+ ships a non-setuid `polkit-agent-helper-1`: mitigated
  by using `/run/polkit/agent-helper.socket` first with setuid fallback.

## Open points

- None.
