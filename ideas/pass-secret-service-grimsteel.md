# Ideas from pass-secret-service (grimsteel)

Checked against the source: pass-secret-service 0.7.2 (Cargo.toml;
git tag v0.7.2), commit ee48519 (2026-12-10), read 2026-12-19.

## What it is

- **Project:** grimsteel (<https://github.com/grimsteel/pass-secret-service>).
- **Language and license:** Rust. LICENSE is the GPLv3 text, but no
  "or later"/only grant, SPDX identifier, or Cargo `license` field was
  found — the CSV's GPL-3.0-only vs or-later conflict is **unresolved**
  from primary sources; do not reuse code until the author clarifies.
- **Scope:** org.freedesktop.secrets provider backed by pass format
  files under ~/.password-store/secret-service, encrypted with GPG by
  shelling to `gpg` (src/pass.rs). Pure-Rust D-Bus (zbus), no native
  deps to build. 22 tracked files.
- **Status:** active; AUR 0.7.x, prebuilt x86_64 binaries.

## Ideas worth taking

- **pass store as the vault: secrets are ordinary .gpg files a user can
  already inspect, sync and back up with pass tooling** (README; src/pass.rs
  read_password/write_password via `gpg` subprocess, recipients from the
  nearest .gpg-id). consider (P02, P05). tam-ring already plans a gpg
  backend (P02); grimsteel proves the pass directory layout works as a
  Secret Service backend. Format choice remains Fred's open question.
- **Attributes stored alongside, explicitly unencrypted** (README:
  "Attributes are not encrypted"; secret_store/mod.rs read_secret_attrs).
  adopt (P01, P02) as honesty pattern: tam-ring's record format must
  state which fields are plaintext (account label, provider name) in
  the same blunt sentence.
- **Access notification with caller identity** (`-n/--notify-on-access`:
  desktop notification naming label, app, PID, UID on every read;
  src/dbus_server/item.rs send_access_notification, SecretAccessor).
  consider (P06). tam-ring hooks (P06) can carry the same fields; the
  PID/UID capture at the D-Bus boundary is the transferable trick.
- **`last-accessor` audit subcommand** (in-memory last reader per secret:
  user, program, PID, timestamp; src/cli.rs, item.rs last_access).
  consider (P06). Cheap audit story without a log daemon.
- **Collection lock forgets the gpg-agent cached passphrase**
  (`-f/--forget-password-on-lock`; pass.rs gpg_forget_cached_password
  via gpg-connect-agent clear_passphrase by keygrip). consider (P06, P09).
  Locking that does not also evict the agent cache is theatre; grimsteel
  closes that hole explicitly.
- **Can-prompt threading**: read_password(path, can_prompt) keeps GPG from
  prompting when the D-Bus Prompt flow owns interaction (pass.rs).
  adopt (P09) as a rule: exactly one prompter per operation.

## Things to avoid

- **Unresolved licence grant** (above): GPLv3 text with no only/or-later
  statement. Ideas may be taken; code may not, yet.
- **Attributes in plain sight without graduate warning UI**: by design
  here, but tam-ring must not let users store secrets in attributes by
  accident (see `slugify` path naming in secret_store/mod.rs — labels
  become filenames).
- **The Rust/zbus toolchain** for tam-ring (C17 + libtam).

## Where to look

- `src/pass.rs`: GPG subprocess, .gpg-id walk, agent-cache forgetting.
- `src/secret_store/mod.rs`, `redb.rs`: storage trait over pass files.
- `src/dbus_server/item.rs`: access notification, last-accessor, sessions.
- `src/cli.rs`: run-service / last-accessor CLI and flags.
- `README.md`: notify-on-access and last-accessor documented behaviour.
