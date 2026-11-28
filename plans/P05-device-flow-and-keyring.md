# P05: Device code flow, secret commands, and keyring

- **Phase:** PH05
- **Status:** not started (target version 0.5.0)
- **Versions:** 0.5.0

## Goal

Support headless/VT environments and external secret managers.

## Versions

- **0.5.0:**
  - RFC 8628 Device Authorization Grant (`tam-ring authorize <account>
    --device`) with polling interval and `slow_down` handling.
  - `client_id_cmd` and `client_secret_cmd` via `tam_exec` so client
    secrets stay out of `tam-ring.ini`.
  - FreeDesktop Secret Service backend via `secret-tool`.
  - `tam-ring show <account> [--json]` via `tam_str_cat_json` (redacting
    raw tokens by default).

## Acceptance

- Device flow polling, external secret commands, and `--json` schema
  tests pass under ASan/UBSan.

## Dependencies

`libtam` (static); optional `secret-tool` via `tam_exec`.

## Risks

- Polling loops hanging indefinitely; honor `expires_in` strictly.

## Open points

- None.
