# Ideas from systemd-logind

Checked against the source: systemd v263, commit c3a9dda
(2026-12-19), read 2026-12-19. Licence verified from SPDX headers in
the source files read (`/* SPDX-License-Identifier:
LGPL-2.1-or-later */`, e.g. `src/creds/creds.c:1`; the same header
style carries the login sources below). No top-level licence file
was found at the paths tried on `main`.

## What it is

- **Project:** systemd, by the systemd project
  (<https://github.com/systemd/systemd>); logind is its login/session
  manager.
- **Language and license:** C, LGPL-2.1-or-later (verified via SPDX
  headers, see above).
- **Scope:** seat and session tracking on the system bus
  (`org.freedesktop.login1`): who is logged in where, whether the
  session is active/locked/idle, inhibitors, and sleep/shutdown
  signals. polkit and the desktop session both consume this state.
- **Status:** active; latest release v263 (2026-12-17).

## Ideas worth taking

- **Locked is a tracked hint with rules, not a guess.** consider (P02, P06, P07).
  `src/login/logind-session.c` keeps `locked_hint` per session with
  `session_get_locked_hint` (:1248) / `session_set_locked_hint`
  (:1254), only for session classes that can lock
  (`SESSION_CLASS_CAN_LOCK`). Consumers read a fact the system
  maintains, instead of sniffing screensavers. tam-ring's auto-lock
  (P02/P06) should consume logind's lock state the same way — but
  *whether* tam-ring auto-locks, and on what, is Fred's open
  unlock-model question, hence consider.
- **Idle-action handling is centralized.** consider (P06).
  `src/login/logind.c` applies the configured idle action, including
  `HANDLE_LOCK` (:1202), in one place for all sessions. The mirror
  for tam-ring: one component watches logind signals (lock, sleep,
  seat change) and decides; individual token operations never each
  polling-check the bus.
- **Session identity as a policy input.** adopt (P07). tam-ring's
  polkit agent already resolves its session by PID/session ID
  through logind (P07 plan, `GetSessionByPID` / `User.Display`
  fallbacks). logind is the authority for "which local session is
  asking"; tam-ring should keep asking it rather than inferring
  from environment variables alone.

## Things to avoid

- **Reimplementing session tracking.** Never maintain a private
  notion of who is logged in or whether they are present; logind
  owns it, tam-ring subscribes.
- **Polling the bus for state changes.** Lock/sleep are signals;
  a tam-ring watcher should be event-driven like logind's own
  subscribers, not a timer loop (and any resident watcher question
  is Fred's daemon decision, cf. oama/pizauth notes).
- **Depending on logind internals.** The bus API is the interface;
  `src/login/` internals are evidence for semantics, not an API to
  link against.

## Where to look

- `src/login/logind-session.c`: `session_set_locked_hint`,
  `SESSION_CLASS_CAN_LOCK`, session state.
- `src/login/logind.c`: idle actions (`HANDLE_LOCK`), lock handling.
- `man logind.conf(5)` and the `org.freedesktop.login1` bus
  interface documentation: the subscriber-facing contract
  (not read for this note; read before acting).
