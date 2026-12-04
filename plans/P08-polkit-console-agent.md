# P08: Console / VT PolicyKit authentication agent (0.8.x)

- **Phase:** PH08
- **Status:** not started (target version 0.8.0)
- **Versions:** 0.8.0

## Goal

Provide a lightweight console PolicyKit authentication agent
(`tam-ring-tty-polkit`) for text VT and SSH sessions where no Wayland
compositor is running, reusing the D-Bus and PAM helper core from PH07.

## Versions

- **0.8.0 — console PolicyKit agent (`tam-ring-tty-polkit`):**
  - Reuses `src/polkit_dbus.c` and `src/polkit_helper.c` with no Wayland
    or `tam-atom` linkage.
  - Uses `libtam`'s `tam_tty` to read masked/no-echo responses from
    `/dev/tty`, display `PAM_TEXT_INFO` / `PAM_ERROR_MSG`, and let the
    user pick an identity when multiple are offered.
  - Cancels cleanly on `Ctrl+C` / `Ctrl+D` / `CancelAuthentication` and
    restores terminal state on exit or signal.
  - Wipes every password buffer with `explicit_bzero`.

## Acceptance

- Links only `libc`, `libtam.a`, `libtam-dbus.a`, and `libdbus-1` (no
  `tam-atom`, no Wayland, no GTK/GNOME).
- PTY integration test exercises `PAM_PROMPT_ECHO_OFF`, retry on
  `FAILURE`, `SUCCESS`, and `Ctrl+C` cancellation under `make sanitize`.
- `pkexec /usr/bin/true` works on a Linux text VT without `pkttyagent`
  or GNOME packages.

## Dependencies

- `libtam` (`libtam.a` + `libtam-dbus.a`), `libdbus-1`, `libc`.

## Risks

- Competing with a graphical session agent: only register on non-Wayland
  sessions (`XDG_SESSION_TYPE=tty` or explicit invocation).

## Open points

- Decide whether `tam-ring-tty-polkit` runs on-demand or auto-starts in
  login shells on text VTs.
