# Plan

Write an implementation plan for an engineer who has **not** seen this codebase or this spec. They can write idiomatic code once they know the **exact interface** and the **exact test**. They cannot know what you decided: which files, names, signatures, spec values, and tests prove each task. Document those. Bite-sized tasks. DRY. YAGNI. TDD. Frequent commits if the user wants commits.

Announce: `Using FeatureFlow: plan`. Do not quote this file to the user.

No coding until **Gate B** (unless `SKILL.md` skip applies).

## File control

One living file: `docs/features/<slug>/plan.md` (start from `assets/plan.md`).

Do **not** write a new plan file per change. New work goes under **Current work**; finished slices move to **Completed milestones** (short). Execution logs stay in git. Rulings during implement go in **Rulings**, not a second ledger.

Executors read **spec.md + design.md + this plan**. Spec is authority if they conflict.

## When

The relevant `spec.md` and `design.md` have each been explicitly accepted.
Read both with the spec in front of you. Do not draft `plan.md` before that
acceptance sequence is complete.

**Scope:** if the spec is several independent subsystems, it should have been split in brainstorm. If it was not, say so and prefer one plan **section** per subsystem (still one `plan.md`), each producing working, testable software. Do not plan the second subsystem in detail until the first can ship unless they insist on one combined Gate B.

## File map (before any task)

Lock decomposition here:

- Clear boundaries and interfaces. One responsibility per file.
- Prefer small focused files. Split by **responsibility**, not by technical layer (not “all headers”, “all sources”).
- Files that change together live together.
- Follow this repo’s patterns. Do not unilaterally explode a large file; if it is already unwieldy, a split may be **a task**.

This map drives tasks. Each task is a self-contained, independently testable change.

## Task right-sizing

A task is the smallest unit with its own **test cycle** and a reviewer’s gate. Fold setup, config, scaffolding, and docs into the task whose deliverable needs them. Split only where a reviewer could reject one task and approve its neighbor.

Task ID `{CODE}-T-NN` — never reuse for a different meaning.

Status: `Proposed` | `Approved` | `In Progress` | `Blocked` | `Completed` | `Verified` | `Cancelled`.

## Header (required on `plan.md`)

Keep Feature ID / slug / overall implementation status at the top, then for **this** slice of work:

```markdown
## Current slice
**Goal:** one sentence
**Architecture:** 2–3 sentences
**Tech stack:** what this repo already uses (do not invent a stack)
**Spec:** `docs/features/<slug>/spec.md`
**Design:** `docs/features/<slug>/design.md`

### Global constraints
One line each, values **copied verbatim** from spec (versions, naming, platform). Every task inherits these.

### Review focus
Up to five input classes or failure modes the spec **implies** but no task’s tests yet exercise — most likely to bite a user, first. Spec silence is not permission to break. Each line must get a test on the owning task. Empty section means you checked and found none, not that you skipped.
```

## Each task

```markdown
### {CODE}-T-NN: <component>

**Status:** Proposed
**Depends on:** other task IDs or none

**Files:**
- Create: `exact/path`
- Modify: `exact/path:start-end` when known
- Test: `exact/test/path`

**Interfaces:**
- Consumes: signatures from earlier tasks
- Produces: names, params, return types later tasks need
  (an implementer of this task sees only this block for neighbors)

- [ ] **Step 1: Write the failing test**
      Test name + assertions as code, spec values inlined (literals).
- [ ] **Step 2: Run it (expect FAIL)**
      Exact command. Expected: FAIL with <reason, e.g. not defined>.
- [ ] **Step 3: Implement `name(params) -> Ret` in `exact/path`**
      One line if signature+test leave a choice (which call, which structure).
      Code block only for an algorithm they do not determine, or copy the spec fixes.
- [ ] **Step 4: Run it (expect PASS)**
      Exact command. Expected: PASS.
- [ ] **Step 5: Commit** (omit if they do not want commits)
      `git add` exact paths; message.
```

### What a step contains

A step is done when the implementer can write **exactly one** reasonable thing — unambiguous, not complete.

| Kind | Must include | Must not |
|---|---|---|
| Test | Name, assertions as code, spec literals | “write tests for the above” |
| Code | File, exact signature, spec-pinned values | A body the tests already determine |
| Verify | Command + output that means pass | “run tests” with no command |
| Cross-task | Point at that task’s Interfaces | Paste that task’s code |

A plan is the set of decisions the implementer cannot make alone. **Longer than the code → you wrote the program.** Ban: `TBD`, `handle edge cases`, `add appropriate validation`, types no task defines.

## Self-review (you, not a subagent)

After the plan is complete, spec in hand:

1. **Coverage** — each spec requirement ID → a task. List gaps; add tasks.
2. **Step scan** — each step one reasonable thing; empty decisions and transcribed bodies both get fixed.
3. **Names** — later tasks use the same types/methods the earlier task **Produces**. `clearLayers` vs `clearFullLayers` is a plan bug.
4. **Review focus** — each implied failure mode has a test on an owning task.
5. **Proportion** — plan several times the spec, or mostly code blocks → replace bodies with signatures + assertions.

Fix inline. Then Gate B.

## Gate B + how to execute

Present: task list, testing strategy (unit / integration / host-cannot-run), order, risks. Link `plan.md`. Wait for explicit acceptance that **this plan captures what they want**. Then set those tasks `Approved`; this is the final canonical-file acceptance before implementation.

If they have not already chosen how to run it, ask:

```text
Plan is in docs/features/<slug>/plan.md. Does it capture what you want?

How should we execute?
- Inline — I implement every task in this session, then one review of the slice
  (execute.md). Cheapest.
- Per-task agents — fresh implementer + review per task (only if this harness
  can dispatch subagents). More thorough, more cost.

I recommend <inline | per-task> because <one sentence: coupling, task count, cost of a mistake>.
```

If they already chose, only ask whether the plan is right.

Revisions stay here. Approved → `implement.md` (`execute.md` + `tdd.md`). Never mark `Verified` here.
