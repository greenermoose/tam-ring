# Ideas from chamber

Checked against the source: segmentio/chamber master (v3 line),
commit 10c2d95, `README.md` and `cmd/exec.go`, read 2026-12-19.

## What it is

- **Project:** chamber, by Segment (<https://github.com/segmentio/chamber>).
- **Language and license:** Go. MIT (LICENSE verified: "Copyright
  © 2017 Segment"), resolving the CSV's partial flag.
- **Scope:** secrets grouped by *service* in AWS SSM Parameter Store
  / Secrets Manager (path-based API since v2/v3). Commands:
  `list`/`show`/`export`/`import`/`history`, and `exec <services> --
  <command>` which injects a service's secrets as environment
  variables into the child process only. It needs pre-existing AWS
  credentials (often via aws-vault) to run at all.

## Ideas worth taking

- **Named set → child process only.** consider (no P yet; nearest
  P06). `chamber exec prod -- env` gives only that service's
  variables to that command; the parent shell and session never see
  them. This is the convergence point in the research file
  (`tam-ring exec <set> -- cmd`): a named account/set injected into
  one launched process, dying with it. No current tam-ring plan owns
  an exec mode, so this is a candidate for a future plan, not an
  adopt.
- **Layered services, collisions warned.** consider (P06 if exec
  happens). `execRun` loads services in order and prints
  `warning: service %s overwriting environment variable %s` for each
  collision instead of silently overwriting. Any tam-ring exec/set
  layering must surface overwrites the same way — silent shadowing
  is how the wrong database password gets deployed.
- **`--pristine`: do not inherit the ambient environment.** consider
  (P06). With `--pristine`, only backend variables exist in the
  child. For tam-ring this is the difference between "add secrets"
  and "run with exactly this environment"; an exec mode should offer
  the closed-world option explicitly, since inherited env leaks
  more than the named set.
- **`--strict` sentinel checking.** consider (P06). Strict mode
  requires placeholder env vars with a sentinel value (`chamberme`)
  and fails if any remain unfilled or unexpected. Quirky, but the
  underlying lesson is sound: exec injection should be *verifiable*
  — "did the child actually get the set I asked for?" — before the
  child runs, not debugged after it fails against production.

## Things to avoid

- **The cloud backend as a model for tam-ring.** reject. chamber is
  an AWS client with a secrets CLI attached; its auth chain
  (aws-vault → IAM → SSM) and path-API migrations (v2/v3 breaking
  changes in the README) are costs tam-ring does not have. Borrow
  the exec interface, not the storage.
- **Environment variables as the delivery, unexamined.** Env vars
  are visible to same-user processes (`/proc/<pid>/environ`,
  `ps eww`) for the child's whole life. chamber accepts this; a
  tam-ring exec mode must state it plainly in its manual (the file-
  delivery alternative is summon's `!var:file`,
  ideas/summon.md) and keep lifetimes short.
- **Analytics phone-home.** `execRun` enqueues a Segment analytics
  event with username, services and backend on every run. reject
  outright for tam-ring: no telemetry, no exceptions — hooks in P06
  are user-configured local commands with deadlines, nothing leaves
  the machine.
- **History in the cloud store as audit.** `chamber history` reads
  SSM revisions; tam-ring audit (P06) must rely on the local journal
  and its own records, not a vendor's version list.

## Where to look

- `cmd/exec.go`: `execRun`, `--pristine`, `--strict`, collision
  warnings.
- `environ/environ.go`: `Load`/`LoadStrict` semantics.
- `README.md`: v2/v3 path-API migration (what a breaking storage
  change costs its users).
