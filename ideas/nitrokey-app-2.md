# Ideas from Nitrokey App 2

Checked against the source: Nitrokey App 2 version 2.8.0
(`pyproject.toml`), commit 27fb8f4 (2026-12-18), read 2026-12-19.

## What it is

- **Project:** Nitrokey App 2, Nitrokey GmbH (Jan Suhr and
  contributors, per `README.md`)
  (<https://github.com/Nitrokey/nitrokey-app2>).
- **Language and licence (verified):** Python (PySide6/Qt);
  Apache-2.0 (`LICENSE` is the Apache 2.0 text; `pyproject.toml`
  declares `license = "Apache-2.0"`). Resolves the CSV licence
  and the language partial — the CSV's "Rust" guess is wrong for
  App 2 at HEAD; it is Python over the `fido2` library.
- **Scope:** graphical manager for Nitrokey 3 and Nitrokey
  Passkey devices: FIDO2 credential listing/deletion, PIN
  management, device settings, and a secrets tab for the
  Nitrokey 3's encrypted storage (TRNG/SSH/OpenPGP-adjacent
  features live in sibling tabs). The older Nitrokey App
  (GPL-3.0) covers Pro/Storage and is a different tree.
- **Status:** active (HEAD 2026-12-18).

## Ideas worth taking

- **Build on the `fido2` client library; keep a PIN cache with
  an explicit clear.** consider (P09). `nitrokeyapp/fido2_tab/
  worker.py` uses `fido2.ctap2.pin.ClientPin` and a `PinCache`
  class whose `clear()` nulls the cached PIN and emits
  `pin_cleared`. That is the whole prompt-cache contract in
  miniature: cache in memory, clear on demand, say so in the UI.
  tam-ring's pinentry (P09) should expose the same clear.
- **Credential list as labelled data, not raw blobs.**
  consider (P06). `fido2_tab/data.py` (`Fido2Credential`) derives
  `rp_label`, `user_label`, `algorithm_label` and
  `cred_protect_label` for display, and `build_fido2_list_state`
  assembles them off the UI thread in the worker. tam-ring's
  `show` output should label RP/user/algorithm the same way
  (cf. `fido2-tools.md`).
- **Vendor app for enrolment, standard protocol for use.**
  consider (P07). CSV's relevance line is the idea: document
  App 2 for Nitrokey enrolment/PIN while tam-ring speaks plain
  FIDO2. Users should not need tam-ring to manage their key,
  and tam-ring should not need to emulate this app.
- **Worker-thread device access with progress prompts.**
  consider (P07, P09). `prompt_box.py`, `touch.py` and the
  tab workers separate "waiting for touch/PIN" from the window.
  The transferable shape is the separate prompt process, not
  Qt signals.

## Things to avoid

- **Python/Qt weight in tam-ring.** Recorded for completeness:
  App 2 is a fine vendor app and the wrong core for tam-ring
  (research lesson 7). No Lua/Python in Tamlinux repos applies
  to what we ship, not to what users run.
- **PIN caching without a visible lifetime.** A cache that
  never clears is a standing unlock. If P09 caches, it shows
  state and clears on lock/timeout (research lesson 2/3).
- **Conflating App 2 with the older Nitrokey App.** Different
  licence (Apache-2.0 vs GPL-3.0), different devices. Cite the
  tree you mean.
- **Secrets-tab scope creep.** Encrypted-storage secrets on a
  Nitrokey 3 are a vendor feature; tam-ring supporting FIDO2
  does not imply it should broker that store.

## Where to look

- `nitrokeyapp/fido2_tab/worker.py`: ClientPin use, PinCache.
- `nitrokeyapp/fido2_tab/data.py`: credential labelling.
- `nitrokeyapp/secrets_tab/`: the vendor secrets surface to
  document, not emulate.
- `pyproject.toml`: version, licence, `fido2` dependency pin.
- `docs/`: developer notes.
