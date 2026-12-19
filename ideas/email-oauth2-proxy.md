# Ideas from email-oauth2-proxy

Checked against the source: simonrob/email-oauth2-proxy `main`
branch, commit 44726da (2026-12-13), read 2026-12-19. Licence
verified: Apache-2.0, fetched from `LICENSE`; the source header
names the author in full, Simon Robinson (`__author__`), resolving
the CSV's "developer full name not confirmed" note.

## What it is

- **Project:** email-oauth2-proxy, by Simon Robinson
  (<https://github.com/simonrob/email-oauth2-proxy>).
- **Language and license:** Python, Apache-2.0.
- **Scope:** one large single file, `emailproxy.py` (package
  version 2026.12.13): a local IMAP/POP/SMTP proxy that intercepts
  plain `LOGIN`/`AUTHENTICATE` from legacy clients and replaces it
  with SASL XOAUTH2, refreshing tokens in the proxy. Runs as a
  menu-bar app or headless (`--no-gui`) service; config in
  `emailproxy.config` sections per server/account.
- **Status:** active; actively released and sponsored.

## Ideas worth taking

- **Bridge the protocol instead of vending tokens.** consider
  (P07-P09 boundary). For clients that cannot do XOAUTH2 at all,
  a localhost proxy that speaks plain auth inward and OAuth
  outward is kinder than any token API: the client never
  changes. Whether tam-ring ever grows a bridge half is Fred's
  scope question (bridge/router vs store), so `consider`, with
  the design rule attached: a bridge is a separate program from
  the token store, consuming tam-ring like any other client.
- **Token encryption with key rotation, in the open.** adopt
  (P02). Credentials are encrypted with Fernet (`MultiFernet`,
  PBKDF2-HMAC from a user password) inside `emailproxy.py`, and
  `MultiFernet` exists precisely so old keys can decrypt while
  new encryptions use the new key. tam-ring's gpg/age store
  (P02) gets the same property differently, but multi-recipient
  rotation as a stated feature is worth carrying into P02/P06.
- **Per-server config sections with local-port assignment.**
  adopt (P01). Each `[server]` section names the real server,
  the local port the client connects to, and the account's
  OAuth settings; the example config is checked in and complete.
  tam-ring's P01 example config should be equally runnable.
- **Headless mode as a first-class flag.** adopt (P08). `--no-gui`
  with a dummy tray implementation means the same code runs
  under systemd/SSH with no display. tam-ring's console story
  (P08) needs the same "GUI absent is normal" posture.
- **Re-authentication is a window, not a silent failure.**
  consider (P06). When a refresh token dies, the proxy opens an
  auth window (or prints the URL headless) instead of returning
  login failures to the client forever. tam-ring's equivalent
  is the notify decision in P06; the principle — surface
  re-auth where the user can act on it — transfers.

## Things to avoid

- **Asking for the mailbox password at all.** The proxy's basic
  mode takes the client's password to derive its encryption key,
  which is honest for a bridge but a credential-handling posture
  tam-ring must not copy into its store (P02: tam-ring holds
  tokens, never the user's mail password).
- **`asyncore` in a maintained tool.** The source carries a
  comment that asyncore is deprecated and removed in Python 3.12,
  worked around with `pyasyncore`. A single-file Python proxy is
  a fine stopgap; tam-ring in C17 has no such cliff, and should
  not inherit the shape either.
- **One 200KB file as the architecture.** The whole proxy —
  config, crypto, three protocol servers, GUI, auth windows —
  in one module is maintainable only by its author. tam-ring's
  split (config/store/auth/refresh in P01-P04) exists to avoid
  exactly this.
- **GUI dependencies by default.** pystray/Pillow/webview are
  optional but present; on old hardware they are the difference
  between running and not. The `--no-gui` escape hatch is the
  lesson (above), not the default posture.

## Where to look

- `emailproxy.py`: header (author, version scheme), the Fernet/
  PBKDF2 imports and credential store, `OAuth2` refresh logic,
  the IMAP/POP/SMTP server classes, `--no-gui` handling.
- `emailproxy.config`: the per-server section format.
- `README.md`: use cases, headless/service setup, provider notes.
- `SECURITY.md`: the author's own threat-model statements.
