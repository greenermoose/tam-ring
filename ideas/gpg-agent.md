# Ideas from gpg-agent

Checked against the source: GnuPG master (gpg/gnupg mirror of
git.gnupg.org), commit e23132a, read 2026-12-19. The CSV said
"GPL-3+, repo partial"; COPYING is GPLv3 and `agent/gpg-agent.c`
headers say "either version 3 ... or (at your option) any later
version", so GPL-3.0-or-later is resolved. The README on that branch
is the 2.5/2.6 line.

## What it is

- **Project:** gpg-agent, part of GnuPG by the GnuPG project
  (Werner Koch et al.; <https://git.gnupg.org/gnupg.git>, mirror at
  <https://github.com/gpg/gnupg>).
- **Language and license:** C, GPL-3.0-or-later.
- **Scope:** a per-user daemon that holds secret keys and passphrases
  in memory, caches them with TTLs, and serves gpg, gpgsm and ssh
  clients over the Assuan line protocol on a socket in the runtime
  directory. Prompting is delegated to a separate pinentry program.
  tam-ring already depends on it: P02 stores tokens encrypted to a
  gpg key and decrypts unattended through this agent.

## Ideas worth taking

- **Prompting is a separate program, not agent code.** adopt (P09).
  The agent speaks Assuan to whatever `pinentry-program` is configured
  (`agent/call-pinentry.c`); P09's `tam-ring-pinentry` is exactly this
  seam, and gpg-agent is the client that will use it.
- **Cache TTLs are separate knobs per key class.** consider (P09,
  P06). `max-cache-ttl`, `default-cache-ttl` and `-ssh` variants
  (`agent/gpg-agent.c`, `agent/cache.c`) let a long unlock for
  signing coexist with a short one for decryption. Any tam-ring cache
  should copy the split, not one global timeout; the values
  themselves are Fred's open unlock question, so this stays consider.
- **Protocol-independent secret holding.** consider (P02, P05). One
  cache serves OpenPGP, S/MIME and SSH (`agent/command.c`,
  `agent/command-ssh.c`) because the agent stores passphrases and
  keys, not protocol state. tam-ring's store already follows this
  shape (gpg backend now, Secret Service in P05).
- **Socket in the runtime dir, lazy start.** adopt (P02). Clients
  find the agent by a stable path; nobody exports env files. This is
  the discovery model the research file says tam-ring should own
  natively rather than copy keychain's `eval` files.
- **`--preset-passphrase` / allow-preset-passphrase.** consider
  (P05, P06). A keyring can hand the passphrase to the agent once
  instead of re-prompting. It is the bridge if tam-ring ever holds a
  gpg passphrase itself; the security cost is a copy in agent memory
  for the TTL.

## Things to avoid

- **The daemon as the security boundary.** Keys and passphrases sit
  in one long-lived process's memory (`agent/cache.c`); any same-user
  process that can talk to the socket, or ptrace the agent, wins.
  tam-ring's no-daemon model (oama.md) avoids this entirely; do not
  copy the trust model just because the socket shape is nice.
- **Assuan's option sprawl.** `OPTION` lines, per-command flags and
  a decade of compatibility options make the protocol hard to audit.
  P09 implements the small subset the manual names; do not widen it
  for symmetry with upstream.
- **Smartcard/tpm2d sub-daemons.** `agent/call-scd.c`,
  `agent/call-tpm2d.c`, `divert-scd.c` are a second layer of process
  management inside the agent. Hardware support belongs behind
  PKCS#11 (p11-kit, OpenSC) for tam-ring, not in a new sub-daemon.
- **GPL-3.0-or-later code.** Reading is fine; copying code into
  tam-ring is not compatible with tam-ring's licensing. Ideas only.
- **SSH emulation (`GPG_TTY`, `ssh-agent` replacement mode).**
  Useful, but it makes gpg-agent a second ssh-agent to discover and
  debug. tam-ring delegates to ssh-agent itself or not at all.

## Where to look

- `agent/cache.c`: cache entries, TTLs, locking.
- `agent/gpg-agent.c`: options (`max-cache-ttl` family), socket setup.
- `agent/call-pinentry.c`: the pinentry seam P09 implements against.
- `agent/command.c`, `agent/command-ssh.c`: Assuan commands served.
- `doc/gpg-agent.texi`: the documented protocol and options.
