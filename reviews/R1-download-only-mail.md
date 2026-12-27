# R1: passwords and provider presets for download-only mail

- **Date:** 2026-12-26
- **Reviewer:** Claude Code 2.1.358, claude-sonnet-5-6
- **Revision:** `e81975b` (0.4.7)
- **Scope:** app passwords (0.4.6), the Google and Yahoo presets (0.4.7),
  and the token store, gpg, curl and `access` code they use. Not looked
  at: the polkit agent, the sign-in listener, PKCE.

## Summary

No serious finding. Secrets stay out of arguments, the environment,
messages and unencrypted files, and a preset account cannot redirect them.
One low finding is fixed.

## Findings

### 1. A crash could write decrypted secrets to a core dump (low)

- **Where:** `src/main.c`, `src/access.c`
- **What:** only `password` stopped core dumps.
- **Evidence:** bugs/B5.
- **Fix:** stop them for every account command.
- **Status:** became B5, fixed in 0.4.8.

### 2. Provider error text can carry C1 control characters (low)

- **Where:** `src/access.c`, `print_safe`
- **What:** it replaces bytes below 0x20 and 0x7f, but not U+0080 to
  U+009F written in UTF-8. Some terminals act on those. The text comes
  from the token endpoint over checked HTTPS, and older code than this
  scope prints it.
- **Evidence:** read the function.
- **Fix:** decode UTF-8 and replace that range too.
- **Status:** open

## Limits

No real account, real gpg key or real provider. The presets' addresses
were not fetched again; 0.4.7 records checking them the same day. An AI
reviewed code an AI wrote, so this is not a human audit. B1 and B2,
copies of secrets left in freed libtam memory, stay as recorded.
