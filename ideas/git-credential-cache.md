# Ideas from git-credential-cache

Checked against the source: git.git master, commit 2b8f67c,
`builtin/credential-cache.c` and
`Documentation/git-credential-cache.adoc`, read 2026-12-19.

## What it is

- **Project:** git-credential-cache, part of the Git project
  (<https://github.com/git/git>).
- **Language and license:** C. GPL-2.0-only (Git tree `COPYING`;
  per-file headers in the builtin files were not separately audited).
- **Scope:** an in-memory credential cache. A small daemon holds
  credentials only in RAM, reached over a Unix socket
  (`$XDG_CACHE_HOME/git/credential/socket` by default), forgotten
  after `--timeout` seconds (default 900) or when the daemon dies.
  Nothing is written to disk.

## Ideas worth taking

- **Time-boxed, memory-only caching as a named mode.** consider
  (P02/P06). The docs state plainly: "forgotten after the cache
  timeout... forgotten sooner if the cache-daemon dies, for example
  if the system restarts", and warn the helper is "inherently
  unsuitable for persistent storage of personal access tokens".
  tam-ring's unlock model is Fred's open question; a session-cache
  mode (tokens kept decrypted only for a bounded window) is the
  safer default to offer alongside the encrypted store, explicitly
  labelled as per-session.
- **User-controlled expiry at the call site.** consider (P04). The
  timeout travels in the helper invocation
  (`git config credential.helper 'cache --timeout=3600'`), so the
  caller chooses the lifetime per use, not a global daemon setting.
  For tam-ring that maps to a per-call option, not a config default
  silently extended by a long-running daemon.
- **An explicit `exit` action.** consider (P06). `git
  credential-cache exit` drops everything early. tam-ring needs the
  same cheap, obvious "forget now" path whatever the unlock model;
  P06's `revoke` discussion is the natural home.
- **Socket restricted by filesystem permissions, in the runtime
  dir.** consider (P02). The socket lives under the XDG cache dir
  (overridable with `--socket`, absolute path required) and is
  user-only. Same placement instinct tam-ring needs for any
  session-scoped state; never a fixed `/tmp` path.

## Things to avoid

- **A resident daemon for a few lookups.** tam-ring's model is
  one-shot calls under a lock file (ideas/oama.md); a cache daemon
  adds supervision, a socket protocol and a process that outlives
  its need. Borrow the *mode*, not the daemon shape.
- **Cache as the only store.** Long-lived tokens (PATs, refresh
  tokens) silently evaporate at timeout or restart, causing
  mysterious re-prompts. tam-ring must not let a memory-only mode
  masquerade as persistence; the cache docs' warning is the model
  for how loudly to say so.
- **Restart-on-network-filesystem surprises.** The docs note the
  socket may need moving off NFS home directories. tam-ring state
  already lives in `$XDG_STATE_HOME` (P01); do not add a second,
  differently-placed runtime socket without a reason.

## Where to look

- `Documentation/git-credential-cache.adoc`: timeout, socket path,
  `exit`, the PAT warning.
- `builtin/credential-cache.c`: the client side (`get`/`store`/
  `erase`/`exit` over the socket).
- `Documentation/gitcredentials.txt`: how Git composes helpers.
