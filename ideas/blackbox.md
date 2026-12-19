# Ideas from BlackBox

Checked against the source: StackExchange/blackbox commit 41e4234
(2025-11-05), read 2026-12-19. `README.md` line 4 and `LICENSE.txt`
read: banner "THIS PROJECT IS ABANDONED. DO NOT USE." and MIT licence
(CSV confirmed). Note the repo also contains an experimental Go v2
rewrite (`cmd/blackbox`, `binv2/`) under the same abandoned banner —
recent commits do not revive it.

## What it is

- **Project:** BlackBox, by Stack Exchange (Tom Limoncelli et al.).
- **Language and license:** Bash (v1, `bin/`), Go (experimental v2),
  MIT.
- **Scope:** a simple wrapper around `gpg`: register a file, and only
  its `.gpg` twin is committed, encrypted to every admin key listed
  in `blackbox-admins.txt`. Commands cover enroll/deregister, edit,
  view/cat, decrypt-all/postdeploy, shred, list admins/files, across
  git, Mercurial, SVN and Perforce. Explicitly aimed at one tiny file
  (the key to a real vault), not at being a vault.

## Ideas worth taking

- **An admins file as the recipient list.** consider (P06, historical).
  `blackbox-admins.txt` (`BB_ADMINS_FILE` in `bin/_blackbox_common.sh`)
  is human-editable, diffable, and the single source for "who can
  decrypt": `encrypt_file()` builds one `-r <key>` per line. If
  tam-ring backups ever gain a second recipient, a plain text list
  like this beats a config maze.
- **Separate encrypted twin, obvious at a glance.** consider (P06).
  `get_encrypted_filename()` maps `secret` → `secret.gpg`; the repo
  shows ciphertext files, never gaps. Same graceful-degradation
  instinct as git-crypt/transcrypt, achieved with suffixes instead of
  filters — arguably clearer for a manual workflow.
- **shred the plaintext on the way out.** consider (P06).
  `blackbox_shred_all_files` exists because decrypted working copies
  are the weak point. tam-ring's per-call decrypt-and-exit (P02/P04)
  avoids the pile-up, but the reminder stands for any export path.
- **Postdeploy decrypt for production.** consider (P04). `blackbox_postdeploy`
  forces `PATH=/usr/bin:/bin`, decrypts only new/changed files, and
  can chgrp results — a small, paranoid deployment pattern. The
  `PATH` hardening is worth copying wherever tam-ring shells out.

## Things to avoid

- **Using it.** The project's own banner says do not, and lists
  alternatives. Abandoned security tooling rots quietly: gpg-agent
  checks (`gpg_agent_version_check`), `secring.gpg` keyrings, and
  SVN/Perforce branches are exactly the parts that break first.
- **VCS sprawl.** Git, Mercurial, Subversion and Perforce support in
  shell (`change_to_vcs_root` and friends) is four maintenance loads
  for one trick. Tamlinux has git; the others are dead weight.
- **Mixing v1 and v2.** `README-v2.md` warns: experimental, same repo,
  "Please do not mix the two." Two implementations sharing filenames
  and formats is a support trap; tam-ring keeps one format (P02).
- **Role-account workarounds as a security model.** Docs suggest
  shared "role accounts" for automation. Shared keys with no
  per-person revocation is the anti-pattern tam-ring's per-account
  model avoids.

## Where to look

- `README.md` (abandonment banner, "What blackbox is NOT", alternatives).
- `bin/_blackbox_common.sh`: `encrypt_file()`, `decrypt_file_overwrite()`,
  admins file, keyring handling, PATH/agent checks.
- `bin/blackbox_postdeploy`, `bin/blackbox_shred_all_files`,
  `bin/blackbox_register_new_file`: the workflow worth remembering.
- `README-v2.md`, `cmd/blackbox/`, `pkg/`: the experimental Go rewrite.
