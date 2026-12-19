# Ideas from KAccounts Integration

Checked against the source: KAccounts Integration 27.03.70
(`CMakeLists.txt`), commit 439453c6 (2026-12-18), read 2026-12-19.

## What it is

- **Project:** KAccounts Integration, KDE project,
  <https://invent.kde.org/network/kaccounts-integration>.
- **Language and license:** C++/Qt + QML. Mixed, resolved per-file:
  `src/lib/getcredentialsjob.cpp` is LGPL-2.0-or-later,
  `src/lib/accountsmodel.cpp` is GPL-2.0-or-later. The `LICENSES/`
  directory holds GPL-2.0-only, GPL-2.0-or-later, GPL-3.0-only,
  LGPL-2.0-or-later and LicenseRef-KDE-Accepted-GPL texts. The
  CSV's "GPL-2.0 / LGPL-2.1 (partial)" is therefore imprecise:
  per-file SPDX headers govern, and 2.1 does not appear in the
  sampled files.
- **Scope:** a KDE Frameworks-style abstraction over Accounts-SSO
  (`libaccounts-qt`) and SignOnD (`signond`): accounts, services and
  providers are models; operations are `KJob`s (`CreateAccountJob`,
  `GetCredentialsJob`, `RemoveAccountJob`, ...); a QML module and
  an Online Accounts KCM expose them to Plasma apps and Settings.
- **Status:** active upstream (last activity 2026-12-18), but KDE
  is discussing a fresh-start replacement (prototype
  `konlineaccounts`, per CSV) because the stack spans accounts,
  signond, signon plugins, this library, the QML module and KCMs.

## Ideas worth taking

- **Models for account/service/provider lists, jobs for
  operations.** consider (P04, P06). `AccountsModel`,
  `ServicesModel`, `ProvidersModel` (README) plus one job class per
  mutation is a clean read/write split. tam-ring's CLI has no
  models, but `show --json` (P05/P06) should carry the same
  three lists explicitly rather than one flat dump.
- **Retry-with-backoff when the account appears late.**
  consider (P04). `GetCredentialsJob::Private::getCredentials()`
  retries up to 3 times, 2s apart, when `manager->account(id)`
  is not yet present, then errors. tam-ring is synchronous, but
  the bounded-retry-then-report shape (never spin forever, never
  silently succeed) matches the pizauth error-class lesson.
- **Service-scoped auth data handed to the signon session.**
  consider (P04). The job reads `AccountService::authData()`
  parameters and the account's credentialsId, then opens a
  SignOn session per service type/mechanism/method. Scopes and
  mechanism belong to the service entry, not the global config —
  already tam-ring's per-account `scopes` (adopted from pizauth).
- **A dozen-repo split is the cautionary tale.** consider (P01).
  Accounts-SSO daemon, signon plugins, this library, QML, KCM:
  KDE's own restart discussion is evidence that splitting
  account metadata, token holding and UI across repositories
  makes evolution slow. tam-ring should stay one coherent piece
  until a second consumer proves a seam.

## Things to avoid

- **Qt/QML/KCM surface.** Kirigami settings UI, KRunner entry
  points and QML imports (`org.kde.kaccounts 1.2`) pull in the
  whole Plasma stack. Tamlinux has no KDE; the tam-pane/dock is
  the UI question, still open.
- **SignOnD as a runtime dependency.** `signond` owns identities
  and plugins negotiate mechanisms tam-ring does not need. Taking
  the dependency would import the fragmentation above.
- **Async job machinery for a one-shot CLI.** `KJob` emitResult
  plumbing serves long-running GUI jobs; tam-ring exits with a
  status code (P04 error classes) instead.

## Where to look

- `README.md`: models, jobs, QML import, provider/service files.
- `src/lib/getcredentialsjob.cpp`: retry loop, session data.
- `src/lib/accountsmodel.cpp`, `servicesmodel.cpp`,
  `providersmodel.cpp`: list models.
- `src/lib/createaccountjob.cpp`, `removeaccountjob.cpp`: writes.
- `LICENSES/` and per-file SPDX headers: the real licence picture.
