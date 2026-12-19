# Ideas from Twine keyring support

Checked against the source: pypa/twine main, commit ecad921
(twine 7.0.0 docs), file `twine/auth.py`, read 2026-12-19.

## What it is

- **Project:** Twine (PyPA), the PyPI upload tool
  (<https://github.com/pypa/twine>).
- **Language and license:** Python. Apache-2.0 (LICENSE verified),
  resolving the CSV's partial flag.
- **Scope:** Twine itself holds no store. For each repository URL it
  looks up credentials through the `keyring` library (service =
  repository URL, key = username), falling back to `.pypirc`, env
  vars (`TWINE_USERNAME`/`TWINE_PASSWORD`), and finally an
  interactive prompt. It also supports OIDC trusted publishing for
  PyPI, which needs no stored token at all.

## Ideas worth taking

- **Service = the URL the credential is for.** consider (P05). Twine
  asks keyring for `(system=repository-url, username)` — the same
  service+user shape as libsecret items (ideas/git-credential-libsecret.md).
  If tam-ring is (or fronts) the Secret Service backend, Python tools
  via `keyring`/`SecretStorage` reach it with this naming already
  fixed by convention (go-keyring, QtKeychain and keytar all use
  service+user). tam-ring's P05.1 backend naming should follow it
  rather than invent a third scheme; bus ownership itself remains
  Fred's open question.
- **Keyring errors degrade to prompt, loudly logged.** consider
  (P04). `get_username_from_keyring`/`get_password_from_keyring`
  catch `NoKeyringError` and general exceptions, log "No keyring
  backend found" / "Error getting username from keyring", and fall
  through to prompting. tam-ring as backend should expect this
  consumer behaviour: a locked or absent tam-ring must produce an
  error the caller can route around (prompt), never a hang or a
  fake empty password.
- **Disable the keyring when it prompts badly headless.** consider
  (P06). Twine documents turning keyring off (`--disable-keyring`)
  when backend prompts misbehave without a desktop. Lesson for
  tam-ring's consumer contract: a non-interactive escape hatch must
  exist and be documented, because CI and VT sessions will need it;
  the escape must be a named switch, not a silent failure loop.
- **Trusted publishing removes the stored secret.** consider (P04).
  Twine's `TrustedPublishingAuthenticator` exchanges a CI OIDC
  identity for a short-lived PyPI token; nothing long-lived is
  stored. Where a provider offers token exchange, tam-ring should
  prefer minting short-lived credentials over persisting a
  long-lived upload token — scope/lifetime policy is Fred's call.

## Things to avoid

- **`.pypirc` and env-var plaintext as equal citizens.** reject as
  tam-ring defaults. They exist in Twine for compatibility; each is
  a place a long-lived token sits in a file or process environment
  readable by same-user processes. tam-ring fallbacks of this kind
  must be opt-in and named (see ideas/git-credential-store.md).
- **Import-time optional dependency dance.** `auth.py` tries
  `import keyring` twice (with a comment about cryptography wheels)
  and sets it to `None` on failure. tam-ring must not reproduce
  "feature silently absent because an import failed" — P01's
  refuse-with-a-named-reason is the model.
- **Python in the tam-ring tree.** Twine is a consumer to support,
  not code to copy (Plan 68: no Python in Tamlinux repositories).
  Everything tam-ring takes from Twine is protocol behaviour.

## Where to look

- `twine/auth.py`: `Resolver.username`/`password`,
  `get_username_from_keyring`, `get_password_from_keyring`,
  trusted-publishing classes.
- Twine docs (`twine.readthedocs.io`): keyring section, `.pypirc`,
  `--disable-keyring`.
- The `keyring` library's Secret Service backend: the service+user
  naming Twine assumes.
