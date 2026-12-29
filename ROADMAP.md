# tam-ring roadmap

`tam-ring` is Tamlinux's pure-C17 authorization and credential hub built
on `libtam`: an on-demand OAuth2/app-password CLI (`tam-ring`, combining
`oama`'s zero-daemon model with `pizauth`'s operational controls) plus
native zero-GTK/zero-GNOME authorization agents starting with the
graphical PolicyKit agent (`tam-ring-polkit`) on `tam-atom` and
`libtam-dbus`.

- **Current version:** `0.4.10` (branch `dev`)
- **Progress:** 1 of 9 phases done (PH01). PH10 is not planned. PH02, PH03 and the first PH04
  milestone (0.4.0, `access` and `renew`) are built and wait for Fred to
  try them with a real account. PH07's graphical PolicyKit agent has run
  in the Tamlinux session since 0.7.20; its live acceptance checks are
  not recorded. Password accounts (0.4.6) and the Gmail and Yahoo
  presets (0.4.7) are built.
- **Versioning:** Semantic versioning; before `1.0.0` the minor marks a
  phase and the patch a milestone within it. `1.0.0` is the
  security-reviewed release.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **PH01** | 0.1.x | Build and sanitizer harness, strict `tam-ring.ini` config, XDG paths, `printenv` | [P01-foundation.md](plans/P01-foundation.md) | Done (2026-11-28) |
| **PH02** | 0.2.x | Encrypted token store behind a lock file, `curl` token client, strict JSON reader | [P02-token-store-mvp.md](plans/P02-token-store-mvp.md) | In progress |
| **PH03** | 0.3.x | `authorize` in a browser: PKCE, 32-byte `state`, one-shot loopback listener, `login_hint` | [P03-authorize-and-pkce.md](plans/P03-authorize-and-pkce.md) | In progress (0.3.4 built) |
| **PH04** | 0.4.x | `access` and `renew` with `refresh_before_expiry`, transient versus re-login errors, provider presets, app-password accounts | [P04-access-and-renewal.md](plans/P04-access-and-renewal.md) | In progress (0.4.0, 0.4.6 and 0.4.7 built) |
| **PH05** | 0.5.x | Device code flow (RFC 8628), `secret-tool` backend, `show --json` | [P05-device-flow-and-keyring.md](plans/P05-device-flow-and-keyring.md) | Planned |
| **PH06** | 0.6.x, 1.0.0 | Hooks with deadlines, wiping audit, security review, man page, `dump`/`restore` | [P06-hardening.md](plans/P06-hardening.md) | Planned |
| **PH07** | 0.7.x | Native graphical PolicyKit agent (`tam-ring-polkit`) for `tam-pane` on `tam-atom` + `libtam-dbus` | [P07-polkit-graphical-agent.md](plans/P07-polkit-graphical-agent.md) | In progress |
| **PH08** | 0.8.x | Console / VT PolicyKit agent (`tam-ring-tty-polkit`) on `tam_tty` | [P08-polkit-console-agent.md](plans/P08-polkit-console-agent.md) | Planned |
| **PH09** | 0.9.x | GPG `pinentry` (`tam-ring-pinentry`) and `SSH_ASKPASS`/`SUDO_ASKPASS` (`tam-ring-askpass`) | [P09-pinentry-and-askpass.md](plans/P09-pinentry-and-askpass.md) | Planned |
| **PH10** | 0.10.x | Password store (`tam-ring-secrets`) that holds the key to Chromium's saved logins | [P10-password-store.md](plans/P10-password-store.md) | Not planned (2026-12-23); study kept |

## Decided

- **On-demand CLI (no daemon):** follows `oama`'s model (`authorize`,
  `access`, `renew`, `show`) called directly by `PassCmd`/`tam-clif`.
- **Pure C17 + `libtam` only:** never link OpenSSL, libcurl, GnuPG, or
  libsecret; delegate HTTPS to `curl` and encryption to `gpg`/
  `secret-tool` via `tam_exec` with secrets passed via stdin (never argv).
- **Operational features from `pizauth`:** `http_listen` for `ssh -L`,
  `refresh_before_expiry`, `auth_notify_cmd`/`token_event_cmd`,
  `dump`/`restore`, and `--json` status output.
- **gpg is the default backend; no age (2026-11-28):** gpg decrypts
  unattended through gpg-agent with the key still protected; age cannot
  without an unprotected key (`plans/P02-token-store-mvp.md`).
- **Browser login before device login (2026-11-28):** PH03's browser
  flow comes before PH05's device flow, because Gmail needs the browser
  flow (`plans/P05-device-flow-and-keyring.md`).
- **tam-ring stores app passwords too (2026-11-29):** most providers
  other than Google and Microsoft (Yahoo, Zoho, Fastmail, iCloud) sign
  mail programs in with an app password. A `kind = password` account
  keeps it gpg-encrypted in the same store, and `tam-ring access` prints
  it, so `mbsync` and `msmtp` use one credential command for every
  account (`plans/P04-access-and-renewal.md`).
- **Broadened authorization remit (2026-12-04):** `tam-ring` owns
  Tamlinux's native authorization surfaces beyond OAuth2/app passwords,
  starting with the graphical PolicyKit agent (`tam-ring-polkit`) for
  `tam-pane` with zero GTK/GNOME dependencies. `tam-ring` (CLI) remains
  pure `libc` + `libtam`; `tam-ring-polkit` is a standalone sibling
  binary linking `libtam`, `libtam-dbus`, `tam-atom`, `libdbus-1`,
  `libm`, and `libc`.
- **Patch versions are milestones (2026-11-29):** before `1.0.0`, the
  patch number names a milestone inside a phase. The rows inside PH01
  and PH02 describe work delivered in the single shipped `0.1.0` and
  `0.2.0` versions; from PH03 on, each patch row is its own version.

## Phases and milestones

### Phase PH01: Foundation and configuration (0.1.x) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Build harness: Makefile (`all`, `test`, `sanitize`, `install`), C17 with `-Werror`, static libtam, startup guard, `--version`, `--help`, `-c` | Done (2026-11-28) |
| **0.1.1** | Strict config: XDG paths, `tam_ini` schema, unknown or repeated keys, key and `_cmd` together, https endpoints without fragments, readable-secret refusal | Done (2026-11-28) |
| **0.1.2** | `printenv` with hidden secrets, wiping on free, sandbox example, arch notes, `cli.sh` and `readelf` checks | Done (2026-11-28) |

All three rows were delivered in the one shipped version `0.1.0` (commit
914731e, tried by Fred on 2026-11-28), not in separate releases.

### Phase PH02: Token store and HTTPS exchange MVP (0.2.x) — [P02-token-store-mvp.md](plans/P02-token-store-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | State directory checks, `<account>.lock`, atomic `0600` state, lock timeout and five-process update test | In progress |
| **0.2.1** | gpg encryption through `tam_exec` behind `ring_crypt`, throwaway-key round trip | In progress |
| **0.2.2** | `curl` token client: `--config -`, `--disable` first, HTTPS-only, timeouts, fake-curl statuses and transport failures | In progress |
| **0.2.3** | Strict JSON reader, record and merge rule, secret wiping, `printenv` state lines | In progress |

All four rows were built on 2026-11-28 inside the one version `0.2.0`
(commit 6abf187). Fred trying the build completes PH02.

### Phase PH03: Interactive authorization and PKCE (0.3.x) — [P03-authorize-and-pkce.md](plans/P03-authorize-and-pkce.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.3.0** | PKCE `S256` verifier and challenge from `getrandom`, 32-byte `state`, RFC 7636 vectors | Built 2026-12-01; waits for Fred |
| **0.3.1** | One-shot loopback or `http_listen` listener, deadline, callback page, unrelated requests answered and ignored | Built 2026-12-01; waits for Fred |
| **0.3.2** | Authorization URL with scopes, `redirect_uri` and `login_hint` (omitted with `--nohint`), printed for the user to open | Built 2026-12-01; waits for Fred |
| **0.3.3** | Fix: `make install` writes `tam-ring-polkit.service` with `ExecStart` in the installed `BINDIR` (it named a missing `/usr/bin/tam-ring-polkit`); `make test` checks the installed unit | Built 2026-12-04 |
| **0.3.4** | Code exchange through the PH02 pieces under the account lock; `client_id_cmd` and `client_secret_cmd` through `tam_exec` with a deadline | Built; waits for Fred |
| **0.3.5** | Full authorize against a fake provider, `state` mismatch and listener deadline under `make sanitize` | Built |

### Phase PH04: Transparent access, renewal, presets, and app passwords (0.4.x) — [P04-access-and-renewal.md](plans/P04-access-and-renewal.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | `access` with `refresh_before_expiry` and kept refresh token, `renew`, transient and needs-a-new-login exit statuses | Built 2026-12-09; waits for Fred |
| **0.4.1** | Fix: `tam-ring-polkit` exits cleanly when the compositor closes at logout | Built (2026-12-18) |
| **0.4.2** | Link libtam-keymap | Done |
| **0.4.3–0.4.4** | musl linkage and readelf failure checks | Done |
| **0.4.5** | Fix: `tam-ring-polkit` registers again when the user's main login session changes | Built (2026-12-26) |
| **0.4.6** | Password accounts: `kind = password`, `tam-ring password` without echo, `access` prints the password, no secret in `argv` or output | Built (2026-12-26) |
| **0.4.7** | `provider = google` (OAuth2 or an app password) and `provider = yahoo` (app password only): published endpoints and scope, which cannot be redirected | Built (2026-12-26) |
| **0.4.8** | Fix: no core dump while a secret is in memory (B5), from the 0.9 security review | Built (2026-12-26) |
| Unassigned | `microsoft` preset with `tenant` | Planned |
| Unassigned | Daily-use pass with `mbsync` and `msmtp`, lock wait shorter than the mail tool's own wait | Planned |

### Phase PH05: Device code flow, secret commands, and keyring (0.5.x) — [P05-device-flow-and-keyring.md](plans/P05-device-flow-and-keyring.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | RFC 8628 device authorization: code and URL, poll interval, `slow_down`, `expires_in` hard stop | Planned |
| **0.5.1** | `secret-tool` backend through `tam_exec` with the record on stdin, optional runtime dependency | Planned |
| **0.5.2** | `show <account> [--json]`: expiry and state, tokens hidden, JSON format version | Planned |

### Phase PH06: Hooks, hardening, and v1.0.0 (0.6.x, 1.0.0) — [P06-hardening.md](plans/P06-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.6.0** | `auth_notify_cmd` and `token_event_cmd` through `tam_exec`, 10 s deadline, account and URL in the environment, hooks after the token is printed | Planned |
| **0.6.1** | Wiping audit over every secret buffer, full sanitizer and fake-provider suite, B1 and B2 fixed or recorded as bugs | Planned |
| **0.6.2** | Security review in `reviews/`, man page, settle `revoke` and `error_notify_cmd` | Planned |
| **1.0.0** | `dump` and `restore` for backup pipelines, failed restore reported, Fred accepts daily use | Planned |

### Phase PH07: Graphical PolicyKit authentication agent (0.7.x) — [P07-polkit-graphical-agent.md](plans/P07-polkit-graphical-agent.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.7.0** | `tam-ring-polkit`: `tam-atom` full-screen scrim + centered overlay card, `libtam-dbus` async agent registration, socket-activated + setuid `polkit-agent-helper-1`, systemd user unit | In progress |

### Phase PH08: Console / VT PolicyKit authentication agent (0.8.x) — [P08-polkit-console-agent.md](plans/P08-polkit-console-agent.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.8.0** | `tam-ring-tty-polkit`: text VT / SSH PolicyKit agent reusing `polkit_dbus` and `polkit_helper` with `tam_tty` no-echo prompt | Planned |

### Phase PH09: GPG pinentry and askpass prompts (0.9.x) — [P09-pinentry-and-askpass.md](plans/P09-pinentry-and-askpass.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.9.0** | `tam-ring-pinentry`: Assuan protocol over stdin/stdout with shared `tam-atom` overlay prompt and `tam_tty` fallback | Planned |
| **0.9.1** | `tam-ring-askpass`: `SSH_ASKPASS` / `SUDO_ASKPASS` prompt reusing the same graphical/console surface | Planned |

### Phase PH10: Password store (0.10.x), not planned — [P10-password-store.md](plans/P10-password-store.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.10.0** | Fake store for tests; record what Chromium does when a store is empty, locked, cancelled or stopped | Done (2026-12-23): cancelling signs the user out everywhere |
| **0.10.1** | `tam-ring-secrets`: gpg-encrypted entries over D-Bus, started on demand, exits when idle | Not planned |
| **0.10.2** | Unlock through `tam-ring-pinentry`, cancel, and lock before sleep | Not planned |
| **0.10.3** | `enable`, `disable`, and `import` from another store | Not planned |
| **0.10.4** | Chromium keeps its logins on all four rootstocks; Fred's daily use | Not planned |

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. When a milestone lands, bump `VERSION`, update
the phase plan's status, and update this roadmap in the same change. The
PH01 and PH02 patch rows are work slices of `0.1.0` and `0.2.0`: they
have no separate `VERSION` bump, commit, tag or release.
