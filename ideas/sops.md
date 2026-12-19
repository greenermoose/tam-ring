# Ideas from sops

Checked against the source: sops 3.13.3 (`version/version.go`:
`Version = "3.13.3"`), commit 00fce18, read 2026-12-19. Licence
resolved: `LICENSE` is MPL-2.0 in full, matching the CSV.

## What it is

- **Project:** sops, originally Mozilla (2015), now a CNCF Sandbox
  project (<https://github.com/getsops/sops>).
- **Language and license:** Go, MPL-2.0.
- **Scope:** an editor for encrypted files (YAML, JSON, ENV, INI,
  binary). Only values are encrypted; keys stay readable so files
  remain diffable. A random data key encrypts the values and is
  itself wrapped by one or more master keys — age, PGP, cloud KMS,
Vault — recorded in an in-file `sops:` metadata block. Key
  groups can require a Shamir threshold of the groups to recover.

## Ideas worth taking

- **Data key wrapped per master key, metadata in the file.**
  consider (P02, P06). `Tree.Encrypt` and
  `Metadata.UpdateMasterKeysWithKeyServices` (`sops.go`) re-wrap the
  data key per key group; rotating or adding a recovery key touches
  only the metadata block. That is the cleanest model for a
  user-key-plus-recovery-key store — but vault format and backend
  are Fred's open questions (P02: gpg now), so consider.
- **Shamir threshold across key groups.** consider (P06). With
  `shamir_threshold` set, sops splits the data key across groups
  (`shamir.Split` in `sops.go`); any threshold number can recover.
  The same shape as clevis pins (clevis.md) at the file level.
  Whether tam-ring wants threshold recovery at all is Fred's call.
- **Keys readable, values encrypted.** consider (P01, P02). For
  config-shaped secrets this keeps diffs and reviews meaningful
  without exposing values (`stores/{yaml,json,ini,dotenv}`).
  tam-ring tokens are values-only records; if a future encrypted
  config export appears, this is the model, not whole-file cipher.
- **Key services abstraction.** consider (P05). One interface fronts
  age, PGP, KMS and Vault key sources (`keys/`, `keyservice/`), so
  the file format does not change when the backend does. tam-ring's
  P02/P05 backends (gpg, then Secret Service) already follow this;
  sops shows how far the abstraction can be pushed before it hurts.
- **Edit-decrypt-re-encrypt in the user's editor.** reject (P02).
  tam-ring is a command other tools call; an interactive editor
  workflow fights the lock discipline P02 built.

## Things to avoid

- **Security by obscurity of structure.** Keys, paths and the
  metadata block are plaintext by design; the threat model assumes
  the file is world-readable. Anyone copying that shape must also
  copy the honesty about it — tam-ring state files are 0700 for a
  reason.
- **Cloud KMS backends as a dependency.** AWS/GCP/Azure/Vault key
  services are the product's centre of gravity. tam-ring runs on
  Fred's laptops offline; none of that transfers.
- **MPL-2.0 code.** File-level copyleft; read for ideas, do not copy
  code into tam-ring.
- **The Go toolchain and the store-format matrix.** Five file
  formats times five backends is product surface tam-ring does not
  need.

## Where to look

- `sops.go`: `Tree.Encrypt`, metadata, `UpdateMasterKeysWithKeyServices`.
- `age/keysource.go`, `pgp/`, `kms/`: master-key backends.
- `stores/metadata.go`, `stores/yaml/`: in-file `sops:` block.
- `shamir/`: threshold splitting of the data key.
- `cmd/sops/edit.go` area: the editor workflow (to avoid).
