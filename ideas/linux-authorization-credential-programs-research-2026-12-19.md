# Authorization and credential programs for Linux — research for tam-ring

Date: 2026-12-19. Companion spreadsheet:
`linux-authorization-credential-programs-2026-12-19.csv` (same directory).

> **Updated output:** This file is the initial catalog summary and input.
> For the source-checked findings across all 182 per-program reports,
> start with [synthesis.md](synthesis.md). The CSV remains the catalog
> of record.

Fred named the Tamlinux component **tam-ring**. All lessons and relevance
notes below are framed for tam-ring: a holder/agent for application
passwords, secrets, and OAuth2/OIDC access tokens on Tamlinux (Arch-based
Wayland desktop, tam-pane compositor, tam-last terminal, old computers).
Passwords for logging into the rootstock operating system itself are out of
scope; PAM/login/identity-provider/browser systems appear only in a clearly
labelled boundary category, counted separately. Cloud-synced password
managers are included (default, pending Fred's answer). No Tamlinux design
decision is recorded here — everything in the lessons/open-questions
sections is a proposal.

## Executive summary

- **182 rows total: 154 in main scope + 28 adjacent/boundary** (counted
  separately). The long tail is sampled, not a census.
- The market splits into jobs tam-ring should not try to merge blindly:
  (1) a session secret store other apps talk to (Secret Service daemons),
  (2) a human password vault (pass/KeePassXC/Bitwarden shape),
  (3) an OAuth2/OIDC token agent that refreshes and vends short-lived
  tokens (oidc-agent/pizauth shape), (4) plumbing that materialises a
  secret into one child process (git/docker helpers, envchain/chamber),
  and (5) server vaults/workload identity (Vault/OpenBao/SPIRE), which are
  possible backends or comparators, not a desktop component.
- The single most load-bearing compatibility fact: the freedesktop Secret
  Service API (`org.freedesktop.secrets`) is the contract most Linux apps
  already use, via libsecret/QtKeychain/python-keyring/go-keyring/
  keyring-rs. Only one provider owns that bus name at a time, so tam-ring
  must explicitly provide it, delegate to an installed provider, or
  coexist visibly with a vault app that owns it.
- Honest security model, stated plainly by several projects: once a
  collection is unlocked, other processes in the same user session can
  generally read its secrets through the API, and labels/lookup attributes
  are commonly stored unencrypted. Per-app path-based ACL prompts were
  tried (old GNOME Keyring Manager) and removed; they are not a boundary.
  tam-ring should say what it does and does not protect, in plain language.
- Token tools converge on three client contracts: print a token/header on
  stdout, return structured expiring credentials as JSON
  (ExecCredential/`credential_process`), or exec a child with credentials
  in its environment. The JSON and exec shapes keep tokens out of shell
  history and parent environments better than export-into-shell.
- The hardest non-code problem is OAuth client registration: whose client
  ID does a desktop token agent use for Gmail/Office 365? No tool in the
  catalog solves it; oama/pizauth users bring their own.
- Licence is a first filter, not a footnote: Vault is BUSL-1.1 since 1.15
  (OpenBao is the MPL-2.0 fork), Infisical/Authentik/ZITADEL/Teleport/
  Bitwarden all have open-core or relicensing splits, and several
  "open" CLIs front proprietary services. Read LICENSE files, not badges.

## Scope, method, limits

Scope: programs that enable OAuth2/OIDC access tokens and manage
passwords/secrets for applications on Linux. Excluded as main scope:
OS login passwords, PAM, login managers, identity-provider servers,
browser built-in password managers (boundary category only).

Method: six parallel research slices (keyring daemons/libraries; password
managers; OAuth2/OIDC token tools; credential helpers/agent foundations;
vaults/passkeys; historical/boundary), each verifying developer,
language(s), repo, and licence against primary sources (project site/repo)
where possible via web search/open on 2026-12-19, then merged, deduped,
and reclassified (see reconciliation note). Nothing was run-tested.
Security/performance claims are the projects' own unless a row says
otherwise. 102 of 182 rows carry a partial-verification flag in
`verification_notes` — typically a licence variant, an org/handle-level
developer, a language mix, or a field resting on packaging/secondary
sources. 17 rows have "No public repo found" (proprietary services,
specifications, dead modules, or an unverified canonical repo) and say so
rather than guessing a URL.

Reconciliation: slices returned 184 rows. Two exact duplicates were merged
(Password Safe kept once as a password manager with its historical-root
note; systemd-creds kept once in boundary). Eight boundary-flavoured rows
returned inside main categories were reclassified to Adjacent/boundary:
Vaultwarden, oauth2-proxy, cert-manager, docker-credential-osxkeychain,
docker-credential-wincred, Pageant, andOTP, FreeOTP. Related-but-distinct
rows kept deliberately and explained in-row: KeePassXC vs KeePassXC
FdoSecrets (Secret Service mode), oo7-daemon vs oo7 crate, KWallet daemon
vs KF6Wallet client API, HashiCorp Vault vs Vault Agent, libfido2 vs
fido2-tools, smallstep step CLI vs `step oauth`, and the two different
`kubelogin` projects (int128 generic OIDC vs Microsoft Azure).

## Counts by category (reconciled with CSV)

| Category | Rows |
|---|---:|
| Secret Service / keyring daemon | 10 |
| Credential library / API | 16 |
| Password manager | 27 |
| OAuth2/OIDC token tool | 28 |
| Credential helper / plumbing | 16 |
| Encryption / agent foundation | 12 |
| Vault / workload secrets | 20 |
| Passkey / FIDO2 / TOTP | 9 |
| Historical / dead / influential | 16 |
| **Main scope subtotal** | **154** |
| Adjacent / boundary (separate) | 28 |
| **Total** | **182** |

## Category sections

### Secret Service / keyring daemons (10)

gnome-keyring, KWallet (ksecretd/kwalletd6), oo7-daemon, KeePassXC
FdoSecrets, two pass-secret-service bridges (grimsteel/Rust,
mdellweg/Python), gopass-secret-service, secretsd, rosec,
himitsu-secret-service. Ideas: oo7 (Rust workspace: daemon + client crate
+ CLI + portal + helpers, per-item encrypted files) is the closest modern
template, and Arch already packages it providing `org.freedesktop.secrets`;
whether it is GNOME/Fedora's official gnome-keyring replacement was not
primary-verified here. Bridges put the API in front of a store the user
already trusts (pass/GPG, gopass, Himitsu) — tam-ring could be a
bridge/router first and a vault second. secretsd (Python + SQLite, no
desktop dependency) shows the headless floor for old hardware and its
limits (plaintext attributes). rosec shows aggregation scope creep
(local + cloud vaults + SSH agent + TOTP + passkeys behind one daemon):
borrow the provider-plugin idea, not the surface area. KWallet keeping the
legacy `org.kde.kwalletd` API alive in front of ksecretd is the compat-shim
lesson.

### Credential libraries / APIs (16)

libsecret, KF6Wallet, QtKeychain, python keyring, SecretStorage,
zalando go-keyring, 99designs keyring (stale; lox fork noted), keyring-rs,
oo7 crate, secret-service and dbus-secret-service crates, libsecret-rs
(maintenance-only), @napi-rs/keyring, keytar (archived 2022-12-15),
java-keyring, swiesend secret-service (Java). Ideas: these libraries, not
raw D-Bus, are what apps actually call; their shared shape is
service+user → secret, with backend fallbacks that can silently change
where a secret lives. The sandbox path is not optional: libsecret and the
oo7 crate switch sandboxed apps to an encrypted file keyed through the
`org.freedesktop.portal.Secrets` portal, with migration between backends.
tam-ring conformance testing should run these clients, not just D-Bus
calls. Maintenance signals matter: prefer oo7/secret-service/keyring-rs
(Rust), libsecret (C), SecretStorage (Python probing) over archived keytar
or stale 99designs keyring.

### Password managers (27)

Local/file-first: pass, gopass, passage, QtPass, rofi-pass
(unmaintained), Browserpass, passhole, KeePass (original), KeePassXC,
AuthPass, KeeWeb, GNOME Secrets, Password Safe, Seahorse, KWalletManager.
Cloud-synced: Bitwarden, 1Password, Proton Pass, Enpass, NordPass,
Dashlane CLI, LastPass CLI, Padloc, Passbolt. Stateless derivation:
LessPass, Spectre (formerly Master Password). Buttercup is
archived/closed. Ideas: a file you can inspect beats an account you must
trust for a local-first v1 — pass-format (one encrypted file per secret,
git history) and KDBX (single vault file, CLI+GUI) are the two strongest
models, and import/support for both avoids lock-in. GPG (pass) vs age
(passage) is a user-visible crypto-backend choice; decide explicitly.
CLI + GUI + fast keyboard picker parity is expected, with Wayland-native
typing/clipboard (not rofi-pass's xdotool assumptions) and a narrow
browser-fill protocol (Browserpass native host). Cloud sync is a product
(account recovery, sharing, passkeys, SSH agent), not a toggle; the
middle path — encrypted vault synced via user-chosen storage or a
self-hosted server (Enpass, Vaultwarden in boundary) — fits Tamlinux
better than running a cloud. Stateless derivation is a mode, not a vault:
rotation, revocation, notes, TOTP seeds, and app passwords do not fit.
Electron/Flutter vaults are footprint counter-examples for old hardware.
Project death (Buttercup, rofi-pass) makes export/interop a trust feature.

### OAuth2/OIDC token tools (28)

Agent daemons: oidc-agent, pizauth. One-shot: oauth2c, oauth2l,
`step oauth`. Cloud SSO getters: gimme-aws-creds, aws-vault (ByteNess
fork; 99designs original abandoned), Granted (now fwd:cloudsec),
saml2aws, aws-sso-util, awsume, Leapp (release-stale, Electron),
okta-aws-cli, vendor CLIs (aws sso, gcloud auth — no public source,
az login, gh auth). Kubernetes exec plugins: kubelogin (int128),
kubelogin (Azure), aws-iam-authenticator. Git: git-credential-oauth,
Git Credential Manager. Mail bridges: oama, mutt_oauth2.py (canonical
repo unverified), email-oauth2-proxy, DavMail, hydroxide. Also
cloudflared access. Ideas: daemon shape (refresh/re-auth once, visibly)
with a one-shot diagnostic mode; where secrets live is an explicit choice
(pizauth memory-only, Granted/aws-vault OS keychain, oama keyring/GPG,
plaintext caches are the anti-pattern); PKCE loopback is the desktop
default, device code the browserless fallback, SAML-to-STS still needs an
adapter; pizauth's notify hook surfaces re-auth instead of silent sync
failure; bridges that proxy the protocol may be kinder than a token API
for mail clients without XOAUTH2. Weight: pizauth (Rust), oidc-agent (C),
Go CLIs fit old hardware; Electron/.NET/Java are the heavy end.

### Credential helpers / plumbing (16)

git-credential-libsecret/-cache/-store/-netrc, docker-credential-pass/
-secretservice, containers auth.json (Podman/Buildah/Skopeo), Helm
registry login, Cargo credential providers, Twine keyring, chamber,
envchain, summon, vals, Funtoo keychain, gcr-ssh-agent. Ideas: speaking
existing protocols (git helper, docker-credential-*, Secret Service
backend) makes git/Podman/Helm/twine/envchain work unchanged — the
cheapest interoperability win. Cargo's provider chain (read-vs-publish
action, cache policy) is the richest model to borrow. Injection converges
everywhere: named set → child process only, references in committable
config (`tam-ring exec <set> -- cmd`, `tam-ring://` references). Env vars
are visible to same-user processes; file delivery and short lifetimes
mitigate, not eliminate. Plaintext fallbacks (git store, cargo:token,
config.json, auth.json base64) must be loud, never silent. Agent
discovery should be native (stable runtime socket), not `eval` files.

### Encryption / agent foundations (12)

gpg-agent, ssh-agent, age, rage, sops, minisign, signify, p11-kit,
OpenSC, SoftHSMv2, tpm2-tools, clevis. Ideas: one agent per user, stable
runtime socket, lazy unlock, visible locked/unlocked state (gcr's
listed-but-can't-sign failure is the anti-pattern), separate prompt
process (pinentry pattern). age (spec separate from code, rage as second
implementation, plugin recipients, SSH-key recipients) is the strongest
vault-format candidate; sops adds multi-recipient data-key wrapping and
diffable encrypted values. minisign/signify cover release signing at a
fraction of PGP's weight. Hardware via PKCS#11/p11-kit/OpenSC, SoftHSMv2
as test double; TPM strictly optional — much of the old-laptop fleet will
lack TPM2, so sealing must never be the only unlock path.

### Vaults / workload secrets (20)

Server vaults: HashiCorp Vault, OpenBao, Infisical, Doppler CLI,
CyberArk Conjur, StrongDM, Akeyless, 1Password Connect, Bitwarden Secrets
Manager. Local agents: Vault Agent, SPIFFE/SPIRE, Teleport, smallstep
step CLI / step-ca. Secrets-in-git/declarative: git-crypt, transcrypt,
BlackBox (abandoned — do not use), ejson, Sealed Secrets, External
Secrets Operator. Ideas: three jobs are mixed in this market and tam-ring
should not be all three — server vaults are comparators/possible backends,
local agents that materialise short-lived credentials (Vault Agent
auto-auth/templating/renewal, SPIRE attestation → short-lived SVID,
Teleport tbot) are closest to tam-ring's shape, and secrets-in-git gives
file-format lessons (ejson diffable values, anyone-with-commit-access can
add-not-read; git-crypt per-recipient GPG vs transcrypt one shared
password is a real security difference). Copy lease discipline and
separation, not scale. Running a CA (step-ca) is a commitment tam-ring
should not assume by default.

### Passkeys / FIDO2 / TOTP (9)

libfido2, fido2-tools, GNOME Authenticator, oathtool (OATH Toolkit),
pass-otp, Yubico Authenticator, Nitrokey App 2, SoloKeys Solo, OnlyKey
App (licence unclear — do not treat as open source without reading its
LICENSE). Ideas: libfido2/fido2-tools (C, BSD-2-Clause) is the clearest
direct building block; wrap/document enrolment/PIN/reset rather than
reinventing CTAP. pass-otp shows the tam-ring-shaped TOTP design
(otpauth URIs in an existing encrypted store, no new vault format);
oathtool is the reference engine; warn against TOTP seeds on a command
line. Hardware-held TOTP (Yubico Authenticator) and vendor-app quirks
(OnlyKey clock) show FIDO2-only support does not cover every key.

### Historical / dead / influential (16)

pwsafe CLI, Figaro's Password Manager, Revelation, MyPasswordSafe,
Password Gorilla, KeePassX (dead Dec 2021; KeePassXC fork succeeded it),
GNOME Keyring Manager, libgnome-keyring, Mozilla NSS cert/key DBs,
OpenID 1/2, OAuth 1.0/1.0a, Mozilla Persona/BrowserID (shut 2016-11-30),
WebID/WebID-TLS, SQRL, FIDO U2F, Firefox Lockwise standalone (ended
2021-12-13). Ideas: a documented single-file format plus CLI face outlives
maintainers and enables forks; separate public metadata from secrets and
plan one-way migration + concurrent access (NSS DBM → SQLite); identity
layers die on adoption/UX, not crypto (OpenID/Persona/WebID/SQRL), but
SQRL rescue codes, OAuth 1.0a sender-constraining, and U2F origin binding
transfer. TrueCrypt omitted (not a credential holder); RoboForm/early
LastPass omitted (only weak secondary history found).

### Adjacent / boundary (28, counted separately)

Identity providers/servers: Keycloak, Dex, Authelia, authentik, ZITADEL,
Ory Hydra, Ory Kratos, Casdoor, Logto. System auth plumbing: polkit,
Linux-PAM, systemd-logind, systemd-homed, systemd-creds, greetd. Browser
managers: Firefox Password Manager, Chromium Password Manager. Desktop
account frameworks: GNOME Online Accounts, KAccounts Integration,
AccountsService. Reclassified comparators: Vaultwarden, oauth2-proxy,
cert-manager, docker-credential-osxkeychain, docker-credential-wincred,
Pageant, andOTP, FreeOTP. Transferable ideas only: polkit's separate
authentication-agent pattern is the healthier prompt model; PAM session +
logind lock/sleep/seat signals are tam-ring's unlock/auto-lock hooks;
systemd-creds name-bound ciphertext and host-vs-TPM key choice; IdP
flows-as-data (authentik), headless store/policy/UI separation (Ory),
event-sourced audit (ZITADEL); browser save/update prompts, generation,
reveal gates, CSV import/export, and delegating storage to the OS secret
service — the slot tam-ring would fill. Running any of these is out of
tam-ring scope.

## Cross-cutting design lessons for tam-ring (proposals only)

1. **Secret Service compatibility first.** Provide, delegate, or visibly
   coexist — but answer the `org.freedesktop.secrets` ownership question
   explicitly, including the portal/sandbox encrypted-file path, and test
   against the real client libraries (libsecret, QtKeychain, python
   keyring, go-keyring, keyring-rs), not just raw D-Bus.
2. **Unlock model without the OS-login password.** Since rootstock login
   is out of scope, tam-ring needs its own unlock story: passphrase,
   hardware key (libfido2/PKCS#11), optional TPM sealing, lazy unlock on
   first use, auto-lock on logind lock/sleep signals, visible
   locked/unlocked state in tam-pane. Never make TPM the only path.
3. **Visible identity, scope, and expiry.** Show account, audience/scope,
   and expiry without visiting each app — the same visibility instinct as
   applied window tags in tam-pane. Per-app consent prompts are UX, not a
   security boundary; say so. A notify hook (pizauth pattern) surfaces
   re-authentication instead of silent failure.
4. **Token lifecycle as the core job.** PKCE loopback + device-code
   fallback, refresh-token rotation, SAML adapter if needed, three client
   contracts (stdout token/header, JSON expiring credentials, exec with
   env), and an explicit answer to one-login-vs-many-scoped-grants.
   Client registration (whose client ID?) needs a documented answer or a
   bring-your-own path.
5. **Speak existing helper protocols.** git credential helper,
   docker-credential-*, Cargo-style provider chain with read-vs-publish
   and cache policy — existing tools then work unchanged. Plaintext or
   session-only fallbacks must be named plainly and shown.
6. **File format and exit ramps.** Inspectable local file(s) (pass-format
   and/or KDBX interop), age vs GPG decided explicitly, documented format
   that outlives the maintainer, export that works when a project dies.
   Sync via user-chosen storage/self-hosted server before any vendor
   cloud; stateless derivation only as a clearly warned mode.
7. **Headless and old-hardware floor.** A daemon that runs without a
   desktop session (secretsd/oidc-agent shape), small C/Rust/Go-class
   footprint, no Electron/.NET/Java weight in the core, SoftHSMv2-style
   test doubles so hardware paths are exercised in CI.
8. **IPC shape.** D-Bus for Secret Service compatibility; a stable
   runtime socket for tam-ring's own agent protocol (ssh-agent shape);
   files for vault/config references resolved on demand. Separate prompt
   process (pinentry/polkit-agent pattern) so the daemon never draws UI.
9. **Lua seam.** Provider definitions and notify hooks are natural Lua
   5.5-written-5.4-compatible scripting surfaces, per Tamlinux convention;
   keep secrets out of script-visible state by default. (xplr-style
   LuaJIT embedding would break the 5.5/5.4 rule — not applicable here,
   noted only as a standing constraint.)
10. **Backup, sync, recovery.** Multi-recipient wrapping (user key +
    recovery key, sops pattern), printed rescue code (SQRL pattern),
    metadata/secret separation, concurrent-access-safe storage, and a
    migration story for gnome-keyring/KWallet/keytar-era entries whose
    naming does not carry over silently.

## Open questions / decisions for Fred

1. Is tam-ring a local agent that can fetch from external vaults, a small
   vault itself, or a bridge/router in front of pass/KeePassXC/gnome-
   keyring first? (This catalog suggests agent/bridge-first.)
2. Does tam-ring own `org.freedesktop.secrets`, delegate to an installed
   provider, or coexist with a vault app that owns it?
3. Unlock: own passphrase, hardware key, TPM-optional sealing, memory-
   only tokens (re-login each boot) vs persisted refresh tokens?
4. Which consumers first: mail (XOAUTH2), git, cloud CLIs, browser fill,
   or generic `Authorization` header for scripts?
5. Vault format: pass-format, KDBX, age-based new format, or import-only
   interop with all three? GPG or age as crypto backend?
6. Sync: none/local-only, user-chosen storage, self-hosted server
   (Vaultwarden/OpenBao), or speaking to existing cloud managers?
7. Passkey/TOTP scope: generate TOTP in tam-ring, store seeds where,
   import formats (otpauth URI, andOTP/Aegis backups), FIDO2 enrolment UX?
8. Lua surface: provider definitions, notify hooks, picker actions — and
   what must scripts never see?
9. Boundary appendix and cloud-synced managers: proceeding under the
   defaults (boundary counted separately, cloud included) pending your
   answers to questions 2–3 from the original ask.

## Sources

Primary sources are the per-row `source_repo_url` values in the CSV
(project repos/sites), checked 2026-12-19, plus: freedesktop Secret
Service specification 0.2 (specifications.freedesktop.org), git-scm.com
credential-helpers documentation, Docker credential-helpers docs,
containers-auth.json(5), Helm registry docs, Cargo Book registry
authentication, twine docs, GnuPG manual, OpenSSH agent-restriction docs,
age/rage/sops/minisign READMEs, OpenBSD signify man page, OpenSC wiki,
systemd-creds man page (freedesktop.org), and distro packaging metadata
(Arch/AUR/Alpine/nixpkgs/Fedora) and registries (docs.rs, PyPI,
pkg.go.dev, Maven) where flagged. Rows resting on secondary/packaging
sources are flagged "(partial)" in the CSV. Nothing was run-tested; no
performance or security claim here is benchmarked or audited.
