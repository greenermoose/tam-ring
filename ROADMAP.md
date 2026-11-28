# tam-ring roadmap

`tam-ring` is Tamlinux's pure-C17, on-demand OAuth2 credential manager
built on `libtam`, combining `oama`'s zero-daemon CLI model with
`pizauth`'s operational controls.

- **Current version:** `0.0.0` (branch `dev`; planning only, no code yet)
- **Progress:** 0 of 6 phases done (PH01 next)
- **Versioning:** Semantic versioning; pre-1.0 minor versions mark
  phases, culminating in `1.0.0` for security audit and hardening.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **PH01** | 0.1.0 | Build/sanitizer harness, `tam_ini` config, XDG paths, `printenv` | [P01-foundation.md](plans/P01-foundation.md) | Planned |
| **PH02** | 0.2.0 | `curl` HTTPS token client, JSON parser, `age`/`gpg` encrypted store (MVP) | [P02-token-store-mvp.md](plans/P02-token-store-mvp.md) | Planned |
| **PH03** | 0.3.0 | Interactive `authorize` flow: PKCE (`tam_sha256`), `state`, loopback HTTP listener | [P03-authorize-and-pkce.md](plans/P03-authorize-and-pkce.md) | Planned |
| **PH04** | 0.4.0 | `access` & `renew`, `refresh_before_expiry`, `tam_fs_lock`, provider presets | [P04-access-and-renewal.md](plans/P04-access-and-renewal.md) | Planned |
| **PH05** | 0.5.0 | Device Code Flow (RFC 8628), `client_*_cmd`, `secret-tool`, `show --json` | [P05-device-flow-and-keyring.md](plans/P05-device-flow-and-keyring.md) | Planned |
| **PH06** | 1.0.0 | Lifecycle hooks, `dump`/`restore`, `explicit_bzero`, security audit & hardening | [P06-hardening.md](plans/P06-hardening.md) | Planned |

## Decided

- **On-demand CLI (no daemon):** follows `oama`'s model (`authorize`,
  `access`, `renew`, `show`) called directly by `PassCmd`/`tam-clif`.
- **Pure C17 + `libtam` only:** never link OpenSSL, libcurl, GnuPG, or
  libsecret; delegate HTTPS to `curl` and encryption to `age`/`gpg`/
  `secret-tool` via `tam_exec` with secrets passed via stdin (never argv).
- **Operational features from `pizauth`:** `http_listen` for `ssh -L`,
  `refresh_before_expiry`, `auth_notify_cmd`/`token_event_cmd`,
  `dump`/`restore`, and `--json` status output.

## Phases and milestones

### Phase PH01: Foundation and configuration (0.1.0) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Repo skeleton, C17 Makefile, ASan/UBSan tests, `tam_ini` config, XDG paths, `printenv` | Planned |

### Phase PH02: Token store and HTTPS exchange MVP (0.2.0) — [P02-token-store-mvp.md](plans/P02-token-store-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | Locked/atomic `0600` encrypted store (`age`/`gpg`), `curl` token client, strict JSON parser | Planned |

### Phase PH03: Interactive authorization and PKCE (0.3.0) — [P03-authorize-and-pkce.md](plans/P03-authorize-and-pkce.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.3.0** | PKCE (`S256`), CSRF `state`, single-shot loopback HTTP callback (`127.0.0.1` / `http_listen`) | Planned |

### Phase PH04: Transparent access, renewal, and presets (0.4.0) — [P04-access-and-renewal.md](plans/P04-access-and-renewal.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | `access` with `refresh_before_expiry` & `tam_fs_lock`, `renew`, `google`/`microsoft`/`custom` presets | Planned |

### Phase PH05: Device code flow, secret commands, and keyring (0.5.0) — [P05-device-flow-and-keyring.md](plans/P05-device-flow-and-keyring.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | RFC 8628 `--device` flow, `client_id_cmd`/`client_secret_cmd`, `secret-tool`, `show --json` | Planned |

### Phase PH06: Hooks, dump/restore, and v1.0.0 hardening (1.0.0) — [P06-hardening.md](plans/P06-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **1.0.0** | `auth_notify_cmd`/`token_event_cmd`, `dump`/`restore`, `explicit_bzero`, security audit & man page | Planned |

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. When a milestone lands, bump `VERSION`, update
the phase plan's status, and update this roadmap in the same change.
