# Ideas from GNOME Online Accounts

Checked against the source: gnome-online-accounts 3.58.1
(`meson.build`), commit 564d2106 (2026-12-04), read 2026-12-19.

## What it is

- **Project:** GNOME Online Accounts (GOA), GNOME project,
  <https://gitlab.gnome.org/GNOME/gnome-online-accounts>.
- **Language and license:** C (Meson). `COPYING` fetched and
  verified: GNU Library GPL version 2 or later (LGPLv2+), with the
  full LGPLv2 text in the file. Resolves the CSV's
  "LGPL-2.1-or-later (partial)": it is **LGPL-2.0-or-later**, not
  2.1. `meson.build` agrees: `license: 'LGPL2+'`.
- **Scope:** a D-Bus single-sign-on framework: set up a
  Google/Microsoft/Nextcloud/IMAP account once in GNOME Settings,
  and core apps (Evolution, Shell, GVfs) receive credentials and
  tokens through `goa-daemon`. Account = provider + enabled
  services (Mail, Calendar, Contacts, ...).
- **Status:** active (last activity 2026-12-11).

## Ideas worth taking

- **Account-plus-services model, not per-password entries.**
  consider (P04). `doc/overview.md`: each account exposes services
  (`Goa.Mail`, `Goa.Calendar`, ...); apps filter by the services
  they need and the list can change at runtime when the user
  toggles "Use account for Mail". tam-ring presets (P04) could
  carry the same shape: one grant, several named capabilities.
- **`call_ensure_credentials` as the access verb.** consider (P04).
  Apps ask GOA to ensure credentials (refreshing if needed) rather
  than reading a token file. That is tam-ring's `access`/`renew`
  split in daemon clothing; the on-demand form fits P01-P04.
- **Provider plugins registered by data, one class per provider.**
  consider (P04, P05). `src/goabackend/` holds
  `goagoogleprovider.c`, `goamsgraphprovider.c`,
  `goaowncloudprovider.c`, `goaexchangeprovider.c`, sharing
  `goaoauth2provider.c` (PKCE default via
  `goa_oauth2_provider_get_use_pkce`). tam-ring's preset table is
  the smaller, config-file version of this; keep providers as data
  where possible before writing per-provider code.
- **Presentation identity from the account, not the app.**
  consider (P06). Overview doc: apps should show
  `provider-name`/`presentation-identity` (usually the email) from
  GOA instead of inventing labels. tam-ring's `show` output should
  likewise present one canonical identity per account.
- **Account removal must not destroy app data.** adopt (P04).
  The overview warns apps not to delete data when an account
  object disappears, because a daemon restart removes and re-adds
  objects. tam-ring has no daemon, but the principle transfers:
  a missing/locked store must not be read as "delete the user's
  mail config".

## Things to avoid

- **A resident `goa-daemon` holding tokens for the session.**
  tam-ring is on-demand (oama model); a daemon that must be alive
  for Evolution to work is the pizauth trade-off already rejected.
- **WebKitGTK auth dialogs in the provider path.**
  `goaauthflowbutton.c` / `goaproviderdialog.c` draw UI inside the
  backend. tam-ring keeps prompting separate (P07-P09 polkit /
  pinentry agents) — though whether tam-ring prompts at all is
  Fred's unlock question.
- **GNOME-only coupling.** GOA serves "core applications only"
  (README). tam-ring must serve CLI mail tools and scripts first.

## Where to look

- `doc/overview.md`: account objects, services, credentials.
- `doc/goals.md`, `PROVIDER_POLICIES.md`: scope limits.
- `src/goabackend/goaoauth2provider.c`: PKCE, authorization URI,
  token error handling references.
- `src/goabackend/goa*provider.c`: per-provider implementations.
- `COPYING`: verified LGPL-2.0-or-later (not 2.1).
