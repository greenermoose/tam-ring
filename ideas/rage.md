# Ideas from rage

Checked against the source: rage 0.13.0 (workspace `Cargo.toml`
license `MIT OR Apache-2.0`; `rage/Cargo.toml` version 0.13.0),
commit 39ca692, read 2026-12-19. Licence resolved from
`LICENSE-MIT` + `LICENSE-APACHE` and the Cargo workspace field,
matching the CSV.

## What it is

- **Project:** rage by Jack Grigg (str4d) (<https://github.com/str4d/rage>).
- **Language and license:** Rust, MIT OR Apache-2.0.
- **Scope:** an independent implementation of the age format as
  three crates — `age` (library), `age-plugin` (plugin protocol),
  `age-core` (primitives/format) — plus the `rage` CLI and
  `rage-keygen`. It exists to prove the format is portable, and it
  doubles as the home of the YubiKey plugin (`age-plugin-yubikey`).

## Ideas worth taking

- **A second implementation is evidence, not duplication.**
  consider (P02). rage implementing age from the C2SP spec alone is
  the practical meaning of "not locked into one Go binary": if
  tam-ring ever stores vaults as age (Fred's open format question;
  P02 currently refuses the age backend), files must open in both.
  Consider as due diligence, not as a dependency.
- **Library crates split by layer.** consider (P06). `age-core`
  (format/primitives) vs `age` (recipient types) vs `age-plugin`
  (protocol) is a clean split to imitate in C if tam-ring ever
  grows a format library: crypto/format below, policy above.
- **Plugin protocol as a crate, not a feature.** consider (P05).
  `age/src/plugin.rs` implements the same stdin/stdout plugin
  protocol as age's Go `plugin/client.go`; a hardware feature
  shipped as a separate plugin binary by the same author shows the
  seam works across implementations.
- **CLI parity by usage text.** reject as a model (P01). rage
  deliberately mirrors age's CLI; tam-ring's commands already have
  their own shapes (`access`, `authorize`) and should not chase
  parity with a tool it does not wrap.

## Things to avoid

- **The Rust toolchain and crate tree.** Same position as pizauth:
  tam-ring is C17 with libtam. rage is evidence for a format
  decision, never a build dependency.
- **Reading rage's CLI behaviour as age's spec.** Where the two
  disagree on work factors or prompts (`--max-work-factor`), the
  C2SP spec (age.md) governs. Do not copy a CLI default into a
  vault decision.
- **Forking the format per implementation.** rage's value is
  fidelity to the shared spec; a tam-ring "age-like" format would
  get neither age's audit nor rage's interop.

## Where to look

- `Cargo.toml` (workspace license), `rage/Cargo.toml` (version).
- `age/src/lib.rs`, `age/src/format.rs`, `age/src/primitives/`:
  the library layers.
- `age-plugin/src/lib.rs` (crate root): the plugin protocol types.
- `rage/src/bin/rage/main.rs` area (`cli_common`): CLI behaviour.
- `docs/` in the repo: format/usage notes beyond the README.
