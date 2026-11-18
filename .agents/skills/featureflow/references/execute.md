# Execute

How to run an **approved** `plan.md` in this session. Loaded from `implement.md`.

FeatureFlow files stay the record. Do not create dated plan copies or extra design docs.

## Binding authority

1. **spec.md** — what must be true
2. **design.md** — how it is supposed to work
3. **plan.md** — the argument from spec to tasks

The plan already did the thinking. Execute it. Prove each step with a test you watched fail, then pass.

## Inline (default)

You are the implementer. One context. TDD is the per-task gate. One review of the whole slice at the end (`review.md`), then `verify.md`.

Do not ask “should I continue?” between tasks. They approved Gate B to get the work done.

**Rulings, not stalls.** If the plan is ambiguous, spec wins. Decide, write on the task in `plan.md`:

`Ruling: <decision> — <why> — <cost if wrong>`

Then keep going. A secret deviation from the plan is a decision they cannot undo.

**Only stop and ask** for:

- irreversible or destructive operations
- security-sensitive actions
- side effects outside this workspace (merge, push to shared branch, publish)
- a plan so broken that every path is a guess → back to `plan.md` / Gate B

## Progress (our files, not a second ledger)

`plan.md` statuses are the ledger. After compaction, trust **plan.md + git log**, not memory.

- `Approved` waiting → pick the first without `Completed` / `Verified` / `Cancelled`
- Do not redo a `Completed` task whose commit exists
- Set `In Progress` → TDD steps → `Completed` with evidence this turn

Work on a branch. Do not start substantial implementation on `main`/`master` unless the user explicitly says to.

## Per task

1. Read only this task (files, interfaces, steps).
2. Follow steps in order. Expected FAIL then PASS must match; if not: plan wrong → ruling; code wrong → `debug.md`.
3. Read `tdd.md`. No production code without a failing test first.
4. Run every verification command in the task; read the output.
5. Then the project test command. Name any failure.
6. Commit if the plan/user wants commits.

Narrate at most one short line between tool batches. Status in `plan.md` carries the record.

## Subagents (optional)

Use only if the harness can dispatch subagents **and** the user asked for per-task review. Default remains inline.

Each implementer gets a **constructed** brief: Feature ID, slug, paths to spec/design/plan, task ID, repo conventions. They do **not** inherit this chat. After each task, a reviewer gets the same paths plus the diff range. You stay the coordinator; `plan.md` still updates here.

## After the last task

`review.md` on the whole slice. Blocking/should-fix: one fix pass, each fix RED→GREEN + green suite. Then `verify.md`, then `finish.md`.
