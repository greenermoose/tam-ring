# Ideas from docker-credential-secretservice

Checked against the source: docker/docker-credential-helpers main,
commit 6fdeb3b, files `secretservice/secretservice.go` and
`credentials/credentials.go`, read 2026-12-19.

## What it is

- **Project:** docker-credential-secretservice, part of Docker's
  docker-credential-helpers (<https://github.com/docker/docker-credential-helpers>).
- **Language and license:** Go with cgo against libsecret-1
  (`//go:build (linux || openbsd) && cgo`). MIT (LICENSE verified:
  Copyright (c) 2016 David Calavera), resolving the CSV licence.
- **Scope:** the Docker credential-helper protocol
  (`store`/`get`/`erase`/`list`) backed by the D-Bus Secret Service
  via libsecret, instead of `pass`. It is the closest existing
  analogue to tam-ring acting as a Secret Service provider for
  container registries — read from the consumer's side.

## Ideas worth taking

- **A label that namespaces the entries.** consider (P05).
  `credentials.CredsLabel` defaults to `"Docker Credentials"` and
  labels every item ("keeping allows to filter out non-Docker
  credentials too at lookup/search in macOS keychain, Windows
  credentials manager and Linux libsecret"). tam-ring's P05.1
  `secret-tool` records should carry an equally filterable label/
  attributes so a user's keyring (GNOME Keyring, KeePassXC) stays
  navigable and tam-ring items are findable without owning the
  whole keyring.
- **Display label built from the target.** consider (P05). Each item
  gets `"Registry credentials for " + ServerURL` as its display name,
  so the unlock prompt and GUI entry say *what* is being accessed.
  tam-ring prompts (P07–P09 agents) should name the account/service
  the same way; a bare "unlock?" prompt trains users to approve
  anything.
- **Empty secret means not-found.** consider (P04). `Get` converts
  an empty stored password into `NewErrCredentialsNotFound()`. The
  consumer distinguishes "no credential" (prompt/enrol) from
  transport failure — the same split tam-ring's error classes need
  when *it* is the backend answering other tools.
- **List returns names only.** consider (P05/P06). `List` maps
  server URL → username and never exposes secrets, so `docker
  credential list`-style inspection is safe to show. tam-ring
  `show` (P05.2) follows this: identity and expiry visible, tokens
  never.

## Things to avoid

- **cgo + libsecret as the implementation route.** reject for
  tam-ring. This helper needs a C compiler, cgo and GLib at build
  and run time to do what `secret-tool` does as a program. tam-ring
  (P05.1) calls `secret-tool`; copying this shape would break
  tam-ring's libc+libtam footprint.
- **Assuming the Secret Service is the user's vault of record.**
  This helper writes Docker credentials into whatever owns
  `org.freedesktop.secrets`. tam-ring may *be* that owner one day
  (Fred's open bus-ownership question), but as a consumer it must
  not silently choose a backend: P02's GPG default exists precisely
  so headless machines work without any keyring daemon.
- **One label for everything, forever.** `CredsLabel` is a package
  global with a setter — convenient for a single-purpose helper,
  wrong for a general store. tam-ring records need per-account
  attributes, not a global string every caller shares.

## Where to look

- `secretservice/secretservice.go`: `Add`/`Get`/`Delete`/`List`
  over the cgo `C.add/get/delete/list` calls.
- `secretservice/secretservice.h`: the libsecret schema and
  attributes actually stored.
- `credentials/credentials.go`: `CredsLabel`, `Serve`, errors.
