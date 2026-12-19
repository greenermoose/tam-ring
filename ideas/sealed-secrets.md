# Ideas from Sealed Secrets

Checked against the source: bitnami/sealed-secrets commit 53625df
(2026-10-30), read 2026-12-19. `LICENSE` read: Apache-2.0, matching
the CSV. (The project moved from bitnami-labs to bitnami; the CSV
repo URL is current.)

## What it is

- **Project:** Sealed Secrets, by Bitnami (Broadcom).
- **Language and license:** Go, Apache-2.0.
- **Scope:** `kubeseal` encrypts a Kubernetes Secret with the target
  cluster's RSA public key into a `SealedSecret` that is safe to
  commit to git — even publicly. Only the in-cluster controller,
  holding the private key, can decrypt; not even the author can get
  the plaintext back from the sealed form. Crypto is hybrid:
  AES-256-GCM per value under a random session key, the session key
  wrapped with RSA-OAEP-SHA256 (`pkg/crypto/crypto.go`,
  `HybridEncrypt`/`HybridDecrypt`), where the OAEP label binds the
  ciphertext to its scope.

## Ideas worth taking

- **Bind ciphertext to its destination as authenticated context.**
  consider (P02, P06). `sealedsecret_expansion.go`: `EncryptionLabel`
  is `namespace/name` (strict), just `namespace` (namespace-wide),
  or empty (cluster-wide) — moving a sealed secret to another name
  breaks decryption by construction. tam-ring analogue: an encrypted
  export/provisioning blob should be bound to its account/machine
  so a copied file silently does nothing elsewhere. (The exact
  binding is part of Fred's format question — hence `consider`.)
- **Seal to a recipient who is the only decrypter.** consider (P02).
  Same write-only shape as ejson, but the recipient is a specific
  machine/cluster, not a fleet keydir: provisioning files can be
  committed/shared without becoming readable. Directly relevant to
  putting a fresh Tamlinux install's secrets in place.
- **Rotation must not become a decryption oracle.** consider (P06).
  `pkg/controller/controller.go`: `attemptUnsealForRotate` decrypts
  without rendering the template, because the unauthenticated
  `/v1/rotate` endpoint "could be used as a decryption oracle"
  (tests `TestRotateIgnoresTemplate`). Any tam-ring re-encrypt/
  refresh endpoint or command must be audited the same way: renewal
  proves possession, never reveals plaintext.
- **Key renewal registry with overlap.** consider (P06). The
  controller keeps multiple sealing keys (newest encrypts, older
  still decrypt) with scheduled renewal and re-encryption. tam-ring's
  gpg backend gets overlap free via keyrings; the lesson is to
  document retire-order, not to build a registry.

## Things to avoid

- **The Kubernetes controller.** A cluster-scoped controller with
  RBAC modes, Helm charts and admission webhooks is out of scope for
  a single-user desktop tool. Take the label idea, leave the cluster.
- **RSA-2048-era hybrid as a template.** OAEP+AES-GCM is sound, but
  `HybridDecrypt` tries every private key in the map and the format
  carries a 2-byte length prefix by hand. tam-ring should use `gpg`
  (or ejson-style HPKE) rather than hand-rolled framing.
- **Losing access with the cluster.** By design, sealed secrets are
  unreadable without the controller key; backups must include the
  key or the data is gone. If tam-ring ever seals provisioning
  files, the key-escrow story must be written first (P06).
- **Template rendering of secrets.** SealedSecret templates (sprig,
  with `env`/`expandenv` removed in `init()`) are a recurring
  injection surface. tam-ring hooks must stay value-free (P06).

## Where to look

- `pkg/crypto/crypto.go`: `HybridEncrypt`, `HybridDecrypt`, framing.
- `pkg/apis/sealedsecrets/v1alpha1/sealedsecret_expansion.go`:
  scopes, `EncryptionLabel`, `NewSealedSecret`, `Unseal`.
- `pkg/controller/controller.go`: `Rotate`, `attemptUnsealForRotate`,
  key registry and renewal.
- `cmd/kubeseal/main.go`: the offline sealing CLI flags (`--scope`).
- `README.md`: Crypto section, Secret Rotation, FAQ on offline decrypt.
