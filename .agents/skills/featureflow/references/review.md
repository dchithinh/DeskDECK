# Review

Goal: check the change against approved spec, design, and tests. Findings over opinions.

Announce: `Using FeatureFlow: review`.

Prefer a **fresh** look at the diff (another agent or a new context) with spec/plan paths and the git range, not this session’s chat history.

## When

After a plan task that produced code, after a major slice, before calling the feature done, after a hard bugfix.

## Check

- Each touched requirement ID vs actual behavior
- Design: flow, errors, concurrency if this feature has it
- Requirement → test mapping; missing tests; tests that never failed first
- Diff: unintended files, YAGNI
- Docs: spec/design/plan match what shipped; no leftover `.proposal.md`
- Embedded/ISR/shared-resource only if this feature has them

## Report

**blocking** | **should-fix** | **risk** (unverified hunch)

Strengths in one short list, then issues. Do not mix hunches into blocking.

Blocking or should-fix → implement (or brainstorm if behavior must change). Clean enough → `verify.md`.

Push back on a wrong finding with code and tests, not with session lore.

## Receiving review (human or agent)

Read all of it before changing code. Restate each item. Verify against **this** repo. Unclear items → ask before implementing any of the list (related items).

Never performative agreement (“great point”, “you’re absolutely right”). Technical ack, or reasoned pushback, or just do the work.

Fix **blocking** then **should-fix**, one item at a time, each with TDD. **risk** → note, do not treat as fact.

User feedback: implement after you understand; still ask if scope is unclear.
External/agent feedback: check it is right for this codebase, does not break existing behavior, and that the reviewer saw spec/design. If you cannot verify, say what is missing.
