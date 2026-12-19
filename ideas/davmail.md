# Ideas from DavMail

Checked against the source: mguessan/davmail `master` branch
(GitHub mirror of the SourceForge/Subversion project), commit
8879a87 (2026-12-14), read 2026-12-19. Licence resolved with a
caveat: the fetched `LICENSE` file is the GPL Version 2 text
(June 1991) and GitHub reports GPL-2.0; whether individual files
grant "or any later version" was not verified in this pass, so
carry it as GPL-2.0 (exact variant unresolved per-file).

## What it is

- **Project:** DavMail, by Mickael Guessant
  (<https://github.com/mguessan/davmail>; main site
  <https://davmail.sourceforge.net/>).
- **Language and license:** Java, GPL-2.0 (see caveat above).
- **Scope:** a local gateway exposing Exchange/Office 365 as
  POP3, IMAP, SMTP, CalDAV, CardDAV and LDAP, so any mail client
  works against Exchange. Modern auth is handled inside DavMail:
  interactive (embedded browser), manual, device-code, and
  stored-token authenticators under
  `src/java/davmail/exchange/auth/` (`O365InteractiveAuthenticator`,
  `O365DeviceCodeAuthenticator`, `O365StoredTokenAuthenticator`,
  `O365Token`, plus `O365SlowDown` for device-code polling).
- **Status:** active (7.1.0/7.2.0 series in 2026 per CSV/README).

## Ideas worth taking

- **Authenticator strategies as separate classes per flow.**
  consider (P03, P05). Interactive, manual, device-code and
  stored-token are distinct implementations behind one interface,
  selected by configuration. tam-ring's P03/P05 split (loopback
  vs device) wants the same separation; which strategy set is
  Fred's P05 question, hence `consider`.
- **Device-code polling backoff as its own concern.**
  adopt (P05). `O365SlowDown` exists because providers throttle
  device-code polling with `slow_down`; handling that response
  as a named case, not a generic retry, is exactly what a
  device-flow implementation needs. tam-ring's P05 should name
  the same cases (authorization_pending, slow_down, expired_token).
- **Stored-token authenticator as the steady state.** adopt
  (P04). Day to day DavMail does not prompt: it loads the stored
  token, refreshes when needed, and only falls back to an
  interactive authenticator when refresh fails. That ordering —
  silent refresh first, visible re-auth last — is tam-ring's
  P04/P06 posture in production form.
- **Bridge breadth: one login, six protocols.** consider (P07+).
  If tam-ring ever serves Exchange-shaped problems, DavMail
  shows the bridge is a gateway project of its own (seven
  protocol servers), not a feature to bolt onto a token store.
  Recorded as a boundary lesson: bridge scope is measured in
  protocols, not accounts.

## Things to avoid

- **Java weight.** A JVM plus SWT GUI authenticators is the
  heavy end of the fleet's hardware budget (research file:
  Electron/.NET/Java are the heavy end). Ideas transfer; the
  stack does not.
- **SVM/SWT-window auth as the primary path.** Embedded-browser
  authenticators (`O365InteractiveAuthenticatorFrame`/`SWT`)
  exist because Exchange interactive login is painful; on a
  text VT or SSH session they are dead ends. tam-ring's prompt
  model (P07-P09) must work browserless first.
- **GitHub mirror confusion.** The GitHub repo is a mirror of
  the Subversion/SourceForge project ("synchronized with the
  subversion repository"). Anyone citing DavMail fixes must say
  which tree they read; tam-ring's UPSTREAM records should too.
- **GPL-2.0 code as a copy source.** Even setting aside weight,
  GPL-2.0 (variant unresolved here) makes DavMail a
  read-for-ideas project for tam-ring, not a copy source.

## Where to look

- `src/java/davmail/exchange/auth/O365Token.java`: token model.
- `src/java/davmail/exchange/auth/O365InteractiveAuthenticator.java`
  and `O365DeviceCodeAuthenticator.java`: the two login flows.
- `src/java/davmail/exchange/auth/O365StoredTokenAuthenticator.java`:
  steady-state refresh path.
- `src/java/davmail/exchange/auth/O365SlowDown.java`: device-code
  polling backoff.
- `README.md` and <https://davmail.sourceforge.net/>: protocol
  list, modern-auth setup pages.
- `src/test/davmail/exchange/TestO365Authenticator.java`: the
  author's own test surface for auth behaviour.
