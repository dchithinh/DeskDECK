# TDD

Loaded from `implement.md` or `debug.md`. Not a separate FeatureFlow stage.

## Iron law

```text
NO PRODUCTION CODE WITHOUT A FAILING TEST FIRST
```

If you wrote production code first: **delete it**. Do not keep it as reference. Do not adapt it. Implement fresh from tests.

Exceptions — ask the user: throwaway spike they approved, generated code, config files. “Skip just this once” is not an exception.

No test harness: say so, ask whether to add the project’s usual runner or skip TDD for this task. Do not fake results.

## Cycle (mandatory)

**Before the test body:** name the production change that would make this test fail. Cannot name one → you do not have a test yet. Expected values are literals or hand-checked fixtures — never computed by the code under test (mirror assertions always pass). Test behavior that depends on a decision, not the constant itself (`MAX_RETRIES === 5` is a change detector). Test your boundary (output, side effect, exit code), not the framework.

**RED** — One behavior, clear name, real code. Mocks only if the real dependency is slow or external.

**Verify RED** — Run the test command. Confirm it fails (not errors) for the expected reason (feature missing, not a typo). Passes immediately → you tested existing behavior; fix the test. Errors → fix the test harness, re-run until it fails correctly.

**GREEN** — Smallest code that passes. No extra features, no drive-by refactors.

**Verify GREEN** — Same test passes. Then run the **project** test command (`pytest`, `npm test`, `cargo test`, Ceedling, …), not only the new file. Any failure you watched and omitted from the report is a false report.

**REFACTOR** — After green only. Names, duplication, helpers. No new behavior. Stay green.

## Good vs bad

| | Good | Bad |
|---|---|---|
| Size | One thing. “and” in the name → split | `test_validates_email_and_domain` |
| Name | Behavior | `test1` |
| Assert | Real result | Mock was called |

## Bug fix

Write the smallest failing reproduction first. Same cycle. The test is the regression lock.

## Stuck

| Problem | Do |
|---|---|
| Don’t know how to test | Write the wished-for API and the assertion first. Ask. |
| Test too hard | Design too hard. Simplify the interface. |
| Must mock everything | Too coupled. Inject dependencies. |

## Checklist before the task is `Completed`

- [ ] Watched each new test fail for the right reason
- [ ] Minimal code to pass
- [ ] Project suite run; failures named
- [ ] No new behavior without a new failing test

Cannot check these → not TDD. Start over.

## Rationalizations (all mean: delete code, start here)

Too simple / I’ll test after / same spirit not ritual / already tried it manually / deleting hours is waste / keep as reference / need to explore (spike, then throw away) / TDD is slow / existing code has no tests.
