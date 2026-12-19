# Ideas from gcr-ssh-agent

Checked against the source: GNOME/gcr main, commit f54fba9
(2026-12-04), files `gcr/gcr-ssh-agent.c`,
`gcr/gcr-ssh-agent-service.c`, `gcr/gcr-ssh-agent-preload.c` and
`meson.build`, read 2026-12-19.

## What it is

- **Project:** gcr-ssh-agent, part of GNOME's gcr
  (<https://gitlab.gnome.org/GNOME/gcr>), split out of gnome-keyring
  (46+). Principal developer: the GNOME project.
- **Language and license:** C. **Unresolved conflict:** upstream
  `meson.build` declares `license: 'GPL2+'`, while distro metadata
  (and the CSV) record LGPL-2.1-or-later. Per-file headers were
  only spot-checked (`gcr-ssh-agent-service.c` credits gnome-keyring
  heritage). Do not copy code until this is resolved with upstream
  files; the design ideas below need no copying.
- **Scope:** a wrapper around OpenSSH's `ssh-agent`. It preloads/
  tracks `~/.ssh` private keys, advertises their public keys on its
  own agent socket, and on a sign request fetches the passphrase
  from the keyring (prompting via GUI askpass if needed), then asks
  the real ssh-agent to sign. It runs socket-activated under a
  systemd user unit at a stable `$XDG_RUNTIME_DIR/gcr/ssh` path.

## Ideas worth taking

- **Lazy unlock on first sign, not at startup.** consider (P02/P09;
  unlock model is Fred's open question). gcr does not demand the
  passphrase when the service starts; the keyring is consulted when
  a sign request actually arrives. tam-ring's GPG backend (P02)
  already benefits from gpg-agent's version of this; for tam-ring's
  own store the same shape — decrypt on first use, cache briefly,
  forget — is the leading candidate whenever Fred decides the
  unlock model. Flagged "consider" precisely because that decision
  is open.
- **Stable runtime socket + systemd socket activation.** consider
  (P07–P09). `gcr-ssh-agent-service.c` accepts activation fds
  (`sd_listen_fds`, `SD_LISTEN_FDS_START`) and serves a threaded
  socket service, so the daemon costs nothing until ssh-agent is
  first contacted. tam-ring's session services (P07 polkit agent
  already runs under systemd --user) should follow: activation on
  demand, one well-known `$XDG_RUNTIME_DIR` address, no per-shell
  env harvesting (contrast ideas/keychain.md).
- **Preload tracks the filesystem, hot-swaps keys.** consider (P06).
  `gcr-ssh-agent-preload.c` watches `~/.ssh` (file-added/removed/
  changed via a file tracker) so new keys appear without a restart.
  tam-ring analogue: config/account changes should take effect
  without a service restart dance — pizauth's `reload` idea
  (ideas/pizauth.md) in filesystem form.
- **Passphrase lives in the vault, prompt is a separate process.**
  adopt (in shape; P09). gcr's interaction object prompts through
  the desktop askpass rather than drawing UI inside the agent.
  tam-ring's P09 (`tam-ring-pinentry`/`tam-ring-askpass` as separate
  binaries, daemon never draws UI) is the same architecture; gcr is
  the working precedent to cite when Fred reviews P09.

## Things to avoid

- **Advertised-but-unusable keys.** reject. gcr's known failure
  mode: `ssh-add -l` lists keys gcr advertised from `~/.ssh`, but
  signing fails when the keyring passphrase is absent/wrong — the
  listing promises what the agent cannot do. tam-ring must never
  report an account/token as available (P05.2 `show`) when it
  cannot actually produce it; visible locked/unlocked state is a
  research-file requirement, and this is why.
- **Wrapping another agent adds a failure sandwich.** reject the
  shape for tam-ring's core. gcr → ssh-agent → keyring → prompt is
  four components deep before a signature; each hop can strand the
  user. tam-ring's helpers should talk to their store in one hop
  (file under lock, P02; or `secret-tool`, P05.1).
- **GUI-only prompting.** gcr's askpass assumes a desktop session.
  Tamlinux runs VTs and SSH (P08); tam-ring prompts must degrade to
  `tam_tty` console input (P08/P09 fallback) rather than fail.

## Where to look

- `gcr/gcr-ssh-agent.c`: `--base-dir` entry point, preload+service
  wiring.
- `gcr/gcr-ssh-agent-service.c`: socket activation
  (`sd_listen_fds`), threaded socket service, real-agent reconnect.
- `gcr/gcr-ssh-agent-preload.c`: `~/.ssh` file tracking, key
  advertisement.
- `meson.build`: the `license: 'GPL2+'` declaration behind the
  licence conflict above.
