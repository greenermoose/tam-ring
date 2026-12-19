# Ideas from keychain

Checked against the source: danielrobbins/keychain master, commit
bda027a, `README.md` (Keychain 3) and `LICENSE`, read 2026-12-19.

## What it is

- **Project:** keychain, created by Daniel Robbins (2001), revived
  2025 under the same maintainer; current line is "Keychain 3"
  (<https://github.com/danielrobbins/keychain>).
- **Language and license:** **unresolved conflict.** The repo
  `LICENSE` file is the GPLv3 text (35,149 bytes, verified), while
  the CSV records GPL-2.0 from older packaging. Keychain 3 is a
  Python zipapp rewrite; per-file headers were not inspected, so
  whether the tree is GPL-3.0-only, or-later, or mixed is unsettled.
  Carry both readings; take ideas only.
- **Scope:** agent orchestration. It ensures one long-lived
  `ssh-agent` (and optionally gpg-agent warming) per user/host,
  coordinates multiple terminals/cron/scripts onto that single
  agent via a stable socket and saved state, and prints shell
  `eval`-able exports for the classic shell version. Keychain 3
  adds multi-terminal coordination, PKCS#11 support and tests.

## Ideas worth taking

- **One agent per user, discoverable by every entry point.**
  consider (P07–P09 sessionagents / future exec). keychain's whole
  purpose: terminals, cron and scripts all find the *same* agent
  instead of spawning duplicates that each prompt. tam-ring's
  prompt agents (polkit P07/P08, pinentry/askpass P09) and any
  future session unlock face the same problem — many short-lived
  clients, one long-lived authority, found via a stable runtime
  path. The coordination protocol (who starts it, who notices it
  died, who cleans up) is the design to study; socket activation
  (ideas/gcr-ssh-agent.md) is the modern form.
- **Cron and non-interactive shells are first-class.** consider
  (P06 hooks). "Cron jobs can't find your agent" is listed as a
  headline failure keychain fixes. tam-ring hooks (P06.0) run
  unattended under deadlines; any tam-ring session state they need
  must be reachable without a login shell having run first — no
  `eval` file written by shell startup as the only discovery path.
- **Dead-agent detection and restart, not stale env.** consider
  (P07/P08). Classic keychain checks whether the recorded agent is
  alive (`ssh-add -l` style probing) before reusing it. tam-ring's
  systemd user services (P07 runtime) get this from the service
  manager; the lesson transfers to any state file tam-ring writes:
  a recorded pid/socket is a hint to verify, never proof.
- **Warm-up beats first-use failure.** consider (P09). Keychain 3's
  explicit GPG credential warm-up (load keys so signing does not
  fail mid-script) mirrors tam-ring's pinentry loop (P09.0): the
  GPG backend (P02) decrypts unattended only while gpg-agent holds
  the key, so agent state is part of tam-ring's real reliability
  story whether tam-ring owns the agent or not.

## Things to avoid

- **Shell `eval` files as the discovery mechanism.** reject for
  tam-ring. Writing `SSH_AUTH_SOCK=…; export …` to a state file for
  shells to eval is fragile (hostile values, stale files, races) —
  the research file's verdict is native discovery (stable runtime
  socket, service manager), with keychain as the cautionary
  existence proof of why people reached for eval files.
- **The Python zipapp rewrite as a template.** reject. Keychain 3
  chose Python for portability; Tamlinux forbids Python in its
  repositories (Plan 68) and tam-ring is C17. The 2001 shell
  original and the 2025 rewrite share only the coordination idea.
- **Owning other people's agents.** keychain orchestrates
  ssh-agent/gpg-agent; tam-ring should not grow a general agent
  supervisor. Its agents are its own prompt services (P07–P09);
  ssh/gpg agent lifetime stays with their owners and systemd.

## Where to look

- `README.md` (Keychain 3): coordination model, cron integration,
  PKCS#11, why-Python rationale.
- `ChangeLog.md` and `man/`: the classic shell version's state-file
  (`~/.keychain/<host>-sh`) discovery and liveness checks.
- `src/` (Keychain 3 implementation): socket/stable-path handling.
