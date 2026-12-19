# Ideas from kubelogin (Azure)

Checked against the source: Azure/kubelogin `main` branch, commit
8f27d30 (2026-12-18), read 2026-12-19. Licence verified: MIT, fetched
from `LICENSE` (MIT License, Copyright Microsoft Corporation).

## What it is

- **Project:** kubelogin (Azure), by Microsoft's Azure Kubernetes
  Service team (<https://github.com/Azure/kubelogin>). Distinct
  from int128's kubelogin (`kubelogin-int128.md`); both are
  client-go credential (exec) plugins for kubectl, and the shared
  name is a standing source of user error.
- **Language and license:** Go, MIT.
- **Scope:** Azure AD (Entra ID) authentication for AKS clusters:
  interactive browser login, device-code login, and
  workload-identity / managed-identity modes for non-interactive
  use. Finished tokens are returned to kubectl as an
  `ExecCredential` object; tokens are cached between invocations.
- **Status:** active; docs live at <https://azure.github.io/kubelogin/>.

## Ideas worth taking

- **Three login modes behind one exec-plugin contract.**
  consider (P04, P05). Interactive, device-code, and
  workload-identity modes all end at the same `ExecCredential`
  output, so the caller never knows which ran. That separation —
  acquisition mode is the plugin's business, delivery shape is
  the contract — is the tam-ring-relevant lesson; which modes
  tam-ring offers is P05's question.
- **Server-mode conversion flags done explicitly.** consider (P04).
  kubelogin carries flags to convert AKS exec-plugin config
  between server versions (`--convert-options` style handling in
  the docs), i.e. config-shape migration as a named command rather
  than silent rewriting. tam-ring config migration (P01) should
  likewise be a visible operation, never an in-place surprise.
- **Token cache with a documented location and a purge path.**
  adopt (P02, P06). As with int128 kubelogin, the cache exists so
  kubectl invocations stay non-interactive, and removing it forces
  re-login. tam-ring's encrypted store makes the security model
  better; the operational shape — cache location known, deletion
  total — should match.
- **Workload identity as the non-browser rung.** consider (P05).
  On AKS, a pod's projected service-account token can be exchanged
  for an access token with no login at all. That is the honest
  headless/CI mode tam-ring would need for machines with no user
  session: a federated credential, not a stored password.

## Things to avoid

- **The name collision.** Two actively maintained projects named
  kubelogin, both kubectl exec plugins, differing only by
  author. tam-ring must keep its command names unambiguous
  (the `tam-*`/`fred-*` rule exists partly for this).
- **Vendor-single-tenant scope.** Every mode assumes Entra ID and
  AKS conventions (tenant IDs, audience, server conversion).
  tam-ring presets stay generic (P04); this project's value is
  the contract shape, not Azure specifics.
- **CLA-gated contribution surface.** The repo requires a
  Microsoft CLA bot on PRs. Irrelevant to copying ideas, but a
  reminder that idea-borrowing and code upstreaming are
  different activities; tam-ring records ideas here and code in
  UPSTREAM.md only when actually taken.

## Where to look

- `README.md`: project identity, CLA note, pointer to the docs site.
- <https://azure.github.io/kubelogin/>: install, quick-start, and
  the mode pages (interactive, device code, workload identity).
- `pkg/cmd/`: the `get-token` plugin entry point and its flags
  (tenant, audience, login method selection).
- `pkg/internal/popPkce/` and `pkg/internal/token/` area paths in
  the tree at commit 8f27d30: PKCE and token-cache internals —
  verify exact paths against that tree before citing further.
- The CSV row, which flags the int128/Azure name collision as
  the packaging lesson.
