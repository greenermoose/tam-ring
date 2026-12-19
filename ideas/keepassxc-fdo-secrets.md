# Ideas from KeePassXC FdoSecrets

Checked against the source: KeePassXC 2.8.0 (CMakeLists.txt
KEEPASSXC_VERSION 2.8.0), commit ba97817 (2026-12-15), read 2026-12-19.
Sparse tree: src/fdosecrets, docs/topics/SecretService.adoc.

## What it is

- **Project:** KeePassXC Team (<https://github.com/keepassxreboot/keepassxc>);
  the FdoSecrets plugin header credits Aetf (2018) in
  src/fdosecrets/objects/Service.h.
- **Language and license:** C++ (Qt). GPL-2 or GPL-3 per COPYING
  ("either version 2 or (at your option) version 3"); third-party files
  carry their own terms — verified from COPYING, resolving the CSV row.
- **Scope:** not a daemon of its own: while the KeePassXC GUI runs, it
  registers on org.freedesktop.secrets and exposes one opted-in group
  of an opened KDBX database as a Secret Service collection. One
  collection per open database tab; entries become items.
- **Status:** active, shipped in KeePassXC 2.8.x.

## Ideas worth taking

- **Opt-in exposure by group, per database.** adopt (P05) as interop
  behaviour: only entries under a user-chosen group (and subgroups) are
  visible on D-Bus (README.md, docs/topics/SecretService.adoc). If
  tam-ring ever provides or proxies a vault, "nothing is exposed until
  a named group is exposed" is the right default.
- **Locked database still registers its collection, empty until unlock.**
  consider (P05). README signal table: collection created on tab open,
  repopulated on unlock/exposure change, deleted when exposure is none.
  Clients see a stable object path whose contents follow vault state.
- **Per-entry access confirmation dialog and retrieval notification,
  both configurable, with the dialog keyed to the requesting process.**
  consider (P07, P09). widgets/AccessControlDialog.* and
  FdoSecretsPlugin::emitRequestShowNotification. The docs warn honestly
  that secret-tool gets a new PID per run, so confirmation fires every
  time — tam-ring's hooks (P06) should learn from that ergonomics trap.
- **Attributes mapped from vault fields: Title, UserName, URL, Notes,
  TOTP, plus all non-protected custom attributes** (README table).
  consider (P05). Protected (encrypted-in-vault) custom attributes are
  deliberately not exposed as searchable attributes.
- **Notice when another provider already owns the bus name, and a
  documented snippet to replace the dbus-1 service file** (SecretService.adoc).
  adopt (P05) as coexistence hygiene: only one provider at a time, say
  so plainly, never fight silently for the name.

## Things to avoid

- **Provider lifetime tied to a GUI app being open.** Close KeePassXC
  and the keyring vanishes; background apps lose their secrets. tam-ring
  is on-demand per call, so it must not copy this lifetime.
- **Qt/KDBX as a tam-ring dependency.** Study the exposure model, not
  the vault format; vault format is Fred's open question.
- **Confirm-before-every-access as default UX** — unusable with
  short-lived helpers like secret-tool, per KeePassXC's own docs.

## Where to look

- `src/fdosecrets/README.md`: attribute table and collection lifecycle.
- `docs/topics/SecretService.adoc`: user-facing enable/expose flow.
- `src/fdosecrets/objects/Service.cpp`, `Collection.cpp`, `Item.cpp`,
  `Prompt.cpp`, `SessionCipher.cpp`: the D-Bus implementation.
- `src/fdosecrets/FdoSecretsSettings.*` and `widgets/`: settings and dialogs.
- `COPYING`: the GPL-2-or-GPL-3 grant and third-party exceptions.
