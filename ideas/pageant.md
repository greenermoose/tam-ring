# Ideas from Pageant (PuTTY)

Checked against the source: PuTTY repo HEAD 5d449dd
(2026-12-19), cloned shallowly to a scratch directory and read
there, 2026-12-19. The web interface at git.tartarus.org
refused the fetch (403, AI-crawler restriction stated on the
page), so the clone was the primary source.

## What it is

- **Project:** Pageant, the Windows SSH authentication agent
  in Simon Tatham's PuTTY suite,
  <https://git.tartarus.org/simon/putty.git> (clone URL
  `https://git.tartarus.org/simon/putty.git`).
- **Language and license:** C. `LICENCE` read in the clone and
  verified: the PuTTY licence — MIT-style ("Permission is hereby
  granted, free of charge...") with all-occupants warranty
  disclaimers, copyright 1997-2026 Simon Tatham plus named
  contributors. Resolves the CSV's "MIT-like PuTTY licence
  (partial)" to the PuTTY licence text itself; it is not the
  stock MIT licence (no standard SPDX name claimed here).
- **Scope:** a tray-resident agent holding decoded SSH private
  keys in memory, speaking the ssh-agent protocol to PuTTY
  clients over Windows IPC (named shared memory / window
  messages, `WM_APP`+ range for systray). Visible key-list
  window with Add/Remove; newer PuTTY supports deferred
  decryption (load encrypted key now, decrypt on first use).
- **Status:** active (HEAD dated 2026-12-19).

## Ideas worth taking

- **Visible inventory of what the agent holds.**
  consider (P06). `doc/pageant.but`: the main window's key
  listbox shows each loaded key and its deferred-decryption
  state; Add Key / Remove Key / View Details act on the
  selection. tam-ring's desk-side equivalent is honest
  locked/unlocked + account/expiry visibility (research file
  lesson 3) — Pageant is the decades-old proof users expect it.
- **One-click exit and per-key forget.** consider (P06).
  Tray menu exits Pageant and drops all keys; Remove Key
  forgets one key (for keys added via the button, per docs).
  tam-ring `revoke <account>` (already consider in pizauth.md)
  is the same affordance in CLI form.
- **Deferred decryption: enrol now, prompt on first use.**
  consider (P09). `pageant.but` §"pageant-deferred-decryption":
  an encrypted key can be loaded undecrypted and is decrypted
  when a client first needs it, prompting then. That is lazy
  unlock, which the research file lists as a tam-ring unlock
  option — but the unlock model is Fred's open question, so
  consider until P09/P02 settle it.
- **Keys decoded in memory only, never written back.**
  consider (P02). Pageant holds plaintext key material for its
  lifetime and discards it on exit; there is no "save unlocked
  key" path. tam-ring stores tokens encrypted on disk (P02,
  opposite choice) but should copy the discipline: decrypted
  material exists only for the call, never re-persisted in
  plaintext.

## Things to avoid

- **Windows tray/IPC machinery.** Systray icons, `WM_APP`
  messages and shared-memory agent transport are Win32-only.
  tam-ring's IPC shape (D-Bus vs runtime socket) is an open
  question; Pageant settles nothing there.
- **Agent protocol creep.** Pageant must negotiate PuTTY's key
  formats, conversion (`puttygen`-produced formats) and
  confirmed-use extensions. tam-ring has no SSH keys in scope
  in P01-P09; do not import agent-protocol surface for tokens.
- **A GUI-only inventory.** Pageant's key list is invisible to
  scripts and to a text VT. tam-ring's `show`/`printenv` (P01)
  must answer "what do you hold?" without a window.

## Where to look

- `doc/pageant.but`: key list, Add/Remove Key, deferred
  decryption, command-line key loading (`-l`, keylist visible).
- `windows/pageant.c`: agent loop, `SSH_AGENT_FAILURE`,
  systray (`WM_SYSTRAY (WM_APP + 6)`), key storage.
- `LICENCE`: verified PuTTY licence text.
- PuTTY website docs (putty.org) for the user-facing manual;
  the git web UI refused automated fetch on 2026-12-19.
