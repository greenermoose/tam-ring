# Ideas from ssh-agent

Checked against the source: OpenSSH 10.6 portable, commit a4a712b
(`version.h`: `OpenSSH_10.6`), read 2026-12-19. Licence is resolved
as far as upstream resolves it: the `LICENCE` file says all
components are under a BSD licence "or a licence more free than
that" with per-file notices (ssh-agent.c is Tatu Ylonen's permissive
grant plus BSD-3-style for later parts) — there is no single SPDX
identifier, matching the CSV's "mixed" note.

## What it is

- **Project:** ssh-agent, part of OpenSSH by the OpenBSD/OpenSSH
  project (<https://github.com/openssh/openssh-portable>, upstream
  at openssh.com).
- **Language and license:** C, BSD-style per-file notices (see header).
- **Scope:** a per-user daemon that holds decrypted private keys in
  memory and signs challenges for ssh clients over a Unix-domain
  socket (`$SSH_AUTH_SOCK`, default under `$XDG_RUNTIME_DIR/ssh-*`).
  Keys are added with `ssh-add` with optional lifetime, confirm
  before use, and destination constraints. The wire format is
  documented in `PROTOCOL.agent`.

## Ideas worth taking

- **Sign without exposing the key.** consider (P05). The transferable
  shape for tam-ring: a caller asks for an operation, never receives
  the secret. tam-ring's `access` already prints access tokens to
  the calling mail tool, which is the opposite exposure; an
  agent-shaped variant is Fred's open bus/socket question, so
  consider, not adopt.
- **Per-key lifetime at load time.** adopt as a policy shape (P06).
  `ssh-add -t` sets expiry when the key enters the agent
  (`lifetime` in `ssh-agent.c`); nothing is refreshed silently
  forever. tam-ring's `refresh_before_expiry` is the OAuth analogue.
- **Confirm-before-use flag.** consider (P06, P09). `confirm_key()`
  in `ssh-agent.c` asks the user on every signature for flagged
  keys. If tam-ring ever serves secrets to callers, a per-account
  "ask me" flag is this idea; it needs a prompt path (P09) first.
- **Destination constraints for forwarded agents.** consider (P06).
  An identity can be restricted to named hosts/keys
  (`SSH_AGENT_CONSTRAIN_DESTINATION`, checked in `ssh-agent.c`
  around `check_dest`); a forwarded agent then cannot be abused
  against other hosts. The analogue is scoping which local caller
  may use which account.
- **Protocol documented separately from code.** adopt (P06). 
  `PROTOCOL.agent` is short enough to implement against without
  reading 2,000 lines of C. Any future tam-ring agent protocol
  should ship the same way.

## Things to avoid

- **Same-user socket trust as the whole model.** Anyone who can
  connect to the socket can sign extensions; confirm flags are the
  only mitigation. tam-ring must not treat socket access as proof
  of user intent for token release without Fred deciding that.
- **Keys living only in memory.** Reboot or daemon death loses every
  loaded key and the passphrase must be re-entered. tam-ring stores
  encrypted on disk (P02) precisely to avoid this.
- **Askpass sprawl.** `SSH_ASKPASS` forks an external prompter with
  loose semantics (`ssh-agent.1`); P09 replaces this with one native
  prompt path rather than inheriting every caller's expectations.
- **PKCS#11 provider loading inside the agent (`ssh-add -s`).** It
  works, but delegates the trust question to a `.so`. p11-kit
  discovery (p11-kit.md) is the cleaner layer for tam-ring if
  hardware keys arrive.

## Where to look

- `ssh-agent.c`: identities, `confirm_key()`, destination constraints,
  lifetime handling.
- `PROTOCOL.agent`: the wire protocol in full.
- `ssh-agent.1`, `ssh-add.1`: lifetime/confirm flags as documented.
- `version.h`: version examined.
