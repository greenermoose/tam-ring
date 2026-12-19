# Ideas from passhole

Checked against the source: passhole 1.10.1 (`passhole/version.py`),
commit ec2ea65 (2026-09-18), read 2026-12-19.

## What it is

- **Project:** passhole, by Evan Widloski (Evidlo)
  (<https://github.com/Evidlo/passhole>).
- **Language and licence (verified):** Python 3, GPL-3.0 (`LICENSE`
  is the GPLv3 text; `passhole.py` header is Evidlo 2017).
  Resolves the CSV line. (Tamlinux rule: no Python in our repos —
  this is a reading note, not a dependency.)
- **Scope:** pass-style CLI over KeePass KDBX3/KDBX4 databases via
  pykeepass: `show`/`add`/`edit`/`type`/`grep`, TOTP, dmenu picking.

## Ideas worth taking

- **pass verbs over a foreign format.** consider. `show`, `insert`
  equivalents (`add`/`edit`), `generate`, path-as-address
  (`group/entry`) are passhole's whole pitch: users keep one mental
  model across two store formats. Which formats tam-ring supports is
  Fred's open format question; the verb parity is the idea.
- **Temporary unlock caching with an explicit timeout.** consider
  (unlock model — Fred's open question). `open_database` in
  `passhole/passhole/passhole.py` reuses a `pykeepass_cache` daemon
  entry for `cache_timeout` (default 600s, `--no-cache` to bypass)
  and `kill`/`restart` commands drop it. This is the gpg-agent-style
  "unlock once, relock on a timer" model, made visible in the CLI.
  tam-ring's P02 gpg store gets this from gpg-agent for free; a KDBX
  store would need its own version of exactly this.
- **Password prompt adapts to the terminal.** consider (P08/P09).
  `prompt_open` uses `getpass` on a tty and `zenity --password`
  otherwise, and `-` reads the password from stdin
  (`log.debug("Reading password from stdin")`, password redacted in
  logs). tam-ring's P09 `tam-ring-pinentry` covers the GUI case;
  the stdin case is the scriptable fallback.
- **dmenu-like program is a parameter (`--prog`, default `dmenu`).**
  consider (P07). `type_entries` builds the candidate list, pipes it
  to whatever `$PROG` is, and types the result — the picker is
  replaceable without touching the store code.
- **TOTP stored as a normal entry field (`otp`), normalised on edit**
  (`parse_totp`, `edit` at line 1056: `parse_otp(...).provisioning_uri()`).
  consider (P04). Seeds live in the encrypted store; the URI is
  canonicalised on write so readers stay simple.

## Things to avoid

- **A cache daemon holding the decrypted database in memory**
  (`pykeepass_cache`). It is convenient and it is also a long-lived
  plaintext copy; the 600s default and `kill` are mitigations, not
  elimination. If tam-ring caches an unlock, the cache's lifetime and
  kill switch are design decisions for Fred, not defaults to inherit.
- **`xdotool`/pynput typing of secrets** (`type_string`, `call_xdotool`).
  Same Wayland objection as rofi-pass.
- **Python + pykeepass as a runtime dependency** for a Tamlinux tool.
  Read it for the CLI shape; do not ship it.
- **Debug logging one typo away from printing the password** — the
  code redacts carefully, which shows how easy it is to get wrong.

## Where to look

- `passhole/passhole/passhole.py`: `open_database`/`prompt_open`
  (306ff), `type_entries` (603), `parse_totp` (99), `main` (1294).
- `passhole/version.py`, `CHANGELOG.rst`, `README.rst`: version and
  format claims.
