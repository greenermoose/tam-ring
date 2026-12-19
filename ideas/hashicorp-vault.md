# Ideas from HashiCorp Vault

Checked against the source: HashiCorp Vault v1.19.0 tag (`vault/expiration.go`,
`vault/token_store.go`, `command/agent.go`) plus `LICENSE` at that tag, read
2026-12-19. The latest release when checked was v2.2.2; its tree is
restructured and the v1 paths below were not re-verified there (see unresolved).

## What it is

- **Project:** Vault, by HashiCorp (IBM), <https://github.com/hashicorp/vault>.
- **Language and license:** Go. **BUSL-1.1 verified in `LICENSE`** (Licensed
  Work: Vault 1.15.0 or later; additional use grant bars offering it as a
  competing hosted/embedded product; each version converts to MPL-2.0 four
  years after release). Earlier releases were MPL-2.0. The CSV flag is resolved:
  BUSL-1.1 now, MPL-2.0 only for aged versions.
- **Scope:** a central secrets server: dynamic leased credentials, KV/PKI/SSH
  engines, many auth methods, policies, audit log, seal/unseal of the storage
  barrier. README lists secure secret storage, dynamic secrets, encryption as
  a service, leasing/renewal, and tree revocation.
- **Status:** active; a commercial Enterprise edition sits alongside. Principal
  developer: HashiCorp.

## Ideas worth taking

- **Every secret is a lease with a TTL, revoked automatically at expiry.**
  consider (P04). `vault/expiration.go`: `ExpirationManager`, `maxLeaseTTL`
  (32 days default), `pendingInfo`, revocation jobs with exponential backoff
  (`revokeRetryBase`, `maxRevokeAttempts`) and a lease-event stream
  (`lease/renewed`, `lease/revoked`, `lease/renew_failed`). For tam-ring the
  transferable core is vocabulary and discipline: show expiry, renew before
  it, classify renew-vs-revoke failures — not Vault's server-side timer heap.
- **Revocation by tree, not only by item.** consider (P06). Vault can revoke
  a whole subtree (all secrets of a token/user/type) at once. tam-ring's
  analogue is revoke-all-dump/restore hardening: one command that drops a
  scope/provider rather than hunting files one by one.
- **Renewable vs non-renewable is a property of the credential.** consider
  (P04). `vault/token_store.go` carries the token/lease model centrally.
  tam-ring presets should say per provider whether refresh is possible,
  silent, or needs a fresh login — the honest-security-model point the survey
  raises.
- **Audit as a first-class output.** consider (P06). Vault records who read
  what, in a detailed audit log (README). tam-ring's cheap version is the
  syslog/injection-visible event idea already in oama/pizauth notes, not a
  second audit server.
- **Encryption before storage; raw storage access is not enough.** consider
  (P02). README: data is encrypted before persistent storage is written.
  tam-ring decides its format itself (Fred's open question), so this stays
  consider, not adopt: it endorses envelopes, it does not pick age-vs-GPG.

## Things to avoid

- **The server.** Raft/Consul storage backends, clustering, seal/unseal
  ceremonies, mount tables, policy engines. tam-ring is a per-user desktop
  holder on old laptops; a centre of this size is the opposite shape.
- **BUSL-1.1 as a bundled dependency.** Source-available with a competing-
  offering bar is not a licence to embed in a distribution. Interoperate as
  an external client at most, and only if Fred chooses that backend.
- **The Go module/toolchain weight of the whole tree** for a C17 program
  that shells out to `gpg`/`secret-tool` (oama.md pattern).
- **Leases as the only lifetime model.** Desktop OAuth refresh tokens are
  often user-revocable at the provider, not server-revoked on a timer;
  copying lease-revocation semantics literally would mislead.

## Where to look

- `vault/expiration.go`: `ExpirationManager`, `revocationJob.Execute`/
  `OnFailure`, lease events, irrevocable-lease marking.
- `vault/token_store.go`: token model behind every lease.
- `README.md`: the five headline features (storage, dynamic secrets,
  encryption, leasing, revocation) in the project's own words.
- `LICENSE`: BUSL-1.1 parameters and the four-year MPL-2.0 conversion.
