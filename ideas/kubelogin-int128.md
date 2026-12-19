# Ideas from kubelogin (int128)

Checked against the source: int128/kubelogin `master` branch, commit
09ae3d4 (2026-12-04), read 2026-12-19. Licence verified: Apache-2.0,
fetched from `LICENSE` (Apache License Version 2.0).

## What it is

- **Project:** kubelogin (int128), "kubectl oidc-login", by int128
  (<https://github.com/int128/kubelogin>). Not the Microsoft Azure
  kubelogin; the name collision is real and both projects know it.
- **Language and license:** Go, Apache-2.0.
- **Scope:** a client-go credential (exec) plugin. kubectl runs
  `kubectl-oidc_login get-token` with issuer/client flags; the
  plugin runs browser or device login, caches ID and refresh
  tokens (file or system keyring), refreshes when expired, and
  prints an `ExecCredential` JSON object with the token and its
  expiry to stdout.
- **Status:** active (1.36.x series per the CSV).

## Ideas worth taking

- **The exec-plugin contract: run a command, get structured,
  expiring credentials.** consider (P04). This is the cleanest
  client interface in the survey: the caller (kubectl/client-go)
  knows nothing about OAuth, and the plugin returns
  `apiVersion: client.authentication.k8s.io/v1` with `status.token`
  and `status.expirationTimestamp`. tam-ring's JSON output (P04,
  P05) wants the same shape; adopting the contract without the
  Kubernetes wrapping is the decision to flag, hence `consider`.
- **Cache keyed by everything that would change the token.**
  adopt (P02). The token cache key includes issuer URL, client
  ID and related options, so two providers or clients never share
  an entry by accident. tam-ring's store key (account, provider,
  client) should be built the same way: a collision should be
  impossible by construction, not avoided by discipline.
- **File cache by default, keyring recommended, logout deletes
  both.** adopt (P02, P06). `kubectl oidc-login clean` removes the
  file cache and the keyring entry and says so. The honest
  security model is documented in the README troubleshooting
  section: the file cache is plaintext tokens until the user
  opts into the keyring. tam-ring must do better (encrypted
  store), but the shape — recommendation stated, deletion total
  and reported — is right.
- **Refresh-or-reauth decided by expiry, each time.** adopt (P04).
  On every invocation: valid ID token returns as-is; expired ID
  token refreshes via the refresh token; expired refresh token
  re-authenticates. No daemon, no schedule — the pizauth contrast
  in miniature, and tam-ring's P04 model.
- **`--oidc-use-access-token` when the API wants the access token,
  not the ID token.** consider (P04). Some APIs reject ID tokens.
  Making token choice an explicit flag beats returning the wrong
  token shape silently. Whether tam-ring exposes this as config
  or preset is a P04 detail.

## Things to avoid

- **Plaintext token cache as the default.** The README recommends
  the keyring "for enhanced security", which means the default
  file cache holds bearer tokens in the clear at
  `~/.kube/cache/oidc-login`. tam-ring's P02 store is encrypted;
  kubelogin is the cautionary version of an otherwise good design.
- **The name.** "kubelogin" is also Microsoft's Azure plugin
  (see `kubelogin-azure.md`). tam-ring command names must not
  collide with either; the collision itself caused years of
  wrong-binary bug reports upstream.
- **Keyboard/authcode grant variants as surface area.**
  `authcode-keyboard` and friends exist for locked-down clusters;
  tam-ring needs loopback PKCE and device flow (P03, P05), not
  every grant a hosted cluster might force.

## Where to look

- `README.md`: setup, token-cache and logout behaviour, claims dump.
- `pkg/cmd/get_token.go`: flags (`--oidc-issuer-url`,
  `--oidc-client-id`, `--oidc-use-access-token`, `--force-refresh`)
  and their validation.
- `pkg/usecases/credentialplugin/`: the get-token use case —
  cache lookup, refresh, re-authentication decision.
- `pkg/infrastructure/`: file and keyring token caches, the
  `ExecCredential` writer.
- `docs/usage.md` (token cache section) and `docs/setup.md`.
