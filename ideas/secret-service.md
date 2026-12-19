# Ideas from secret-service (Java, swiesend)

Checked against the source: swiesend/secret-service `main`
commit 6710dee (2026-11-19), read 2026-12-19. Maven line is
pre-release (README example `2.0.0-alpha`; `pom.xml` reactor
`3.0.0-alpha`).

## What it is

- **Project:** secret-service (Java), by Sebastian Wiesendahl
  (<https://github.com/swiesend/secret-service>).
- **Language and license:** Java (JDK 17+); MIT, verified in
  `LICENSE` (Copyright 2019 Sebastian Wiesendahl).
- **Scope:** a libsecret-equivalent client implementing the
  freedesktop Secret Service API 0.2 over D-Bus: sessions,
  collections, items, prompts, transport-encrypted secrets.
  High-level `SimpleCollection` wraps the default collection
  (`/org/freedesktop/secrets/aliases/default`) or a named one.
  Active/beta; pushed 2026-11-19.
- **Principal developer:** Sebastian Wiesendahl.

## Ideas worth taking

- **Spec 0.2 is the conformance target, in plain words.** consider
  (P05). README: "conforming to the freedesktop.org Secret
  Service API 0.2". tam-ring's conformance suite should test
  against this client by name: if a Java tool can create/read/
  delete in the default collection through swiesend, the provider
  (whoever owns it — Fred's open question) is speaking 0.2.
- **Transport-encrypted secrets only.** consider (P02, P05).
  "a simplified high-level API, which sends only transport
  encrypted secrets over the D-Bus" — the DH/AES session
  negotiation from the spec, not plaintext `Secret` structs.
  tam-ring must neither emit nor accept plaintext secret
  transfers on the bus it serves, and its client tests should
  include a session-encrypted call.
- **In-memory secrets cleared on close.** consider (P06).
  `SimpleCollection.close()` (try-with-resources in every README
  example) "clears automatically all session secrets in memory,
  but does not close the D-Bus connection". tam-ring's own
  one-shot model (oama.md: read, use, exit) gets this for free;
  any future resident mode must copy this discipline.
- **The honest CVE warning, verbatim in spirit.** adopt (P06).
  README quotes CVE-2018-19358: any same-user application can
  read any secret while the default collection is unlocked;
  "The Secret Service API was never designed with a secure
  retrieval mechanism." tam-ring documentation must state this
  model plainly (research lesson 3): per-app prompts are UX,
  not a security boundary, and an unlocked store exposes entries
  to same-user processes.
- **`char[]` secrets, not immutable strings.** consider (P06).
  The API returns `char[]` (`collection.getSecret(item)`) so
  callers can wipe. tam-ring's C API/CLI output design should
  prefer wipeable buffers internally even though stdout cannot.

## Things to avoid

- **Java/JVM weight in tam-ring.** This is a test client only.
  tam-ring core stays C17; no JVM, no Maven in its build (P02).
- **Pre-release client as sole oracle.** 2.x/3.x `-alpha`
  artefacts: pin the exact Maven version in conformance tests
  and re-check on upgrade; do not chase alpha churn.
- **Pretending D-Bus policy fixes the model.** busconfig/policy
  XML restrictions are "not used by default" and do not change
  the same-user-read reality. tam-ring must not sell policy XML
  as isolation.
- **Non-default collection surprises.** Creating named collections
  with a passphrase (`new SimpleCollection(name, pw)`) is
  powerful and easy to lose. tam-ring dump/restore/migration
  (P06) must enumerate collections explicitly, default included.

## Where to look

- `README.md`: API 0.2 claim, CVE-2018-19358 section, usage
  examples (default/named collection, attributes).
- `src/main/java/de/swiesend/secretservice/core/`: session,
  collection, item, prompt classes implementing 0.2.
- `SimpleCollection` (high-level API): `createItem`, `getSecret`,
  `getLabel`, `deleteItem`, `close` clearing behaviour.
- `pom.xml`: reactor version, JDK 17 floor.
- `LICENSE`: MIT, verified. `CHANGELOG.md`: release history.
