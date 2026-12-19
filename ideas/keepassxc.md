# Ideas from KeePassXC

Checked against the source: KeePassXC 2.8.0 (`CMakeLists.txt`
version 2.8.0, develop tree), commit ba97817 (2026-12-15),
read 2026-12-19.

## What it is

- **Project:** KeePassXC Team
  (<https://github.com/keepassxreboot/keepassxc>).
- **Language and licence (resolved):** C++ (Qt), GPL-2.0-or-GPL-3.0
  for the project code — `COPYING` head: "either version 2 or
  version 3" — with per-file terms for third-party parts
  (`LICENSE.BSD`, `LICENSE.MIT`, `LICENSE.LGPL-*` etc. sit beside
  it). Resolves the CSV's "Other" (GitHub) flag.
- **Scope:** KDBX3/KDBX4 vault file, GUI + `keepassxc-cli`,
  browser integration, FdoSecrets (Secret Service) mode, SSH agent,
  hardware-key (challenge-response) unlock, TOTP, autotype.

## Ideas worth taking

- **CLI/GUI parity over one file format.** consider. `src/cli/`
  (`Add`, `Analyze`, `AttachmentExport`, ...) operates on the same
  databases as the GUI (`src/gui/`); there is no headless-only
  second-class store. tam-ring's CLI-first shape (P01-P06) plus a
  future picker (P07) should meet this bar.
- **Lock triggers: idle, screen lock, user switch, minimize.**
  consider (P06/P07). `Config::Security_LockDatabaseIdle`,
  `...OnScreenLock`, `...OnUserSwitch`, `...Minimize` in
  `src/core/Config.cpp`, wired in `ApplicationSettingsWidget.cpp`.
  A tam-ring unlock cache (if Fred chooses one) should lock on the
  same visible events, with quick-unlock as a separate factor
  (`src/quickunlock/`), never silently.
- **Browser integration with per-site access control.**
  consider. `src/browser/BrowserService.cpp` +
  `BrowserAccessControlDialog`: the browser asks, the user approves
  per site, credentials are released only to approved origins.
  The approval prompt is the security feature; the protocol is
  secondary. (Cf. browserpass.md for the narrower host-only model.)
- **FdoSecrets: the vault app also serves Secret Service.**
  consider (P05) — explicitly dependent on Fred's bus-ownership
  question. `src/fdosecrets/FdoSecretsPlugin.cpp` exposes the
  unlocked database as `org.freedesktop.secrets` while KeePassXC
  runs. tam-ring must coexist with or replace that owner, not fight
  it for the bus name; the research file leaves this open.
- **Challenge-response hardware keys as a composite-key factor.**
  consider (P08). `Config::LastChallengeResponse`, `src/keys/`
  (YubiKey etc.). A second factor that multiplies, per keepass.md.
- **`keepassxc-cli analyze` (was: database health report).**
  consider (P06). `src/cli/Analyze.cpp` reports weak/exposed
  entries. Same `doctor` instinct as gopass's `fsck`.

## Things to avoid

- **Qt GUI as a runtime requirement** for a CLI token tool. The
  format knowledge in `src/format/` is the prize, not the widget set.
- **Auto-type via XTest** (`src/autotype/`) as a delivery mechanism
  on Wayland; same objection as rofi-pass/passhole.
- **Importing the whole KDBX crypto surface** (KDBX3's AES-KDF and
  Salsa20 inner stream included) without Fred deciding the format.
  Read `src/format/`; do not vendor it.
- **The settings sprawl** (`src/core/Config.cpp` runs to hundreds of
  keys). P01's "each setting once, validated" is the right scale.

## Where to look

- `src/format/`: KDBX3/KDBX4 headers, KDF, inner/outer ciphers.
- `src/cli/`: the headless command set.
- `src/{fdosecrets,browser,quickunlock,sshagent}/`: integrations.
- `COPYING`, `CMakeLists.txt` (version): licence resolution.
