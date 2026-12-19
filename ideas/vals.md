# Ideas from vals

Checked against the source: helmfile/vals master, commit 0fa0dfb,
`README.md` and `vals.go`, read 2026-12-19.

## What it is

- **Project:** vals, by the Helmfile project (<https://github.com/helmfile/vals>).
- **Language and license:** Go. Apache-2.0 (LICENSE verified),
  resolving the CSV's "(unverified)" flag.
- **Scope:** reference resolution for config files. Strings like
  `ref+<backend>://path` (and `secretref+<backend>://path` for
  secrets) embedded in YAML/JSON/text are replaced with live values
  at `eval`/`exec`/`env`/`get` time, from ~25 backends (Vault, AWS,
  GCP, SOPS files, 1Password, Kubernetes, keychain, …). Providers
  can be compiled in selectively with Go build tags
  (`custom_providers` opt-in) to shrink the binary.

## Ideas worth taking

- **`secretref+` vs `ref+`: mark secrets in the syntax.** consider
  (P01/P06). vals distinguishes secret references from plain config
  references in the string itself, and `eval --exclude-secret`
  refuses to print them. For tam-ring: if config files ever hold
  references (`tam-ring://account/field`), the secret ones should
  be visibly marked and excludable from any dump/print path — the
  same instinct as P01's `printenv` hiding `client_secret` as
  `(set, hidden)`, extended to references.
- **References resolved at use time, files stay committable.**
  consider (P01). A values file in git holds `ref+awssecrets://…`
  URIs; values materialise only when vals runs. This is the
  summon lesson (ideas/summon.md) generalised to whole documents:
  `Eval` "replaces 'ref+<provider>://xxxxx' entries by their actual
  values" (`vals.go`). tam-ring references should resolve under its
  lock with its error classes, never at config-parse time into
  ambient state.
- **Build-tag provider selection shrinks the binary.** consider
  (tooling only). `go build -tags custom_providers,vault,aws,…`
  drops unused backends; utility providers (`echo`, `file`,
  `envsubst`, `exec`) are always in. tam-ring's equivalent is
  already its discipline — optional runtime programs (`secret-tool`
  P05, `curl` P02) named in `arch/dependencies.md`, core stays
  libc+libtam. The lesson is to keep that opt-in shape if a provider
  layer ever appears.
- **`get` for one string, `flatten` for text.** consider (P06).
  vals has a command per granularity: evaluate one string argument,
  flatten a whole text file preserving format, `exec` a child with
  env. A tam-ring reference surface, if built, should likewise be
  small composable verbs, each testable without the others.

## Things to avoid

- **Twenty-five cloud backends as scope.** reject. vals is a
  universal resolver; tam-ring is a local agent with Fred's open
  questions (bridge vs vault vs router) unanswered. Copying the
  backend list would prejudge those questions and import every
  vendor's auth chain. One or two backends behind a narrow contract
  (summon's lesson) beats a catalogue.
- **Secrets printed by `eval` to stdout by default.** reject the
  default. `vals eval` writes resolved secrets into its output
  document; `--exclude-secret` exists because the default is
  dangerous. tam-ring's `show`/`printenv` (P01/P05.2) hides secrets
  structurally; any resolve-and-print verb must require the
  explicit opt-in, not the opt-out.
- **URI-scheme invention inside arbitrary strings.** `ref+` appears
  anywhere in any string and is replaced in place — convenient for
  YAML values, hazardous for tam-ring's strict config (P01), where
  a reference in the wrong field should be a named error, not a
  surprise substitution. References belong in typed fields.

## Where to look

- `vals.go`: `Eval`, `Get`, provider registration.
- `README.md`: expression syntax, `secretref+` + `--exclude-secret`,
  build-tag provider selection, `ksdecode`.
- `cmd/vals/`: `eval`/`exec`/`env`/`get`/`flatten` verbs.
