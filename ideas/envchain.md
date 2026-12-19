# Ideas from envchain

Checked against the source: sorah/envchain master, commit d244e6a,
version 1.1.0, files `envchain.c` and `README.md`, read 2026-12-19.

## What it is

- **Project:** envchain, by Sorah Fukumori (<https://github.com/sorah/envchain>).
- **Language and license:** C (with readline and libsecret on
  Linux; macOS Keychain backend also supported). MIT (LICENSE and
  `envchain.c` header verified: Copyright (c) 2014/2024 Shota/Sorah
  Fukumori), confirming the CSV licence.
- **Scope:** namespaced environment secrets in the OS keyring.
  `envchain --set <namespace> VAR...` prompts (masked with
  `--noecho`) and stores each variable as a keyring item;
  `envchain <namespace> <command>` injects only that namespace
  (comma-separated namespaces allowed) into the command. Items
  appear in the keyring GUI as `envchain-<NAMESPACE>`.

## Ideas worth taking

- **"Don't give any credentials implicitly!"** consider (P06 if an
  exec mode is planned). The README's stated philosophy: secrets are
  set "only when you called explicitly". This is the sharpest
  statement of the exec-injection rule in the whole survey — no
  shell-startup loading, no ambient session secrets. tam-ring should
  adopt the sentence as a design constraint for any `exec`-like
  feature; the feature itself has no P yet.
- **Small C tool, namespace = the unit of injection.** consider
  (P06/future exec). envchain is one C file plus a header, version
  1.1.0, slow-moving for a decade. It proves the exec idea does not
  need a daemon, a database or a framework: look up namespace,
  setenv, execvp. That size class fits Tamlinux's old-hardware
  floor (research-file lesson 7) better than chamber's Go/AWS bulk.
- **Namespace visible in the keyring GUI.** consider (P05). Items
  are named `envchain-<NAMESPACE>` with the variable appended, so a
  user browsing GNOME Keyring/KeePassXC can see what envchain owns
  and delete it there. tam-ring's P05.1 records should be equally
  recognisable (cf. docker-credential-secretservice's label).
- **Explicit passphrase-requirement toggle per item.** consider
  (P05). `--require-passphrase`/`--no-require-passphrase` rewrites
  the item's ACL so the keychain asks (or not) on each use. The
  tam-ring analogue — per-account "prompt every time" vs "session
  unlock" — is exactly Fred's open unlock-model question; envchain
  shows it can be a per-item property, not only a global mode.

## Things to avoid

- **Readline prompting on an inherited tty as the enrolment UX.**
  reject for tam-ring's own flow. `envchain --set` prompts in the
  calling terminal; tam-ring enrolment goes through its config +
  authorize flows (P01/P03), with prompts owned by the P07–P09
  agents. Borrow the store-and-inject shape, not the prompt.
- **macOS ACL assumptions leaking into the Linux design.** The
  `--require-passphrase` flag edits Keychain ACLs; on Linux the
  equivalent is Secret Service collection locking, which is
  all-or-nothing per collection. Do not promise per-item prompting
  on Linux that the backend cannot enforce — say what the backend
  actually does (cf. ideas/docker-credential-secretservice.md).
- **Env-only delivery without the caveat.** reject the silence, not
  the mechanism (see ideas/chamber.md). envchain's README does not
  warn that injected variables are readable by same-user processes;
  tam-ring's manual must.

## Where to look

- `envchain.c`: `--set`/`--unset`/`--list` handling, namespace
  item naming, the help text's `--require-passphrase` description.
- `envchain.h`: backend split (libsecret vs Security framework).
- `README.md`: the explicit-call philosophy and namespace examples.
