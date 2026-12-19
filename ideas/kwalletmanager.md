# Ideas from KWalletManager

Checked against the source: kwalletmanager 27.03.70 (RELEASE_SERVICE_VERSION
in `CMakeLists.txt`), commit 874309e0c4997359d5d02949849a9113d495cefc
(2026-12-18), read 2026-12-19. This is the KDE GUI, not the kwalletd6/ksecretd
daemon it manages; daemon claims below are bounded accordingly.

## What it is

- **Project:** KWalletManager GUI, KDE contributors
  (<https://github.com/KDE/kwalletmanager>; upstream home at invent.kde.org).
- **Language and license:** C++ (Qt6/KF6: Wallet, KIO, DBusAddons, Auth —
  `CMakeLists.txt`). Licence resolved: `LICENSES/GPL-2.0-or-later.txt` is in
  the repo (GPL v2 text); KDE docs for this app are typically
  GFDL/GPL mixes, so per-file headers govern. CSV's "GPL-2.0 (exact variant
  partial)" is resolved to GPL-2.0-or-later for code.
- **Scope:** thin GUI + KCM over the KWallet framework/daemon
  (`org.kde.kwalletd` D-Bus API). It edits folders/entries, can force a
  wallet open/closed, enrols applications, and switches wallet encryption
  (Blowfish vs GPG) via KAuth (`src/kcm/savehelper.cpp`).
- **Security model, honestly:** security lives in the daemon/wallet file,
  not this GUI. An unlocked wallet gives any same-user D-Bus caller that
  the daemon already authorised read access; the GUI adds no sandbox.

## Ideas worth taking

- **One daemon, two faces.** consider. The framework repo serves Secret
  Service (`org.freedesktop.secrets`, see `src/kcm/org.freedesktop.Secrets.*.xml`
  stubs here) and the legacy `org.kde.kwalletd` API side by side. That is
  exactly the compat question for tam-ring (P05): KDE apps that only speak
  KWallet would miss a Secret-Service-only tam-ring. Flagged consider
  because bus ownership is Fred's open question.
- **Application enrolment list.** consider (P05/P07). KWallet records which
  applications may open a wallet (`kwalletmanagerwidget`, docs in `doc/`).
  tam-ring/polkit could reuse the idea: per-caller allow-lists are visible
  and revocable, unlike "any same-user process".
- **Wallet encryption choice shown at creation, switchable later.**
  consider (P02). `NewWalletDialog.qml` / `savehelper.cpp` offer
  Blowfish-classic vs GPG-backed wallets. tam-ring's backend choice (gpg vs
  keyring, P02/P05) is likewise user-visible; switching must re-encrypt,
  never silently fall back.
- **Force-close and timeout.** consider (P09). The GUI can close a wallet
  now; tam-ring should offer the same on its prompt/agent surface rather
  than only locking at session end.
- **KCM settings module next to the manager.** consider (P07/P08). Wallet
  defaults live in System Settings (`src/kcm/kcm.cpp`), manager in the app.
  tam-ring's graphical (P07) and console (P08) agents should share one
  config, not two formats.

## Things to avoid

- **GUI as security boundary.** kwalletmanager trusts the daemon's
  already-unlocked state; opening it proves nothing about the caller.
- **Legacy Blowfish wallets.** Kept for compat; new code must not offer a
  weak cipher as a peer option.
- **Qt/KF6 widget stack and KAuth helper.** tam-ring is C17 + libtam calling
  helpers as programs (as with gpg/secret-tool in oama's model); a privileged
  helper selling "change encryption type" widens the trusted base.
- **Forked docs/PO trees in the app repo.** `po/` dominates the tree; the
  interesting code is `src/manager/` + `src/kcm/`.

## Where to look

- `CMakeLists.txt`: KF6 components (Wallet, Auth/KAuth), version 27.03.70.
- `src/manager/kwalletmanagerwidget.cpp`, `kwalleteditor.cpp`: folder/entry
  editing over the Wallet API.
- `src/kcm/savehelper.cpp`, `kcm.cpp`: privileged encryption-type switching.
- `src/kcm/org.freedesktop.Secrets.Service.xml` / `.Prompt.xml`: the Secret
  Service surface this GUI generation expects.
- Daemon itself is in `frameworks/kwallet` (ksecretd/kwalletd6), not here.
