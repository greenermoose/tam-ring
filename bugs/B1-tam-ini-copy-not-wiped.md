# B1: libtam's INI parser leaves a copy of client_secret in freed memory

- **Status:** Confirmed
- **Severity:** low
- **Affected versions:** 0.1.0
- **Fixed in:**
- **Reported:** 2026-11-28, by Claude while building 0.1.0
- **Found by:** reading libtam 0.15.2 `src/tam_ini.c`

## What happens

`ring_config_load` reads `tam-ring.ini` into one buffer and wipes it after
parsing, and `ring_config_free` wipes the parsed `client_secret`. But
`tam_ini_parse_string` (libtam) parses a `strdup` copy of the text and
frees that copy without wiping it, so the file's bytes, including any
`client_secret`, stay in freed heap memory until reused.

## What should happen

No copy of a secret outlives the call that needs it.

## Steps to reproduce

Read `tam_ini_parse_string` in libtam's `src/tam_ini.c`: the copy made at
the top is released with `free(copy)` on both return paths.

## Cause

libtam's INI parser was not written for secret input. libtam already
wipes request bytes in `tam_sock_read_line` (0.14.0) for tam-hide's
passcodes; the INI parser has no such step.

## Fix and verification

The fix belongs in libtam: wipe the copy (its length is known) before
each `free`. Then raise tam-ring's `LIBTAM_MIN` to that version and close
this record. Until then, keeping the secret out of the file with
`client_secret_cmd` avoids it, which `sandbox/tam-ring.ini` shows. The
exposure is local to the tam-ring process, which exits at once.
