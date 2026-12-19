# Ideas from git-credential-libsecret

Checked against the source: git.git master, commit 2b8f67c, file
`contrib/credential/libsecret/git-credential-libsecret.c`, read
2026-12-19.

## What it is

- **Project:** git-credential-libsecret, a contrib helper in the Git
  project (<https://github.com/git/git>), originally John Szakmeister
  (2011), ported to the credential-helper API by Philipp A. Hartmann
  (2012); later Mantas Mikulėnas (2016), per the file header.
- **Language and license:** C against libsecret/GLib. The file header
  grants GPL-2.0-or-later; the Git tree `COPYING` is GPL-2.0-only, so
  the per-file header governs this file: GPL-2.0-or-later (resolved
  from the file itself, correcting the CSV's tree-wide guess).
- **Scope:** a tiny one-shot helper. Git speaks the credential
  protocol on stdin (`get`/`store`/`erase`, `key=value` lines); the
  helper delegates storage to whatever owns
  `org.freedesktop.secrets` (GNOME Keyring, KWallet's ksecretd,
  KeePassXC) through libsecret. No daemon of its own.

## Ideas worth taking

- **Speak the host protocol, store nothing yourself.** consider (P05).
  The helper is ~400 lines of translation between Git's stdin protocol
  and libsecret calls. tam-ring could ship the same shape so `git`
  works unchanged; whether tam-ring instead *is* the Secret Service
  backend is Fred's open bus-ownership question, so this stays
  "consider", not "adopt".
- **Non-confidential attributes only, secret in the value.** consider
  (P05). The `SecretSchema` (`org.git.Password`, with
  `SECRET_SCHEMA_DONT_MATCH_NAME` for backwards compatibility) puts
  `user`, `object` (path), `protocol`, `port` and `server` in
  attributes, because "libsecret assumes attribute values are
  non-confidential and unchanging". Newer fields
  (`password_expiry_utc`, `oauth_refresh_token`) are therefore packed
  into the secret value as extra lines after the password, not into
  attributes. Honest model: attributes are world-readable metadata in
  most backends; anything sensitive belongs in the secret.
- **Unlock on demand during search.** consider (P05).
  `secret_service_search_sync` is called with
  `SECRET_SEARCH_LOAD_SECRETS | SECRET_SEARCH_UNLOCK`, so a locked
  keyring prompts (in the backend's own UI) instead of failing. Any
  tam-ring Secret Service consumer inherits this behaviour; tam-ring
  as provider must decide its own lazy-unlock story (open question).
- **Label built from the credential.** consider (P05). `make_label`
  renders `Git: https://host:port/path` as the item label, so the
  secret is recognisable in a keyring GUI. Cheap, and tam-ring's
  P05.1 `secret-tool` backend should do the same for its records.
- **Sanity-check before store.** consider (P05). `keyring_store`
  surrounds the write with validation comments ("Sanity check that
  what we are storing is actually sensible"); a helper that silently
  stores empty protocol/host would poison later lookups.

## Things to avoid

- **A hard libsecret/GLib dependency.** Linking GLib just to speak to
  `org.freedesktop.secrets` is heavy for tam-ring, which calls
  `secret-tool` as a program (P05.1). tam-ring should not take the
  library dependency to copy this helper.
- **One item per credential with provider-specific quirks.** The
  schema-name mismatch hack shows the cost of a naming scheme other
  tools also write. tam-ring must pick its own naming and document
  migration from `org.git.Password` / `Git: ...` entries rather than
  silently reusing them.
- **Packing extra fields as text lines in the password.** It works,
  and the expiry/oauth-refresh-token extension proves a username/
  password protocol can carry token metadata, but a tam-ring-native
  format should not overload the password line; it is a compatibility
  shim for Git's protocol, not a storage design.

## Where to look

- `contrib/credential/libsecret/git-credential-libsecret.c`:
  `schema`, `make_attr_list`, `keyring_get` (secret-value parsing),
  `keyring_store`, `make_label`.
- `Documentation/gitcredentials.txt` in git.git: the helper protocol
  (`get`/`store`/`erase`, capability fields such as
  `oauth_refresh_token`).
