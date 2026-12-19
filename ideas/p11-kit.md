# Ideas from p11-kit

Checked against the source: p11-kit 0.26.6 (`meson.build` version
0.26.6), commit 32db117, read 2026-12-19. Licence resolved:
`COPYING` is the 3-clause BSD text, BSD-3-Clause — the CSV's
"partial" is cleared by the upstream file itself.

## What it is

- **Project:** p11-kit by the p11-glue/freedesktop community
  (<https://github.com/p11-glue/p11-kit>).
- **Language and license:** C, BSD-3-Clause.
- **Scope:** coordination of PKCS#11 use inside a process. It
  discovers token modules from standard config dirs
  (`/usr/share/p11-kit/modules`, user config), loads them, and
  presents one aggregated view. Components: a `proxy` module that
  merges several tokens into one PKCS#11 surface, a `trust` module
  for CA anchors, and a `remote` module that forwards calls over a
  Unix socket to a server holding the token. CLI tools
  (`p11-kit list-*`, `export-object`, …) sit on top.

## Ideas worth taking

- **Discover modules by config dirs, never by hard-coded path.**
  consider (P05). `p11-kit/modules.c` + `conf.c` read
  `<name>.module` files (with `user-config:` gating) from system
  and user dirs, in priority order. If tam-ring ever touches
  hardware keys, it should consume PKCS#11 through this discovery
  (or OpenSC's module) instead of naming a driver `.so` itself.
  Consider, because tam-ring has no hardware-key plan yet.
- **Proxy module: many tokens, one interface.** consider (P05).
  `p11-kit/proxy.c` (`p11_proxy_module_check`) aggregates slots so
  callers see one token list. The pattern to copy is aggregation
  at the PKCS#11 boundary, not a tam-ring-private gadget API.
- **Remote module over a socket.** consider (P05, P06). `remote.c`
  forwards PKCS#11 calls to a server process so a token inserted
  elsewhere is usable here — with the socket as the trust boundary.
  Relevant only if Fred wants a shared token across machines; the
  security model must be stated before any adoption.
- **System trust anchors as a module.** reject for tam-ring (P02).
  The `trust` module solves CA-bundle coordination for TLS stacks;
  tam-ring verifies HTTPS through curl and the system store
  (pizauth.md). No place in a token store.

## Things to avoid

- **Trusting every discovered module equally.** Any module a user
  drops into the user config dir is loaded into the calling
  process with its privileges. p11-kit mitigates with
  `disable-in`/allow lists (`conf.c`), but the model is
  "discovery = trust". tam-ring prompt code (P09) must not load
  arbitrary modules into a privileged helper.
- **The full PKCS#11 surface as an internal API.** Templates,
  profiles, object iteration (`iter.c`, `filter.c`) are a large
  spec to reimplement. Consume via the system library or not at
  all.
- **Writing tokens through the proxy.** The proxy is for reading
  trust and using keys; provisioning lives with the token vendor
  (OpenSC tools). tam-ring should stay read/sign-only.

## Where to look

- `p11-kit/modules.c`, `p11-kit/conf.c`: discovery and config.
- `p11-kit/proxy.c`, `proxy-init.c`: aggregation module.
- `p11-kit/remote.c`, `client.c`: socket forwarding.
- `p11-kit/pkcs11.conf.example.in`: the module file format.
- `meson.build` head: version examined (0.26.6).
