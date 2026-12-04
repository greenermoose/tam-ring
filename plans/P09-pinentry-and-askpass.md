# P09: GPG pinentry and askpass prompts (0.9.x)

- **Phase:** PH09
- **Status:** not started (target versions 0.9.0–0.9.1)
- **Versions:** 0.9.0, 0.9.1

## Goal

Replace external GTK/Qt `pinentry` and `askpass` dialogs with native
`tam-ring` tools that reuse the same `tam-atom` full-screen scrim +
centered overlay card (with automatic `tam_tty` console fallback when
`WAYLAND_DISPLAY` is absent).

## Versions

- **0.9.0 — GPG pinentry (`tam-ring-pinentry`):**
  - Implements the Assuan line protocol over stdin/stdout (`GETPIN`,
    `CONFIRM`, `MESSAGE`, `SETTITLE`, `SETDESC`, `SETPROMPT`,
    `SETERROR`, `SETOK`, `SETCANCEL`, `SETNOTOK`, `OPTION`, `BYE`).
  - Uses the shared `tam-atom` masked overlay card when `WAYLAND_DISPLAY`
    is reachable, falling back to `tam_tty` on a text VT/SSH session.
  - Suitable as `pinentry-program /usr/bin/tam-ring-pinentry` in
    `~/.gnupg/gpg-agent.conf`, closing the loop with `tam-ring`'s own
    GPG-encrypted token store.
  - Wipes every passphrase buffer with `explicit_bzero`.
- **0.9.1 — askpass (`tam-ring-askpass`):**
  - Standalone `SSH_ASKPASS` / `SUDO_ASKPASS` prompt reading the prompt
    text from `argv[1]`, collecting a masked secret via the shared
    `tam-atom` overlay card (or `tam_tty` fallback), printing the secret
    to stdout, wiping memory, and exiting `0` (or `1` on cancel).

## Acceptance

- `tam-ring-pinentry` passes an automated Assuan protocol test suite
  (`GETPIN`, `CONFIRM`, `MESSAGE`, cancel, percent-escaping) under
  `make sanitize` and unlocks a throwaway GPG key via `gpg-agent`.
- `tam-ring-askpass` works with `SSH_ASKPASS_REQUIRE=force ssh-add` and
  `sudo -A`.
- Neither binary links GTK, GLib, GIO, Qt, or GNOME.

## Dependencies

- `libtam` (`libtam.a`), `tam-atom` (`libatom.a`), `libm`, `libc` (no
  D-Bus required).

## Risks

- Assuan percent-escaping edge cases for passphrases with non-ASCII or
  special bytes: handle full RFC-style `%XX` encoding/decoding and test
  with UTF-8 and punctuation vectors.

## Open points

- None.
