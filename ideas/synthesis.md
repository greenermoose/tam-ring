# Synthesis: best ideas from the credential-program reports, by topic

Date: 2026-12-19. This gathers the best ideas from every deep report in this directory (182 per-program reports, one per row of
`linux-authorization-credential-programs-2026-12-19.csv`) by topic, and is the place to start (`README-ideas`). It updates the proto-synthesis in
[linux-authorization-credential-programs-research-2026-12-19.md](linux-authorization-credential-programs-research-2026-12-19.md) (lessons 1–10, open questions 1–9) with what per-program reading actually found.
Verdicts and plan refs (P01–P09) are carried from the reports: `adopt` has/will get a plan place, `consider` needs closer look or Fred's view, `reject` is decided against.
Nothing here records a new design decision; dependent items stay proposals until Fred decides.

Counts across the 182 reports: 166 `adopt` verdict bullets (in 90 files), 395 `consider`, 10 `reject` under `## Ideas worth taking` (262 whole-word `adopt` mentions in 130 files overall). Plan-tagged `adopt` bullets (a bullet may cite multiple plans): P01 ×22, P02 ×29, P03 ×11, P04 ×37, P05 ×15, P06 ×38, P07 ×4, P08 ×10, P09 ×8 — weight in hardening (P06), access/renewal (P04), store (P02).
Plans ([../plans/README-plans](../plans/README-plans)): P01 foundation/config, P02 token store MVP, P03 authorize+PKCE, P04 access and renewal, P05 device flow and keyring, P06 hardening, P07 graphical polkit agent, P08 console polkit agent, P09 pinentry and askpass.

## 1. Secret Service ownership and interop, incl. portal sandbox path

`org.freedesktop.secrets` has one owner at a time; ownership is visible either/or, never quiet takeover. Modern template: oo7 workspace (daemon, client crate, CLI, portal, helpers), Arch-packaged providing that name ([oo7-daemon.md](oo7-daemon.md), [oo7-crate.md](oo7-crate.md)).

Best ideas:

- **Decomposition as menu, not merger** — `consider` (P05, P09), oo7-daemon: borrow broker/prompt/store split only if provider role adopted; tam-ring is one C command today.
- **Libsecret-file interop as migration** — `adopt` (P05) oo7-daemon legacy-keyring path; crate twin `consider` (P02/P05): sandbox-aware backend choice with logged fallback, host-to-sandbox migration as library function, checked vs unchecked loading, typed attributes.
- **One backend interface chosen by environment** — `consider` [libsecret.md](libsecret.md): named schemas/typed values, async+sync wrappers, prompt delegated out (`consider`, P09). Shipping is Fred's question, hence not `adopt`.
- **`secret-tool` as reference probing CLI** — `adopt` (P05, P06), libsecret. **Mock prompter so every D-Bus path is testable** — `adopt` (P09), oo7-daemon.
- **Sandboxed apps never touch session bus** — portal path: libsecret/oo7 switch sandboxed apps to encrypted file keyed via `org.freedesktop.portal.Secret`, with host↔sandbox migration (`consider`, P02/P05). Not optional: it is how sandboxed clients reach secrets.
- **Compat shim lesson** — KWallet keeps legacy `org.kde.kwalletd` in front of ksecretd ([kwallet.md](kwallet.md), [kf6wallet.md](kf6wallet.md)): old names keep working in front of new store.

Conflicts: oo7, KeePassXC FdoSecrets (`consider`, P05 — explicitly dependent on bus-ownership answer; [keepassxc.md](keepassxc.md), [keepassxc-fdo-secrets.md](keepassxc-fdo-secrets.md)), gopass/pass bridges ([pass-secret-service-grimsteel.md](pass-secret-service-grimsteel.md), [pass-secret-service-mdellweg.md](pass-secret-service-mdellweg.md), [gopass-secret-service.md](gopass-secret-service.md)), secretsd, rosec all claim the same name. Bridge-in-front-of-trusted-store and standalone vault are different products making same claim.

Avoid: claiming name by default; testing only raw D-Bus instead of real clients (libsecret, QtKeychain, python-keyring, go-keyring, keyring-rs — [secret-service-crate.md](secret-service-crate.md), [dbus-secret-service-crate.md](dbus-secret-service-crate.md), [keyring-rs.md](keyring-rs.md), [go-keyring.md](go-keyring.md), [qtkeychain.md](qtkeychain.md), [python-keyring.md](python-keyring.md)); silent backend fallbacks changing where secrets live; reviving per-app path ACL prompts (tried, removed — UX, not boundary).

## 2. Unlock model without OS-login password

Rootstock login passwords out of scope, so tam-ring needs own unlock: passphrase and/or hardware key, lazy unlock on first use, auto-lock on logind lock/sleep, visible locked state, TPM strictly optional.

Best ideas:

- **Lazy, per-key cache control** — gpg-agent separate TTLs per key class (`consider`, P09); ssh-agent per-key lifetime at load (`adopt` as policy shape, P06) ([gpg-agent.md](gpg-agent.md), [ssh-agent.md](ssh-agent.md)). One global timeout is blunt version.
- **Idle-timeout locking** — KeePassXC `Security_LockDatabaseIdle` (`consider`, P06/P07, [keepassxc.md](keepassxc.md)). **Challenge–response enrolment** — KeePassXC `LastChallengeResponse`/keys (`consider`, P08): hardware-key-as-unlock-part shape (§8).
- **External key sources by specifier** — secretsd `external_keys.py` (`consider`, P02, [secretsd.md](secretsd.md)). **PAM unlock exists opt-in** — rosec `contrib/pam/pam_rosec.c` proves shape, doesn't settle wanting PAM module ([rosec.md](rosec.md)).
- **Signal hooks, not polling** — PAM session + logind lock/sleep/seat are unlock/auto-lock hooks ([systemd-logind.md](systemd-logind.md), [linux-pam.md](linux-pam.md), [polkit.md](polkit.md)).

Conflicts: gpg-agent `--preset-passphrase` (`consider`) trades prompt for scripts; idle locking trades convenience for shorter open window; memory-only tokens (re-login each boot, §4) strict end vs persisted refresh convenient end. Reports don't pick — Fred's question 3 (§10).

Avoid: TPM sealing as only path (much old fleet lacks TPM2); silently binding unlock to rootstock login password; invisible locked state (gcr-ssh-agent listed-but-can't-sign anti-pattern, [gcr-ssh-agent.md](gcr-ssh-agent.md)); silent never-lock defaults.

## 3. Visible identity, scope, expiry + honest security model

Once unlocked, same-session processes can generally read secrets via API; labels/attributes commonly unencrypted. Several projects state this plainly; tam-ring should too. Visibility is compensating control: show account/audience/expiry without visiting each app.

Best ideas:

- **One-line-per-profile inventory** — aws-vault listing (`adopt`, P04, [aws-vault.md](aws-vault.md)): identity at glance, same instinct as tam-pane window tags.
- **Structured `info -j` with version + dump/restore** — `adopt` (P06, [pizauth.md](pizauth.md)): versioned shape scripts can rely on; dump/restore is exit ramp in miniature (§6).
- **Notify hooks surface re-auth** — pizauth `error_notify_cmd`/event cmds (`consider`, P06; timeout discipline `adopt`, P06). Failed notify must be visible, not swallowed. **Syslog token events** — `consider` (P04, [oama.md](oama.md)).
- **Vault auditing itself** — KeePassXC `Analyze` weak/exposed report (`consider`, P06, [keepassxc.md](keepassxc.md)) beats consent prompt. **Per-account scopes/login_hint/redirect_uri shown** — `adopt` (P01, pizauth) doubles as granted-record.

Conflicts: consent-prompt designs (path ACLs, prompt-on-access) present as security but are UX — reports unanimously demote. Visibility designs accept same-session readability, spend effort on seeing state. oo7 carries warning explicitly (`consider`, P06/P08).

Avoid: security-theatre prompts; hiding expiry/scope behind per-app visits; plaintext attributes without docs saying so; `saved` indicator staying green after failed write/refresh.

## 4. Token lifecycle: PKCE, device, refresh rotation, error classes, three contracts

Core job (P02–P05). Strongest reports: pizauth (11 adopt mentions), oama (9); oidc-agent daemon comparator.

Flows:

- **PKCE S256 + random state** — `adopt` (P03, [oama.md](oama.md)); pizauth 32-byte `state` (`adopt`, P03); no URI fragments (`adopt`, P01, [pizauth.md](pizauth.md)).
- **Random free loopback port default** — `adopt` (P03, oama); **fixed `http_listen`** — `adopt` (P01 validates, pizauth), needed for `ssh -L` remote (oama `adopt` P03) and fixed-redirect providers.
- **Device code RFC 8628** — `adopt` (P05, oama `authorize --device`; oidc-agent device `adopt` P05, [oidc-agent.md](oidc-agent.md)). Browserless fallback is settled practice.
- **Presets as data** — `adopt` (P04) oama google/microsoft+tenant, oidc-agent `oidc-gen`, pizauth preset scopes/login_hint. **Refresh lead time 90s** — `adopt` (P01, P04, pizauth `refresh_before_expiry`); refresh-or-reauth by expiry each time `adopt` (P04, [kubelogin-int128.md](kubelogin-int128.md)).
- **Transient vs permanent errors** — `adopt` (P04, pizauth): retry transient, surface permanent (expired refresh → user re-auth). **System trust store HTTPS** — `adopt` (P02, pizauth). **Each setting once** — `adopt` (P01, pizauth): duplicate keys are errors.

Three client contracts: (1) **stdout token/header** — oidc-agent `oidc-token` modes (`consider`, P04); simplest, leaks if caller stores it. (2) **JSON expiring credentials** (ExecCredential/`credential_process`) — kubelogin shape, `consider` (P04) as contract without K8s wrapping; tokens out of parent env. (3) **exec child with env credentials** — aws-vault (`consider`, P04), granted (`consider`, [granted.md](granted.md)); mail-bridge proxy fallback for no-XOAUTH2 clients ([email-oauth2-proxy.md](email-oauth2-proxy.md), [davmail.md](davmail.md)).

Storage is part of contract: pizauth memory-only; Granted/aws-vault OS keychain; oama keyring-or-GPG via stdin (`adopt`, P02 — never argv, cf. [pass.md](pass.md) `adopt` P02); `client_id_cmd`/`client_secret_cmd` (`adopt`, P05, oama) keep client secret out of tam-ring store. Kubelogin cache key includes issuer+client (`adopt`, P02). Vend access token, not ID token (`consider`, P04, kubelogin) — some APIs reject ID tokens.

Conflicts: daemon (oidc-agent/pizauth refresh once visibly) vs one-shot (oama no daemon `adopt` P01–P04). Reports support hybrid, but tam-ring one-shot today keeps daemon half `consider` (oidc-agent small-verbs-over-agent `consider` P04/P05). SAML-to-STS is adapter shape, not tam-ring flow ([saml2aws.md](saml2aws.md), [gimme-aws-creds.md](gimme-aws-creds.md)).

Avoid: plaintext token caches; tokens in argv/long-lived shell exports (awsume sourced wrapper cautionary, §9); no `revoke` verb — pizauth `revoke <account>` `consider` (P06) because forgetting must be verb.

## 5. Helper protocols (git/docker/cargo)

Speaking existing protocol = cheapest interop: host tool works unchanged. Cargo model ranked richest.

- **Read vs publish distinct** — `consider` (P04/P05, [cargo-credential-providers.md](cargo-credential-providers.md)): readable provider must not silently publish. **Ordered chain, later wins, named plainly** — `consider` (P04/P05); **errors through chain, not empty** — `consider` (P05). **Versioned hello handshake** — `consider` (P06).
- **Private registries require provider** — `adopt` (Cargo); **silent plaintext default `reject`** even historical.
- **Git helper** — get/store/erase, protocol+host key ([git-credential-libsecret.md](git-credential-libsecret.md), [git-credential-oauth.md](git-credential-oauth.md) 5 adopts, [git-credential-manager.md](git-credential-manager.md)). **Docker/containers** — docker-credential-secretservice/pass + `auth.json` ([docker-credential-secretservice.md](docker-credential-secretservice.md), [docker-credential-pass.md](docker-credential-pass.md), [containers-auth-json.md](containers-auth-json.md)).
- **`id in, value on stdout` provider contract** — summon `consider` (P05/P06, [summon.md](summon.md)): tam-ring could *be* summon provider via one adapter. **References in committable config** — summon `!var`, vals ([vals.md](vals.md)), chamber/envchain named sets ([chamber.md](chamber.md), [envchain.md](envchain.md)).

Conflicts: git per-host, Cargo per-registry-operation, summon per-name shapes. Serving all three = three adapters over one store; policy differences (read/publish, cache) must not flatten to one verb. Env injection visible to same-user processes; file delivery/short lifetimes mitigate, never eliminate (§3).

Avoid: silent plaintext fallbacks (git store files, `cargo:token`, base64 `auth.json`) — loud+named if exists; `eval` agent discovery (runtime socket §7); secrets on argv.

## 6. File format, crypto backend (gpg vs age), exit ramps, sync

Inspectable local file you can leave beats account you must trust. Strongest models: pass-format (one file/secret, git history), KDBX (single vault, CLI+GUI parity); age strongest new-format candidate. GPG vs age explicitly Fred's question 5 (§10) — format items `consider` unless reports say `adopt`.

- **`umask 077` default; stdin/stdout never argv; unset caller `GIT_*`** — `adopt` (P02, [pass.md](pass.md)).
- **Spec separate from implementation** — `consider` (P02, [age.md](age.md)); documented format outlives author (rage second implementation, [rage.md](rage.md)). **Recipient stanzas wrap one file key** — `consider` (P02/P06, age; same shape sops multi-recipient wrapping `consider` P02/P06, [sops.md](sops.md)) — precondition for recovery key (§2).
- **Keys readable, values encrypted** — `consider` (P01/P02, sops): diffable in git (ejson same lesson, [ejson.md](ejson.md)). **SSH keys as recipients** — `adopt` as interop knowledge (P02, age). **Plugin recipients by binary naming** — `consider` (P05, age).
- **Versioned store, transactional upgrades** — `consider` (P02) secretsd schema-versioned SQLite re-encrypting upgrades ([secretsd.md](secretsd.md)): discipline transfers whatever format picked. **CLI/GUI parity one format** — `consider` KeePassXC `src/cli/` over KDBX ([keepassxc.md](keepassxc.md)): KDBX import/support avoids lock-in.
- **Honest obituary exit-ramp model** — `adopt` (P06, [awsume.md](awsume.md)): README "no longer actively maintained", points to AWS CLI. tam-ring documents exit when not right tool; export works when project dies (Buttercup/rofi-pass lessons, [buttercup.md](buttercup.md), [rofi-pass.md](rofi-pass.md)). **Dump/restore** — `adopt` (P06, pizauth, §3).

Conflicts: pass/GPG per-dir `.gpg-id` (`consider`, pass) vs passage/age ([passage.md](passage.md)) vs KDBX vs sops. Reports converge not on one format but on deciding explicitly + import/export others. Sync three ways: none/local, user-chosen/self-hosted (Enpass, Vaultwarden boundary — [enpass.md](enpass.md), [vaultwarden.md](vaultwarden.md)), vendor cloud (product with recovery/sharing/passkeys, not toggle). Stateless derivation (LessPass/Spectre) is mode not vault: rotation/revocation/notes/TOTP/app-passwords don't fit ([lesspass.md](lesspass.md), [spectre.md](spectre.md)).

Avoid: edit-decrypt-re-encrypt in user editor (`reject` P02 sops — editor sees plaintext); age as drop-in gpg without solving key management (age report warning); Electron/Flutter core (§9); author-only-readable format.

## 7. IPC/environment: agent socket, separate prompt, env injection

Three shapes: D-Bus (Secret Service compat §1), stable runtime socket own protocol (ssh-agent shape), files with references resolved on demand. Prompting always separate process.

- **Prompting separate program** — `adopt` (P09 pinentry, [gpg-agent.md](gpg-agent.md)); `adopt` (P07/P08/P09 auth-agent pattern, [polkit.md](polkit.md)). Daemon never draws UI.
- **Cancel first-class; registration renewed** — `adopt` (P07/P08, polkit). **Text listener peer of graphical** — `adopt` (P08, polkit): VT/SSH first-class console prompt.
- **Runtime-dir socket, lazy start** — `adopt` (P02, gpg-agent): native discovery, no `eval` files. **Protocol documented separate from code** — `adopt` (P06, [ssh-agent.md](ssh-agent.md)).
- **Sign without exposing key** — `consider` (P05, ssh-agent): transferable to vending tokens not refresh tokens. **Confirm-before-use + destination constraints** — `consider` (P06/P09, ssh-agent) as named policy shapes.
- **Policy by action, implicit outcomes per context** — `consider` (P07, polkit): signals config not code. **Protocol-independent holding** — `consider` (P02/P05, gpg-agent): one store behind gpg/ssh/token fronts.
- **Extension points** — pass extensions dir `consider` (P06, [pass.md](pass.md)) small-scale Lua seam (research lesson 9): provider/notify scripts, secrets never script-visible default.

Conflicts: D-Bus-everything vs socket-everything vs files-everything — settled plural: D-Bus where compat demands, runtime socket own protocol, files references. Env injection underneath as delivery last resort — named set → child only, visible same-user, mitigated short lifetimes/file delivery (§3, §5).

Avoid: daemon drawing UI; un-cancellable prompts; `eval` discovery; env as store (vs delivery); scripts seeing secrets default.

## 8. Hardware/passkeys/TOTP scope

Hardware = library problem solved: link libfido2, wrap enrolment/PIN/reset, don't reimplement CTAP. TOTP in existing encrypted store, no new format.

- **Link library, don't implement CTAP** — `consider` (P02, [libfido2.md](libfido2.md), C BSD-2-Clause, caller passes RP/challenge/user). `consider` because scope Fred's Q7 (§10). **Caller owns policy, library transport** — `consider` (P02): HID/NFC/PC/SC under one API. **Fuzz/regression corpora in-tree** — `consider` (P06). **Callback errors in tools** — `consider` (P09): enrolment errors promptable events.
- **TOTP otpauth URIs in existing store** — adopt-shaped [pass-otp.md](pass-otp.md) (3 adopts); [oathtool.md](oathtool.md) reference engine.
- **Hardware-held TOTP exists** — Yubico Authenticator ([yubico-authenticator.md](yubico-authenticator.md)): FIDO2-only misses keys; OnlyKey clock quirks ([onlykey-app.md](onlykey-app.md)) show vendor variance.
- **PKCS#11 generic path** — p11-kit/OpenSC, SoftHSMv2 test double ([p11-kit.md](p11-kit.md), [opensc.md](opensc.md), [softhsmv2.md](softhsmv2.md)); systemd-creds explicit combinable key choice (`consider` P02/P09, [systemd-creds.md](systemd-creds.md)) + name-bound ciphertext (`consider` P02) policy versions.

Conflicts: rosec bundles FIDO2 (opt-in uhid), live TOTP, SSH agent one daemon (provider ideas `consider`, scope rejected whole [rosec.md](rosec.md)) vs pass-otp TOTP-inside-pass. Reports favour second: features in one store, hardware via libraries.

Avoid: implementing CTAP ourselves; TOTP seeds on command line (process lists); vendor licence assumed open unread (OnlyKey §9); TPM-only sealing (§2).

## 9. Headless/old-hardware floor + licence filter

Floor: daemon-less/tiny C/Rust/Go tool without desktop session. Ceiling avoid: Electron/.NET/Java core. Licence: read LICENSE, apply filter before borrowing beyond ideas.

Floor ideas: **no-DE Secret Service backend** secretsd Python+SQLite session-bus-only ([secretsd.md](secretsd.md)) — shape + limits (plaintext attrs; "tests pass: lol what tests"). **oo7 headless answer** for SSH/no-session (`consider` P05, [aws-vault.md](aws-vault.md)). **One-shot needs no daemon** oama (`adopt` P01–P04). **Test doubles** SoftHSMv2 + libfido2 corpora (`consider`). **Weight classes**: pizauth Rust/oidc-agent C/Go fit; Electron/.NET/Java heavy (Leapp/AuthPass counter-examples [leapp.md](leapp.md), [authpass.md](authpass.md)).

Licence filter (`reject` code reuse unless noted):

- **BUSL-1.1 source-available not open** — Vault ≥1.15 + agent ([hashicorp-vault.md](hashicorp-vault.md), [vault-agent.md](vault-agent.md)): learn separation, don't copy. OpenBao MPL-2.0 fork resolves cleanly ([openbao.md](openbao.md)).
- **Open-core file-level reading** — Infisical/Authentik/ZITADEL/Teleport/Bitwarden (Secrets Manager source-available Bitwarden License v1.0, understated as "open-core") ([infisical.md](infisical.md), [authentik.md](authentik.md), [zitadel.md](zitadel.md), [teleport.md](teleport.md), [bitwarden.md](bitwarden.md), [bitwarden-secrets-manager.md](bitwarden-secrets-manager.md)). "Open" CLIs fronting proprietary services (1Password/Dashlane/NordPass): CLI licence ≠ service ([1password.md](1password.md), [dashlane-cli.md](dashlane-cli.md), [nordpass.md](nordpass.md)).
- **Bare text ≠ grant** (§10 unresolved): ideas/protocols only until resolved (greetd GPL-3.0-only model, [greetd.md](greetd.md)).

Conflicts: headless floor and licence-clean overlap imperfectly (rosec MIT upstream, AUR claimed GPL-3.0-or-later §10 — check tree never packaging alone); licence-clean can still be heavy, tiny can be blocked.

Avoid: Electron/.NET/Java core; badges/AUR/registry over LICENSE; "no licence found" as permissive; bundling BUSL deps.

## 10. Corrections to CSV, unresolved licences, Fred's open decisions

### Corrections (grounded in report source reading)

- **awsume unmaintained** — README "no longer actively maintained", directs to AWS CLI; CSV "Maintained" wrong ([awsume.md](awsume.md), 4.5.7).
- **summon MIT not Apache-2.0** — LICENSE verified ©2020 CyberArk; CSV conflict resolves MIT ([summon.md](summon.md)).
- **mutt_oauth2.py in Mutt contrib** — `contrib/mutt_oauth2.py` gitlab.com/muttmua/mutt, not own project ([mutt-oauth2-py.md](mutt-oauth2-py.md)).
- **Secret-service crates moved** — secret-service-rs + dbus-secret-service now open-source-cooperative (hwchen redirects), MIT OR Apache-2.0 ([secret-service-crate.md](secret-service-crate.md), [dbus-secret-service-crate.md](dbus-secret-service-crate.md)).
- **secretsd MIT upstream** — LICENSE+setup.py verified, resolves CSV "Not verified" ([secretsd.md](secretsd.md)). **rosec MIT upstream** — LICENSE verified ©2025; AUR GPL-3.0-or-later not in tree, unresolved downstream ([rosec.md](rosec.md)).

### Unresolved licences (ideas only, no code reuse)

- [accountsservice.md](accountsservice.md): COPYING GPLv3 text vs `src/user.c` GPLv2-or-later header.
- [gcr-ssh-agent.md](gcr-ssh-agent.md): `meson.build` `GPL2+` vs distro/CSV LGPL-2.1-or-later.
- [git-credential-netrc.md](git-credential-netrc.md): help "BSD" vs tree COPYING GPL-2.0-only, no header.
- [keychain.md](keychain.md): LICENSE GPLv3 text (35,149 bytes verified) vs CSV GPL-2.0 older packaging.
- [rofi-pass.md](rofi-pass.md): GPL-3.0-only, no "or later" in header.
- [onlykey-app.md](onlykey-app.md): unclear secondary — don't treat open without LICENSE. Proprietary CLIs no public LICENSE (1Password/Enpass/NordPass/GCloud/StrongDM/Akeyless: [1password.md](1password.md), [enpass.md](enpass.md), [nordpass.md](nordpass.md), [google-cloud-cli.md](google-cloud-cli.md), [strongdm.md](strongdm.md), [akeyless.md](akeyless.md)) — service terms govern. [keepass.md](keepass.md): "GPL" variant-unspecified secondary flag (KeePassXC separately verified).

### Fred's open decisions (research nine, reframed)

1. **Agent/vault/bridge first?** oo7 decomposition `consider` (P05/P09), pass bridges bridge-first, tam-ring one-shot today (§4). Open; catalog suggests agent/bridge-first.
2. **Own/delegate/coexist `org.freedesktop.secrets`?** KeePassXC/libsecret items `consider` *because* undecided (§1), portal path either way.
3. **Unlock?** Passphrase vs hardware vs TPM-optional; memory-only vs persisted refresh. TTLs/lifetimes/name-bound/multi-recipient all `consider` pending (§2, §6, §8).
4. **Consumers first?** Mail XOAUTH2, git (§5), cloud CLIs, browser fill, generic header (§4 contracts)? Presets-as-data `adopt` P04 cheap to extend after.
5. **Format/backend?** pass/KDBX/age/import-only; GPG or age? Format items `consider` pending (§6).
6. **Sync?** None/local, user-chosen, self-hosted (Vaultwarden/OpenBao), vendor cloud? Reports favour user/self-hosted (§6); undecided.
7. **Passkey/TOTP?** Generate in tam-ring, seeds where, otpauth import (pass-otp least-risk §8), FIDO2 enrolment via libfido2 `consider` P02?
8. **Lua surface?** Providers/hooks/picker — scripts never see secrets default (lesson 9 stands; pass-ext/summon precedents §5, §7).
9. **Boundary/cloud defaults?** Separate counting + cloud-as-comparator pending Q2–3 answers — still unanswered; kept throughout here.

