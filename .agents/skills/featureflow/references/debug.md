# Debug

Goal: root cause before any fix. Symptom patches are failure.

Announce: `Using FeatureFlow: debug`.

```text
NO FIXES WITHOUT ROOT CAUSE INVESTIGATION FIRST
```

If you have not finished Phase 1, you may not propose a fix.

Use for test failures, production bugs, unexpected behavior, performance, builds, integration. Especially when rushed or “just one quick change” looks obvious.

## Phase 1 — Root cause

Complete before Phase 2.

1. Read the full error, stack, line numbers, codes. Do not skip warnings.
2. Reproduce. Exact steps. Every time? If not, gather data — do not guess.
3. Recent changes: diff, commits, deps, config, environment.
4. Multi-component: log enter/exit at each boundary, run once, see **where** it breaks, then zoom in.
5. Bad value deep in the stack: trace **backward** to the origin. Fix the source.

Read spec and design. Decide: implementation defect | spec gap | design defect | environment.

**Spec/design wrong or missing** → write the cause, then `brainstorm.md` + Gate A. Do not “just fix” behavior.

## Phase 2 — Pattern

Find working similar code. Read a reference implementation completely. List every difference. List dependencies and assumptions.

## Phase 3 — One hypothesis

Write: “I think X is the root cause because Y.” Smallest change to test **one** variable. Worked → Phase 4. Failed → new hypothesis, do not stack fixes. If you do not understand X, say so.

## Phase 4 — Fix at the source

Read `tdd.md`. Failing reproduction test first (or a one-off script if there is no framework). One change. No “while I’m here.”

Verify: that test, project suite, original symptom. Then `verify.md`. Skip Gate A/B when spec/design stay valid.

If the fix fails: count attempts. Under 3 → back to Phase 1. **3+** → stop. The architecture may be wrong. Talk to the user before a fourth try.

## Red flags — back to Phase 1

Quick fix now / try changing X / multiple edits at once / skip the test / “it’s probably X” / solutions before tracing / one more try after two failures.

## Rationalizations

Simple bugs still have causes. Emergencies still go faster systematic than thrash. Seeing the symptom ≠ knowing the source.

## Output

Root cause in one paragraph, evidence, classification, then the fix path. Record bug/issue/commit in plan or spec history when the user has an ID.

Do not claim host unit tests prove device timing.
