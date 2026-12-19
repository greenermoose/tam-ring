# Ideas from Linux-PAM

Checked against the source: Linux-PAM v1.7.4, commit 5179235
(2026-12-08), read 2026-12-19. Licence read in the root `COPYING`;
source read in `libpam/pam_dispatch.c` and
`modules/pam_unix/pam_unix_auth.c`. Per-module licence flags are only
partly resolved (see below).

## What it is

- **Project:** Linux-PAM, from Andrew Morgan and the Linux-PAM team
  (<https://github.com/linux-pam/linux-pam>).
- **Language and license:** C. The root `COPYING` grants the release
  under BSD-style terms *or*, alternatively, the GNU GPL (the file
  says the GPL applies "INSTEAD OF" the BSD restrictions). Individual
  modules carry their own flags; some are GPL-2.0-or-later. Which
  modules are which was **not** fully resolved for this note — treat
  any code reuse as unresolved until the module's own header is read.
- **Scope:** pluggable authentication. Each service (`login`, `sudo`,
  `sshd`, …) has a stack in `/etc/pam.d/` of modules across four
  phases — auth, account, password, session — so authentication
  policy changes by editing config, not by recompiling programs.
- **Status:** active; latest release v1.7.4 (2026-12-01).

## Ideas worth taking

- **Consume the stack; do not reimplement authentication.** adopt (P07, P08, P09).
  Programs call `pam_authenticate` and let the modules decide; the
  stack composition is config (`libpam/pam_dispatch.c` walks it,
  combining module results into an impression). tam-ring's agents
  (P07/P08) already follow this: prompt through the helper, let PAM
  judge. Any future tam-ring unlock that wants system factors
  (fingerprint, FIDO2) should likewise ride PAM modules rather than
  growing its own verifiers.
- **The session phase is the login hook.** consider (P02, P06).
  PAM's phase ordering (`pam_dispatch.c` dispatches per type, with
  its impression-combining rules around :178-310) gives a defined
  "user is now logged in" moment: `pam_systemd` opens the session
  logind tracks, and session modules are where a keyring gets
  unlocked at login. That moment is the natural trigger for a future
  tam-ring login-time unlock — but tam-ring's unlock model is
  Fred's open question, hence consider, and note the rootstock login
  flow is out of scope unless Fred brings it in.
- **Inspectable, per-service policy files.** consider (P01).
  `/etc/pam.d/<service>` is small, readable, and diffable; control
  flags (`required`, `sufficient`, `[success=ok …]`) compose modules
  without code. The transferable discipline for tam-ring's own
  config (P01): keep behaviour in a readable file, refuse ambiguity
  loudly (PAM's dispatch is famously subtle — see below), and never
  hide a security decision in code defaults.

## Things to avoid

- **Writing PAM modules as tam-ring's mechanism.** A tam-ring PAM
  module would put our code inside every login path on the machine —
  boot/login risk class (D156), and unnecessary: agents and helpers
  (P07-P09) reach the same user moments from user space.
- **Copying the control-flag subtleties.** `sufficient` short-circuits
  and impression combination in `pam_dispatch.c` are a standing
  source of misconfiguration. tam-ring's config validation (P01)
  should stay boring by contrast: one meaning per setting.
- **Assuming one licence for the tree.** The dual BSD/GPL `COPYING`
  is per-release, and modules differ. Read the header of any file
  before reuse; until then tam-ring takes ideas, not code.

## Where to look

- `libpam/pam_dispatch.c`: stack dispatch and result combination.
- `modules/pam_unix/pam_unix_auth.c`: `_unix_verify_password` (:171)
  and the `pam_sm_authenticate` entry — what a module actually does.
- `COPYING`: the dual licence grant; each module's own header for
  its flag.
- `doc/` and the `pam.d` examples in `modules/*/`: stack shape per
  service, including the session phase.
