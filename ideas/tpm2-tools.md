# Ideas from tpm2-tools

Checked against the source: tpm2-tools master after the 5.8
release line (latest tags 5.8 / 5.8-rc1), commit f12e679, read
2026-12-19. Licence resolved: there is no repo LICENSE/COPYING
file; source files carry SPDX headers, e.g.
`lib/tpm2_util.h`: `SPDX-License-Identifier: BSD-3-Clause`.
BSD-3-Clause is resolved from the headers, clearing the CSV's
"partial".

## What it is

- **Project:** tpm2-tools by the tpm2-software community
  (<https://github.com/tpm2-software/tpm2-tools>), built on
  tpm2-tss.
- **Language and license:** C, BSD-3-Clause (SPDX headers).
- **Scope:** one small CLI tool per TPM 2.0 operation over the
  ESYS API: create primary keys, seal objects to policy
  (`tpm2_create` with a policy session), unseal
  (`tpm2_unseal`), PCR policy (`tpm2_policy_pcr` in `lib/tpm2.c`),
  NV storage, and attestation quotes (`tpm2_quote`). There is no
  `tpm2_seal` binary in this tree; sealing is `tpm2_create` with
  an auth/policy value on a `tpm2_createprimary` parent.

## Ideas worth taking

- **Seal to measured state, unseal only in that state.** consider
  (P02, P06). A sealed blob carries a PCR policy; `tpm2_unseal`
  succeeds only when the platform registers match. That is a real
  "this machine, this boot chain" binding for a vault key — but
  it makes tam-ring hostage to firmware updates changing PCR
  values, and most of Fred's old-laptop fleet has no TPM2 at all.
  Strictly optional, never the only unlock (research file agrees):
  consider at most.
- **One tool per operation, library underneath.** adopt as a shape
  (P06). `tools/tpm2_*.c` are thin frontends over `lib/tpm2.c`;
  the same split (small commands, shared core) is tam-ring's
  `access`/`renew`/`authorize` over `src/store.c`.
- **Policy authorisation instead of just a password.** consider
  (P06). Objects can demand PCR match, a policy secret, or user
  presence in combinations (`tpm2_policy_pcr`,
  `tpm2_policysecret` paths in `lib/tpm2.c`). The vocabulary —
  bind to machine state *or* to a secret *or* to presence — is
  worth having when Fred decides the unlock model.
- **Attestation quotes for proving a machine state.** reject for
  tam-ring core (P06). `tpm2_quote` signs PCR values for a remote
  verifier; tam-ring has no verifier. Note the idea, take nothing.

## Things to avoid

- **Making TPM presence a requirement.** Old ThinkPads and
  hand-me-downs in the fleet mostly lack TPM2, and a sealed vault
  key bricks the store when a motherboard dies or firmware shifts
  PCRs. Any TPM use needs a non-TPM recovery path designed first.
- **The ESYS dependency chain for one feature.** tpm2-tss is a
  stack (SAPI/ESYS/FAPI, dbus daemon resource manager) to carry
  for sealing alone. If sealing is ever wanted, it belongs behind
  an optional external command, like `gpg` and `secret-tool` today.
- **PCR values as magic numbers in config.** PCR selections are
  boot-chain-specific and brittle; hard-coding them in
  `tam-ring.ini` would rot silently. Policy must be recomputed or
  at least re-validated after firmware changes.

## Where to look

- `tools/tpm2_create.c`: sealing-object creation with policy.
- `tools/tpm2_unseal.c`, `tools/tpm2_createprimary.c`: the pair.
- `lib/tpm2.c`: `tpm2_policy_pcr`, policy sessions.
- `tools/tpm2_quote.c`: attestation (for the reject rationale).
- `lib/tpm2_util.h` head: SPDX licence line.
