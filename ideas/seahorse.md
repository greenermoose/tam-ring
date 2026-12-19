# Ideas from Seahorse

Checked against the source: Seahorse 52.alpha (`meson.build`
version), commit 82216a6 (2026-12-09), read 2026-12-19.

## What it is

- **Project:** Seahorse (GNOME Passwords and Keys), GNOME
  contributors (<https://gitlab.gnome.org/GNOME/seahorse>).
- **Language and licence (resolved):** Vala + C, GPL-2.0-or-later.
  `COPYING` is the GPLv2 text and `meson.build` declares
  `license: 'GPL-2.0-or-later'` — that resolves the CSV's
  exact-variant "partial".
- **Scope:** one GUI over three backends: Secret Service keyrings
  (`gkr/`, via libsecret/GCR), OpenPGP keys via GPGME (`pgp/`), and
  SSH keys (`ssh/`), plus PKCS#11 (`pkcs11/`).

## Ideas worth taking

- **One visible place for passwords, GPG keys and SSH keys.**
  consider (P05/P07). `src/key-manager.vala` presents all three
  backends in one list; users' mental model is "my keys", not three
  daemons. tam-ring should interoperate (Secret Service via
  `secret-tool`, P05) rather than silo its tokens where Seahorse
  users cannot see them. Bus ownership is Fred's open question.
- **The prompt is a separate component (GCR).** adopt (P09,
  already the plan's shape). Seahorse depends on `gcr-4`
  (`meson.build`) for unlock prompts and system trust; the prompt
  service is distinct from the keyring GUI. tam-ring-pinentry/askpass
  (P09) is the same split, natively drawn.
- **Backend as a module with a common item model.** consider (P05).
  `gkr/gkr-backend.vala`, `pgp/seahorse-pgp`, `ssh/` each implement
  the same "backend/item" shape (`libseahorse/`). If tam-ring ever
  fronts more than one store (GPG file, Secret Service), this is the
  proven shape — and the cost: three backends to keep honest.
- **Search-provider integration** (`src/search-provider.vala`,
  `org.gnome.ShellSearchProvider2.xml`). consider (P07). Secrets
  discoverable from the shell search, contents never exposed.
  A tam-pane picker is the Tamlinux analogue.
- **Visible locked state per keyring.** consider (P06). Seahorse
  rows show locked/unlocked per collection; the research file's
  gcr anti-pattern (listed-but-can't-sign) is the failure to avoid:
  state must be truthful, not decorative.

## Things to avoid

- **Vala/GTK4/libadwaita as a dependency chain** for a prompt tool.
  tam-ring's P07/P09 are zero-GTK by decision; Seahorse is the
  counter-example that forced the decision (D287 retired the GNOME
  stack here).
- **Being only a client.** Seahorse manages keyrings owned by
  gnome-keyring; it is not a Secret Service provider. tam-ring
  deciding to *be* the provider (P05 backend) is a different job
  from managing someone else's — do not conflate the two.
- **Accepting only gpg 2.4/2.5** (`accepted_gpg_versions` in
  `meson.build`): version pinning by substring is brittle; tam-ring
  should feature-detect the `gpg` it calls.

## Where to look

- `meson.build` (version, licence, deps), `COPYING`.
- `gkr/` (Secret Service), `pgp/` (GPGME), `ssh/`, `pkcs11/`.
- `src/{key-manager,search-provider}.vala`: unified view, prompt use.
