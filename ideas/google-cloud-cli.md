# Ideas from Google Cloud CLI (`gcloud auth`)

Checked against the source: no public source repository exists, so this
note rests on Google's primary documentation only (ceiling):
`docs.cloud.google.com/sdk/docs/authorizing` and the Application
Default Credentials (ADC) page, read 2026-12-19. No licence or source
claim can be verified; the CSV row's "proprietary" rests on the
absence of any public repo, not on a licence file.

## What it is

- **Project:** Google Cloud CLI, by Google. Principal developer is
  Google; there is no public source repository to read.
- **Language and license:** unverified. The CSV says Python from the
  runtime requirement; the docs do not state a language, and no
  LICENSE file is public. Treat this as closed-source documentation
  evidence only.
- **Scope:** `gcloud auth login` (browser authorization for the CLI
  itself), a separate `gcloud auth application-default login` for
  client libraries (ADC), `gcloud auth print-access-token` for
  scripts, credential files, Workload Identity Federation files,
  service-account keys, and the Compute Engine metadata server.
- **Status:** active vendor CLI; version numbers are not tied to a
  public repository history here.

## Ideas worth taking

- **Two logins, named as two.** consider (P04). `gcloud auth login`
  authorizes the CLI; `application-default login` writes the ADC
  file libraries search for. tam-ring's equivalent question — one
  grant for the user, or a separate grant per consumer class — is
  Fred's open question in the research file, so this stays
  `consider`, not `adopt`. The naming itself is the lesson: the two
  credentials are never presented as one login.
- **A documented credential search order (ADC).** consider (P01,
  P04). ADC checks, in order, an environment variable
  (`GOOGLE_APPLICATION_CREDENTIALS`), the well-known local file, then
  workload metadata (GCE/GKE). A published, stable order is what
  makes "which credential did that tool pick up?" answerable.
  tam-ring would need the order written down before code, and the
  metadata-server rung is likely out of scope.
- **`print-access-token` as the script seam.** consider (P04). One
  verb that prints a short-lived access token to stdout and nothing
  else, so scripts never read the stored credential file. This is
  the stdout-token contract tam-ring has in P04, with the explicit
  "print the token, never the refresh token" boundary.
- **Raw token bypass for stateless sessions.** consider (P01). The
  docs describe supplying an access token directly (environment
  variable or a file holding only the token) to skip credential
  storage entirely on shared machines. That is an honest degraded
  mode, named as such, not a silent fallback to stored credentials.
- **Impersonation as a separate, visible step.** consider (P04).
  After auth, `gcloud` can impersonate a service account by email
  address as its own named operation, rather than by silently
  swapping the stored credential. The acting-as identity stays
  distinct from the logged-in identity.

## Things to avoid

- **Credential files whose format is the interop surface.** ADC JSON
  files (including service-account keys) are readable by every
  Google library, which makes them a de facto export format — and a
  plaintext-secret format when they hold keys. tam-ring should not
  copy "write a portable JSON secret file" as its storage model;
  the search-order idea above does not require it.
- **One `gcloud init` that does everything.** Initialization walks
  the user through account, project and auth in one flow. Convenient
  for onboarding, but it blurs which credential was created for
  whom. tam-ring's first-run behaviour is an open question for
  Fred; do not let a wizard decide it by accident.
- **Closed-source auth logic as a reference.** Anything beyond the
  documented contracts (search order, token printing, file names)
  cannot be checked here. Where the docs and behaviour diverge,
  there is no source to appeal to.

## Where to look

- `docs.cloud.google.com/sdk/docs/authorizing`: the three auth
  methods, the priority order, impersonation, revocation.
- `docs.cloud.google.com/docs/authentication/application-default-credentials`:
  the ADC search order libraries implement.
- `gcloud auth login --help`, `gcloud auth print-access-token
  --help` on an installed CLI: the exact flags the docs abbreviate.
- The CSV row for this program in
  `linux-authorization-credential-programs-2026-12-19.csv`, which
  flags the Python claim and licence as partial.
