# Ideas from containers auth.json

Checked against the source: containers/image main, commit df7e80d,
file `docs/containers-auth.json.5.md`, read 2026-12-19. The format
is shared by Podman, Buildah and Skopeo (containers/common).

## What it is

- **Project:** the containers `auth.json` registry-authentication
  file (<https://github.com/containers/image>), format documented in
  `containers-auth.json(5)`.
- **Language and license:** Go ecosystem; Apache-2.0 (LICENSE in
  containers/image verified), resolving the CSV's partial flag for
  the image tree.
- **Scope:** a JSON file mapping registry hostnames (or namespace
  prefixes) to credentials. The read/write primary file lives at
  `${XDG_RUNTIME_DIR}/containers/auth.json` on Linux — session-
  scoped tmpfs — with read-only fallbacks in XDG config and Docker's
  `config.json`/`.dockercfg`. Entries hold either a base64
  `user:password` **or** a reference to a `docker-credential-*`
  helper via `credHelpers`.

## Ideas worth taking

- **References instead of secrets in the file.** consider (P05/P06).
  An entry can be `"credHelpers": {"registry.example.com":
  "secretservice"}` with no secret in the JSON at all; the helper
  (suffix after `docker-credential-`) holds it. This is the pattern
  tam-ring wants reversed: a committable, inspectable config that
  *names* where a credential lives (`tam-ring://…` references,
  research-file proposal) without containing it. The shape is
  adoptable; the exact syntax waits on Fred's format question.
- **Runtime-dir placement for the writable copy.** consider (P02).
  The primary file is in `$XDG_RUNTIME_DIR` (tmpfs, cleared at
  logout) while config-dir copies are read-only fallbacks. tam-ring
  already splits config (`$XDG_CONFIG_HOME`, P01) from state
  (`$XDG_STATE_HOME`, P02); a session-scoped cache belongs in the
  runtime dir too, and must never be the only copy of a long-lived
  secret.
- **Most-specific-prefix lookup.** consider (P01/P04). A pull of
  `my-registry.local/namespace/user/image` tries keys from longest
  to shortest, so a registry-wide credential and a per-namespace one
  coexist. tam-ring account resolution (registry, then host, then
  default) could borrow the ordering — later entries never silently
  shadow a more specific one.
- **One file, three tools, explicit read-only fallbacks.** consider
  (P05). podman/buildah/skopeo share the format, and only an
  explicit override makes a fallback file writable. Interop lesson:
  tam-ring should read Docker's `config.json`/`auth.json` helper
  references and honour them, rather than inventing a parallel
  registry-config world.

## Things to avoid

- **Base64 `auth` values as storage.** reject. Base64 is presented
  next to real secrets in the man page example; it is an encoding,
  not protection, and the file sits in home/config dirs that get
  backed up and synced. tam-ring must never write a base64 secret
  and call it stored.
- **Credentials for every namespace copied into the file.** The
  prefix fallback means a broad `docker.io` entry silently serves
  every path under it. tam-ring resolution must show *which* entry
  matched (scope visibility, research-file lesson 3), not just
  match.
- **Login/logout mutating a shared file without a lock story here.**
  The man page is a format spec, not a concurrency design; tam-ring
  cannot borrow its write behaviour wholesale. Any tam-ring-written
  registry config needs P02's lock discipline.

## Where to look

- `docs/containers-auth.json.5.md` in containers/image: paths,
  search order, `credHelpers`, prefix matching.
- `podman login` / `buildah login` man pages: who writes the file.
- Docker's `config.json` docs: the `credHelpers`/`credsStore`
  selection tam-ring would slot into.
