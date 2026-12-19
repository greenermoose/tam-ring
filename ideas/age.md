# Ideas from age

Checked against the source: age v1.4.0, commit 27282b6 (tag v1.4.0
is HEAD), read 2026-12-19. Licence resolved: `LICENSE` is the
3-clause BSD text, BSD-3-Clause, matching the CSV.

## What it is

- **Project:** age by Filippo Valsorda and Ben Cartwright-Cox
  (<https://github.com/FiloSottile/age>); the format specification
  lives separately at <https://age-encryption.org/v1> (C2SP).
- **Language and license:** Go, BSD-3-Clause.
- **Scope:** file encryption tool, format and library. A random file
  key is wrapped for each recipient as a stanza (X25519, hybrid
  post-quantum, SSH keys, scrypt passphrase, or a plugin binary);
  the payload is STREAM-encrypted. `age-keygen` makes one-line
  explicit keys; there is no config file and no daemon.

## Ideas worth taking

- **Spec separate from implementation.** consider (P02). The format
  is specified at age-encryption.org/v1 independent of the Go code,
  and rage (rage.md) implements it again. If tam-ring's vault format
  is ever age, the spec-not-binary property is the strongest reason;
  but P02 already decided gpg now and refused `backend = age`
  because age has no agent. Format choice is Fred's open question:
  consider only.
- **Recipient stanzas wrap one file key.** consider (P02, P06). Each
  recipient gets a stanza (`X25519Recipient.Wrap` in `x25519.go`,
  `ScryptRecipient.Wrap` in `scrypt.go`); adding a recovery
  recipient re-wraps the file key without touching the payload.
  That is sops's data-key shape in a single-file format, and it maps
  to a user-key-plus-recovery-key vault if Fred chooses age.
- **Plugin recipients by binary naming.** consider (P05). A plugin
  is an `age-plugin-<name>` executable spoken to over stdin/stdout
  (`plugin/client.go`); YubiKey PIV support exists this way. It is
  an escape hatch to hardware without baking token drivers into the
  format — the same layering p11-kit provides for PKCS#11.
- **SSH keys as recipients.** adopt as interop knowledge (P02). An
  `ssh-ed25519`/`ssh-rsa` public key can encrypt and the matching
  private key decrypts (`agessh/`). Useful to know when a user
  already has SSH keys; tam-ring should not silently prefer them
  over its configured backend.
- **No config, explicit keys on the command line.** reject for
  tam-ring (P01). tam-ring's config model is deliberate (strict INI,
  checked by P01); age's refusal of config is right for a pipe tool
  and wrong for an account store.

## Things to avoid

- **Unattended decryption needs an unprotected identity.** age
  decrypts with a key *file*; nothing prompts or caches. That is
  exactly why P02 refused the age backend: an identity file that
  any same-user process can read gives no unlock boundary at all.
  Do not adopt age as a drop-in gpg replacement without solving
  this (an agent is a new program, not a flag).
- **The Go toolchain.** tam-ring is C17 + libtam; calling `age` as a
  program is possible, linking it is not.
- **Armor/session-key cleverness beyond the spec.** The format's
  strength is its smallness; post-quantum hybrid recipients and
  plugin labels are spec'd choices, not features to improvise in a
  tam-ring variant format. Use the format as-is or not at all.

## Where to look

- `age.go`: `Recipient`/`Identity` interfaces, stanza model.
- `x25519.go`, `scrypt.go`, `pq.go`: recipient implementations.
- `plugin/client.go`: plugin protocol client.
- `internal/format/format.go`: header parsing/writing.
- `cmd/age-keygen/`: key generation and file formats.
