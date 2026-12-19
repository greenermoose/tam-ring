# Ideas from gnome-keyring

Checked against the source: gnome-keyring 51.0 (meson.build version
'51.0'), commit a353b46 (2026-12-09), read 2026-12-19. Deep read:
daemon/dbus Secret Service, pkcs11/secret-store, pam module.

## What it is

- **Project:** GNOME Keyring daemon, by the GNOME project
  (<https://gitlab.gnome.org/GNOME/gnome-keyring>); current listed
  maintainers include Niels De Graef and Daiki Ueno (gnome-keyring.doap).
- **Language and license:** C. Licence varies by file: the tree ships
  COPYING (GPL Version 2) and COPYING.LIB (LGPL 2.1); sampled daemon
  files grant LGPL-2.1-or-later (e.g. daemon/dbus/gkd-secret-service.c
  header). Exact only/or-later split per component is unresolved below.
- **Scope:** session daemon owning org.freedesktop.secrets: multiple
  named keyrings plus a never-on-disk session keyring (README), a
  PKCS#11 secret store, an SSH agent, a Secret portal backend, and a
  PAM module that unlocks the login keyring with the login password.
  648 tracked files; glib >= 2.80.
- **Status:** active upstream; the long-standing default provider on
  GNOME desktops.

## Ideas worth taking

- **Collections are separate keyrings, each with its own password, plus
  a session keyring that is never written to disk.** consider (P05).
  The README states this directly. tam-ring has no collection model
  yet, and whether it should own org.freedesktop.secrets at all is
  Fred's open question, so this stays a consideration, not an adopt.
- **Aliases for the default collection (`default`, `login`, `session`).**
  consider (P05). libsecret clients search by alias; replicating the
  alias names costs nothing if tam-ring ever provides the service.
  Implementation: daemon/dbus/gkd-secret-service.c (ReadAlias/SetAlias
  side) and pkcs11/secret-store/gkm-secret-collection.c.
- **Attributes are searchable without decrypting secrets.** adopt (P02,
  P05) in spirit: tam-ring's record lookup by account label already
  avoids touching other records. gnome-keyring stores an MD5 string
  hash / int hash per attribute (pkcs11/secret-store/file-format.txt),
  and oo7 inherited this; note plain attribute names and values in the
  old binary format are hashed, not encrypted.
- **A separate prompter process for unlock/confirmation, reached over
  D-Bus Prompt objects.** consider (P07, P09). Files:
  daemon/dbus/gkd-secret-prompt.c, gkd-secret-unlock.c, gkd-secret-lock.c.
  The daemon never draws UI itself, which matches tam-ring's P09
  pinentry/askpass split; the exact unlock model is Fred's open question.
- **Lock on idle / lock timeout stored per keyring.** consider (P06).
  file-format.txt records flags (lock_on_idle) and lock_timeout in the
  keyring header; daemon/login/gkd-login*.c handles login-keyring
  interaction. Cheap to mirror as config if tam-ring holds secrets in
  memory at all — its current on-demand model mostly does not.
- **PAM unlock of the login keyring with the login password (tam-gated).**
  consider (P08). pam/gkr-pam-module.c / gkr-pam-client.c. On Tamlinux
  this belongs with the console/polkit agent phases, not the core.

## Things to avoid

- **Bundling three daemons in one project** (Secret Service, PKCS#11
  ssh-agent, portal). tam-ring is one on-demand command; take the
  Secret Service ideas only.
- **The legacy binary keyring format** (file-format.txt: 8-byte salt,
  MD5 hashes, AES-CBC with the same key for HMAC). oo7 already reuses
  libsecret's newer file format; tam-ring must not adopt the old format.
- **Assuming a GNOME prompter exists.** On Tamlinux there is no
  gnome-shell prompt; a Prompt object with no prompter must fail
  clearly, not hang (see oo7's mock prompters for the test pattern).
- **Per-collection ACLs of pathname/display name** (file-format.txt acl
  entries). Unconfined same-user apps can read any secret anyway; the
  honest model is same-user trust, stated plainly.

## Where to look

- `daemon/dbus/gkd-secret-service.c`, `gkd-secret-session.c`,
  `gkd-secret-prompt.c`, `gkd-secret-unlock.c`: the D-Bus surface.
- `pkcs11/secret-store/file-format.txt` and `gkm-secret-binary.c`,
  `gkm-secret-textual.c`: on-disk format, encrypted and plain variants.
- `daemon/login/gkd-login*.c` and `pam/gkr-pam-module.c`: login unlock.
- `daemon/ssh-agent/`: only to confirm scope to exclude.
