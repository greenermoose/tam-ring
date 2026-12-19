# Ideas from awsume

Checked against the source: awsume 4.5.7 (tag == HEAD), master commit
ca11697 (2026-09-11), read 2026-12-19 — and its README now opens with
"This project is no longer actively maintained," which contradicts
the CSV's "Maintained" status.

## What it is

- **Project:** awsume, by Trek10 Inc.
  (<https://github.com/trek10inc/awsume>).
- **Language and license:** Python, MIT (verified in `LICENSE`,
  Copyright 2016 Trek10).
- **Scope:** assumes AWS IAM roles (directly, via MFA, via SAML, or
  via SSO) and puts the short-lived credentials where a shell wants
  them: exported into the current shell through a sourced wrapper,
  with an `autoawsume` background refresher and a plugin system
  (`awsume/awsumepy/hookspec.py`).

## Ideas worth taking

- **The honest obituary is itself the model.** adopt (P06). The
  README tells users to migrate to the AWS CLI because it "has
  matured to natively handle most of what AWSume was built for."
  tam-ring documents its own exit ramps the same way (research
  lesson 6): what to do when tam-ring is not the right tool.
- **Background refresh exists because shells forget.** consider
  (P04). `lib/autoawsume.py` keeps credentials topped up in the
  background; tam-ring has no daemon, so the equivalent must be
  refresh-on-use with a lead time (P04) — but the user-visible
  problem awsume solved (mid-work expiry) is real and named here.
- **Plugins as hooks with a spec.** consider (P06).
  `hookspec.py`/`lib/` define named extension points rather than
  ad-hoc edits. tam-ring's hooks (P06, pizauth pattern) should be
  similarly spec'd and deadline-bound.
- **MFA device prompting at assume-time.** consider (P08, P09). A
  TOTP/ARN prompt when the role demands it, in the terminal, is the
  console-agent shape tam-ring plans for VT/SSH.

## Things to avoid

- **A sourced shell wrapper that mutates the parent shell's
  environment.** awsume's core UX (`source awsume <role>`) leaves
  credentials sitting in the shell that launched everything after
  it, visible to every child. The exec/credential-process model
  (aws-vault, Granted) scopes credentials to one command instead;
  tam-ring follows that, not the shell-export model.
- **Building on an unmaintained tree.** Whatever the tag date, the
  project declares itself done. Ideas only; no code, no dependency.
- **Python runtime.** Forbidden in Tamlinux repositories regardless.

## Where to look

- `README.md`: the maintenance notice — read it first.
- `awsume/awsumepy/main.py`, `lib/autoawsume.py`: the shell and
  background-refresh models.
- `awsume/awsumepy/hookspec.py`, `lib/cache.py`: plugin points and
  credential caching.
- `awsume/configure/`: the alias/post-install shell integration
  (the part not to copy).
