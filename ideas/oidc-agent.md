# Ideas from oidc-agent

Checked against the source: oidc-agent, prerel branch commit f8c15e7
(2026-11-13), read 2026-12-19.

## What it is

- **Project:** oidc-agent, by Gabriel Zachmann and the Karlsruhe
  Institute of Technology (indigo-dc)
  (<https://github.com/indigo-dc/oidc-agent>).
- **Language and license:** C. Root `LICENSE` is MIT (verified
  2026-12-19); the CSV notes some bundled files carry ISC/LGPL/GPL as
  packaged, which I did not enumerate per-file.
- **Scope:** an `ssh-agent`-shaped daemon (`oidc-agent`, started with
  `oidc-agent-service start` and located by environment variables) plus
  `oidc-gen` (register an account), `oidc-add` (load/remove a loaded
  account), `oidc-token` (print an access token for scripts) and
  `liboidc-agent` (`src/api/`) for applications. Authorization-code and
  device flows are both supported.

## Ideas worth taking

- **Small client verbs over one agent.** consider (P04, P05). The
  daemon holds accounts loaded concurrently; `oidc-token <shortname>`
  asks it on demand and it auto-loads a configured account if not
  already loaded (README "Obtaining an access token"). Whether
  tam-ring has any daemon at all is Fred's open bus/socket question,
  so the shape is consider, not adopt.
- **`oidc-token` output modes for scripts.** consider (P04).
  `src/oidc-token/oidc-token_options.c` offers combined output
  (`-o -i -e`: token, id token claims, expiry) in one call instead of
  three round trips.
- **Device flow as a first-class `--flow=device` option.**
  adopt (P05). `src/oidc-agent/oidc/flows/device.c` and
  `device_code.c` (verification URI, interval, expiry) are the
  browserless path tam-ring already plans.
- **Password-encrypted on-disk database, prompt kept separate.**
  consider (P02). `src/utils/crypt/` (own format in `crypt.c`:
  salt/nonce/MAC lines, key derivation) backs `src/utils/db/file_db.c`,
  and a separate `oidc-prompt` program does prompting. The separation
  is the lesson; the home-grown format is not (vault format is Fred's
  open question).
- **Multiple accounts loaded at once, named by shortname.**
  adopt (P01, P04). Loading/removing one account (`oidc-add`) does not
  disturb the others; neighbour accounts are the norm for mail.
- **Provider presets via `oidc-gen`.** adopt (P04), as with oama's
  presets: the one-time setup command learns the provider, daily use
  does not repeat it.

## Things to avoid

- **Environment-variable agent discovery plus `eval`.**
  `eval \`oidc-agent-service start\`` and `OIDC_AGENT_*` variables are
  the ssh-agent pattern; a stale variable points at a dead socket.
  tam-ring decides discovery deliberately (open question), not by
  inheritance.
- **A crypto format of its own.** `crypt.c` invents versioned lines,
  key derivation and MAC handling. tam-ring must not invent vault
  crypto; it calls gpg/secret-tool or an agreed format (open
  question).
- **Auto-loading accounts silently on first token request** without
  telling the user which identity was used. tam-ring shows account
  and expiry (research lesson 3).
- **The C library surface as the primary contract.** `src/api/`
  (`tokens.c`, `accounts.c`) commits tam-ring to ABI stability it
  does not need; a command and a socket/file contract are cheaper.

## Where to look

- `src/oidc-agent/oidc/flows/code.c`, `flows/device.c`: the two flows.
- `src/oidc-token/`: script-facing client and its output modes.
- `src/utils/crypt/crypt.c`, `src/utils/db/file_db.c`: storage format
  and prompting split.
- `src/oidc-agent/oidcp/` (`config_updater.c`, `proxy_handler.c`):
  daemon-side account and proxy handling.
- `README.md`: quickstart, `oidc-gen`/`oidc-add`/`oidc-token` flow.
