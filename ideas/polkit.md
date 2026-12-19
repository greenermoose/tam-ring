# Ideas from polkit

Checked against the source: polkit 128, commit d19a62d (2026-12-15),
shallow clone read 2026-12-19. Licence verified from `COPYING`
(LGPL v2 text) plus per-file headers ("version 2 of the License, or
(at your option) any later version", e.g.
`src/polkit/polkitauthority.c:7`) — i.e. LGPL-2.0-or-later.

## What it is

- **Project:** polkit, originally by David Zeuthen, now a community
  project (<https://github.com/polkit-org/polkit>).
- **Language and license:** C, LGPL-2.0-or-later (verified above).
- **Scope:** the Linux authorization framework: unprivileged
  processes ask a privileged daemon (`polkitd`) whether an action is
  allowed; named actions carry policies (allow for anyone / active
  local / admin, or authenticate); a separate *authentication agent*
  process prompts the user through a setuid/socket helper; `pkexec`
  is its best-known client. Rules files are JavaScript (duktape).
- **Status:** active; latest release 128 (2026-10-15).

## Ideas worth taking

- **The prompter is a separate, replaceable process.** adopt (P07, P08, P09).
  polkitd never draws UI; agents register on the bus
  (`data/org.freedesktop.PolicyKit1.AuthenticationAgent.xml`) and
  implement `BeginAuthentication`, while the password itself is
  collected by a tiny helper (`src/polkitagent/polkitagenthelper-pam.c`)
  so the agent never holds a privileged conversation. This is
  tam-ring's P07/P08/P09 shape already: listener, helper client and
  masked UI as separable parts, with the secret handled in the
  smallest surface.
- **Cancel is a first-class message, and registration is renewed.** adopt (P07, P08).
  `src/polkitagent/polkitagentlistener.c` handles
  `BeginAuthentication` (:269) and `CancelAuthentication` (:273) as
  peers, watches the authority's bus name (:173,
  `on_notify_authority_owner`) and re-registers when polkitd
  restarts. tam-ring's agents (P07/P08) need the same: Esc/Ctrl+C/
  `CancelAuthentication` must reach the helper, and a restarted
  polkitd must not silently strand the agent.
- **A text listener is a peer of the graphical one.** adopt (P08).
  `src/polkitagent/polkitagenttextlistener.c` and the `pkttyagent`
  program (`src/programs/pkttyagent.c`) exist beside the graphical
  agents, proving the console agent is a supported configuration,
  not a fallback hack. tam-ring's `tam-ring-tty-polkit` (P08) keeps
  that standing.
- **Policy named by action, with implicit outcomes per context.** consider (P07).
  Actions declare who may proceed without asking (anyone, active
  local session, admin) versus who must authenticate. tam-ring's
  prompt policy (when an unlock prompt may be skipped for an active
  local session) is the same question in miniature; the implicit
  vocabulary is worth borrowing even where the answer differs.
  Which signals count is Fred's open unlock question, hence consider
  beyond the agent mechanics.

## Things to avoid

- **Shipping an authorization daemon.** tam-ring is an agent and
  client of polkit (P07/P08), never a replacement authority.
- **JavaScript rules (duktape).** `polkitbackendduktapeauthority.c`
  embeds a JS engine in the privileged daemon. Tamlinux scripts in
  Lua 5.5 if ever (research_file lesson 9); never a JS rules engine
  in the trusted path.
- **PolicyKit's complexity as the prompt spec.** The full action/
  subject/result matrix is for system-wide authorization; tam-ring's
  prompts (P09) need the agent/helper/session mechanics, not the
  policy universe.

## Where to look

- `data/org.freedesktop.PolicyKit1.AuthenticationAgent.xml` and
  `...Authority.xml`: the bus contracts tam-ring speaks (P07).
- `src/polkitagent/polkitagentlistener.c`: registration, begin/
  cancel, re-registration on authority restart.
- `src/polkitagent/polkitagenthelper-pam.c`: the PAM helper protocol
  (P07 helper client); `polkitagenttextlistener.c` and
  `src/programs/pkttyagent.c` for P08.
- `src/polkitbackend/`: the daemon side — read to know the
  boundary, not to copy it.
