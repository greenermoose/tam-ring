# Ideas from Secrets (GNOME Secrets / gsecrets)

Checked against the source: Secrets 14.2 (`meson.build` version),
commit 7bc90fc (2026-12-06), read 2026-12-19. The tree's code lives
in `gsecrets/`, not `src/`.

## What it is

- **Project:** Secrets, Falk Alexander and contributors
  (<https://gitlab.gnome.org/World/secrets>, app id in the
  `dev`/`World` namespace — CSV principal developer stands).
- **Language and licence (verified):** Python (GTK4/libadwaita via
  PyGObject), GPL-3.0 (`LICENSE` is the GPLv3 text, read in-tree).
  Resolves the CSV's secondary-only flag.
- **Scope:** a GNOME-native single-vault GUI over KeePass databases
  via pykeepass (`meson.build`: pykeepass>=4.2.0, pyotp>=2.4.0).

## Ideas worth taking

- **Unlock in a worker thread, cancel cleanly.** consider (P09).
  `gsecrets/database_manager.py::unlock_async` runs pykeepass open
  via `Gio.Task.run_in_thread`; a slow KDF never freezes the prompt.
  tam-ring's pinentry (P09) must likewise stay responsive/cancellable
  while a KDF or agent call is in flight.
- **Quick unlock as a remembered method, fingerprint optional.**
  consider (P08/P09) — unlock model is Fred's question. `config_manager.py`
  keys `quick-unlock`, `fingerprint-quick-unlock`,
  `remember-unlock-method` separated from the database password
  itself: the cheap door is a distinct, revocable setting, not a
  weaker master password.
- **Auto-lock timer restarted on use.** consider (P06/P07).
  `unlocked_database.py::start_database_lock_timer()` is re-armed
  from entry actions (e.g. `entry_page.py` copy handlers), so the
  timer measures idle time, not session age.
- **Non-atomic save worked around explicitly.**
  adopt (P02 principle). `database_manager.py` (around line 201)
  notes "pykeepass save is not atomic" and guards the write. The
  lesson transfers directly: tam-ring's store writes already need
  write-temp-then-rename under lock (oama.md's failure is the
  counter-example); Secrets shows the workaround shape.
- **Attachment warnings before import** (`attachment_warning_dialog.py`,
  `attachment_delete_dialog.py`). consider (P06). Large/risky binary
  attachments get an explicit user decision, not silent storage.

## Things to avoid

- **Python/GTK as the unlock path's runtime.** pykeepass in-process
  means the prompt and the vault share a fate (a hung/frozen GUI
  holds the plaintext). tam-ring's P09 splits prompt from store.
- **pykeepass save semantics inherited blindly** for any file we
  write: partial-write corruption is the failure mode above.
- **GNOME-only assumptions** (libadwaita, GSettings schemas,
  flatpak-first). Tamlinux is tam-pane, not GNOME; read for the
  unlock UX, not the toolkit.

## Where to look

- `gsecrets/database_manager.py`: `unlock_async`, save guard.
- `gsecrets/{unlock_database,unlocked_database,config_manager}.py`:
  quick-unlock, lock timer.
- `gsecrets/provider/`, `meson.build` (version/deps), `LICENSE`.
