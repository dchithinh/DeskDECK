# Verify

Goal: evidence that this change is done.

Announce: `Using FeatureFlow: verify`.

```text
NO COMPLETION CLAIMS WITHOUT FRESH VERIFICATION EVIDENCE THIS TURN
```

If you did not run the command in **this** message, you cannot say it passes.

## Gate function

Before any success wording (“done”, “fixed”, “tests pass”, “looks good”):

1. IDENTIFY the command that proves the claim
2. RUN it fully, fresh
3. READ exit code and failures
4. VERIFY the output actually supports the claim
5. THEN state the claim **with** that evidence

Skip a step = not verified.

## What counts

| Claim | Requires | Not enough |
|---|---|---|
| Tests pass | Command output, 0 failures | Earlier run, “should pass” |
| Build ok | Build exit 0 | Linter clean |
| Bug fixed | Original symptom re-tested | Code changed |
| Regression test works | Watched RED then GREEN | Test passes once |
| Requirements met | Checklist of spec IDs | “Tests pass” |
| Feature complete | Tests + spec checklist + docs + no `.proposal.md` | Agent said success |

Also run: project test command, existing static analysis, build. Note **not run** (no hardware, no HIL).

Re-read spec/plan. Tick acceptance criteria. Gaps by ID.

Regression extra: fail the test again (revert fix or negate assertion) if you need to prove it can fail; then restore.

## Red flags

“Should”, “probably”, “seems”, “Great!” before a command, commit/PR without a run, trusting a subagent report without looking at the diff, “just this once.”

## Task status

`Verified` only if that task’s tests/acceptance ran and passed this turn.

Do not claim host tests prove device timing or safety.

## Report

Passed / failed / not run / doc sync / leftover proposal (must be none). Quote commands and outcomes.

Green suite and docs in sync → `finish.md` (ask merge / PR / keep). Do not merge or push on your own.
