# Ideas from greetd

Checked against the source: greetd 0.10.3, commit 9cba565
(2026-11-26), shallow clone read 2026-12-19. Licence verified in
`Cargo.toml` of both crates (`license = "GPL-3.0-only"` in
`greetd/Cargo.toml:6` and `greetd_ipc/Cargo.toml:6`) and the GPLv3
text in the root `LICENSE`. (The CSV's "GPL-3.0-only" is confirmed;
`-only`, not `-or-later`.)

## What it is

- **Project:** greetd, by Kenny Levinsen
  (<https://git.sr.ht/~kennylevinsen/greetd>).
- **Language and license:** Rust, GPL-3.0-only (verified above).
- **Scope:** a minimal login-manager daemon. It makes no assumption
  about what to launch: a separate *greeter* program speaks a small
  JSON IPC over a Unix socket, collects credentials, and greetd
  authenticates via PAM and then launches the requested session.
  `agreety` (in-tree) is the text-mode greeter.
- **Status:** active; crate version 0.10.3 at the commit read.

## Ideas worth taking

- **Echo policy typed in the protocol.** adopt (P08, P09).
  `greetd_ipc/src/lib.rs` distinguishes `AuthMessageType::Visible`
  from `Secret` (alongside `Info`/`Error`, :66-77): the daemon says
  what kind of answer a prompt expects, and the greeter renders
  masking accordingly. tam-ring's tty agent (P08) and askpass (P09)
  should carry the same distinction across the helper boundary
  rather than leaving echo suppression to local guesswork — PAM's
  own `PAM_PROMPT_ECHO_OFF` is the same idea at the other seam.
- **Request/response IPC small enough to hold in your head.** adopt (P08, P09).
  The whole protocol is one enum: `CreateSession { username }`
  (:28), `PostAuthMessageResponse { response }` (:36), `StartSession`,
  `CancelSession` (:49), answered by `AuthMessage` / `Success` /
  `Error` (:95-101). No framework, no generated bindings required.
  tam-ring's prompt/askpass surfaces (P09) should stay at this size:
  a handful of typed messages, cancel included, over whatever
  transport the phase already uses.
- **The greeter is replaceable; the daemon never draws.** consider (P07, P08, P09).
  greetd owns privilege and session launching; any greeter (GTK,
  text, `agreety`) owns only presentation. tam-ring's P07/P08/P09
  split (store/helper never draws; `tam-atom` card or `tam_tty`
  draws) is the same privilege separation at workstation scale.

## Things to avoid

- **GPL-3.0-only code.** Ideas and protocol shapes only; no greetd
  (or agreety) code enters tam-ring's C17 tree.
- **A login manager.** greetd replaces the getty/login path —
  boot/login-class territory (D156) and outside tam-ring's scope.
  tam-ring sits inside sessions that already exist.
- **Rust daemon expectations.** greetd's always-on daemon fits a
  login service; tam-ring's prompts are short-lived processes
  (P09), and the IPC lesson transfers without the residency.

## Where to look

- `greetd_ipc/src/lib.rs`: the full protocol — `Request` (:16),
  `AuthMessageType` (:66), `Response` (:95).
- `greetd/src/server.rs` and `greetd/src/pam/`: daemon-side session
  handling and PAM conversation (listed; read before acting on the
  PAM-session unlock idea).
- `agreety/src/`: the text greeter to compare against P08's tty
  agent; `README.md` for the philosophy.
