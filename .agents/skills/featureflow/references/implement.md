# Implement

Goal: execute **approved** `plan.md` tasks with TDD.

Announce: `Using FeatureFlow: implement`. Then read `execute.md` and `tdd.md`.

## Before code

1. Spec + design + **Approved** tasks. Spec is authority if they conflict.
2. Gate B still `Proposed` → `plan.md`.
3. Not on `main`/`master` unless they said so. Prefer a branch.
4. Resume from `plan.md`: skip `Completed`/`Verified`/`Cancelled`. First remaining task → `In Progress`.
5. Production code already written for this task → delete it; start RED.

## Do the work

`execute.md` (inline by default: all remaining tasks, no “continue?”). `tdd.md` on every production change.

Need a requirement/design change → **stop**, `brainstorm.md`, Gate A.

No harness → say so; do not invent pass/fail.

## Status

`Completed` only after this task’s tests ran and passed **this turn**. `Verified` only after `verify.md`.

Last task → `review.md` → `verify.md` → `finish.md`.
