# B2: libtam's tam_exec leaves copies of decrypted tokens in freed memory

- **Status:** Confirmed
- **Severity:** low
- **Affected versions:** 0.2.0
- **Fixed in:**
- **Reported:** 2026-11-28, by Claude while building 0.2.0
- **Found by:** reading libtam 0.15.2 `src/tam_exec.c`

## What happens

tam-ring reads decrypted records from gpg's stdout, and token responses
from curl's stdout, through `tam_exec_opts`. libtam collects a child's
output in a buffer that starts at 4 KiB and doubles with `realloc`
(`capture_read`). Each `realloc` that moves the buffer frees the old one
without wiping it, and `tam_exec_result_free` frees the final buffer
without wiping it.

tam-ring wipes the final buffer itself before freeing it (`run_gpg` in
`src/crypt.c`, `ring_http_post_form` in `src/http.c`). The copies left by
growth are out of its reach: any output over 4 KiB leaves at least one.
A record or response is usually under 4 KiB, but Microsoft's tokens can
take a response past it.

## What should happen

No copy of a secret outlives the call that needs it.

## Steps to reproduce

Read `capture_read` and `tam_exec_result_free` in libtam's
`src/tam_exec.c`.

## Cause

`tam_exec` was not written for secret output.

## Fix and verification

The fix belongs in libtam, together with B1: an option on
`tam_exec_opts_t` (for example `wipe`) that grows the buffer by
allocating, copying and wiping instead of `realloc`, and wipes on free.
Then raise tam-ring's `LIBTAM_MIN`, drop its own wiping of the result
buffers, and close this record. The exposure is local to the tam-ring
process, which exits at once.
