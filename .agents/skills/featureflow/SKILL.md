---
name: featureflow
description: >-
  Use when starting any software change: new feature, enhancement, bug,
  plan, implementation, review, or verify. Establishes feature identity
  and living spec/design/plan. Read this skill before exploring code or
  asking clarifying questions.
---

# FeatureFlow

One skill. One feature identity. Living spec, design, and plan.

If this skill might apply, use it. Announce: `Using FeatureFlow: <stage>`.

Read this file first. Then read **only one** stage file under `references/`. That file may point at helpers (`tdd.md`, `execute.md`, `finish.md`). Do not load every reference.

**File control:** the living record is only `docs/features/<slug>/{spec,design,plan}.md`. Temp: `.proposal.md` during brainstorm; delete it after `spec.md` is accepted. Do not write dated plan copies or a second design doc per change. Task status in `plan.md` is the progress ledger.

User instructions for this repo override this skill. Skip a gate only when the user explicitly opts out.

## Canonical files (finished feature)

```text
docs/features/<slug>/
  spec.md      # WHAT — requirements with stable IDs
  design.md    # HOW
  plan.md      # tasks, status, verification
```

Templates: `assets/spec.md`, `assets/design.md`, `assets/plan.md`.

Temp brainstorm file only: `docs/features/<slug>/.proposal.md`. After Gate A, draft `spec.md`; after explicit spec acceptance, **delete** `.proposal.md` and draft `design.md`.

## Iron laws

```text
1. DISCOVER THE FEATURE BEFORE WRITING CODE OR DOCS
2. NO SPEC/DESIGN CHANGE WITHOUT GATE A
3. NO SUBSTANTIAL CODE WITHOUT AN APPROVED PLAN (GATE B)
4. NO PRODUCTION CODE WITHOUT A FAILING TEST FIRST (see tdd.md)
5. NO FIX WITHOUT ROOT CAUSE (see debug.md)
6. NO COMPLETION CLAIM WITHOUT FRESH COMMAND OUTPUT THIS TURN
```

Violating the letter is violating the spirit.

## Start every request here

1. Read `references/discovery.md` unless this session already locked the feature **and** the user is clearly continuing the same stage.
2. Classify, then open **one** stage file:

| Classification | Read |
|---|---|
| Unknown, first touch, or which-feature | `references/discovery.md` |
| New feature / enhancement, behavior not approved | `references/brainstorm.md` |
| Trivial, fully specified, one obvious path | still echo back; skip long brainstorm if they opt out |
| Gate A just passed | `references/document.md` |
| Spec/design approved; need tasks | `references/plan.md` |
| Plan approved; write code | `references/implement.md` (then `execute.md` + `tdd.md`) |
| Failure; approved behavior still valid | `references/debug.md` |
| Bug that changes requirements or design | `references/debug.md` Phase 1, then `brainstorm.md` |
| Review | `references/review.md` |
| “Done?” / complete / tests pass | `references/verify.md` then `finish.md` |
| Docs-only, no behavior change | `references/document.md` |

## Gates

**Gate A** — show the proposal, affected behavior, risks, and expected canonical-file changes; wait for explicit yes. Then `document.md` drafts `spec.md` only.

**Canonical-file acceptance** — wait for explicit acceptance of `spec.md`, then draft `design.md`; wait for explicit acceptance of `design.md`, then draft `plan.md`; wait for explicit acceptance of `plan.md` before implementation.

**Gate B** — show tasks, exact test commands, dependencies; wait for explicit yes. Then `implement.md`.

**Skip A and B** only for an implementation bug that does not change approved spec/design (debug → TDD fix → verify). Typos and docs that cannot change behavior skip brainstorm and Gate B.

A previous yes does not cover a later unrelated change.

## Red flags — stop

| Thought | Do this |
|---|---|
| “Simple, just code it” | Discovery, then classify. Tiny work still has a feature. |
| “I need to explore first” | Discovery tells you how to look. Read it first. |
| “I remember the spec” | Re-read current `spec.md`. Specs change. |
| “Should pass now” | Run the command. Paste evidence. |
| “Quick fix, investigate later” | `debug.md` Phase 1. |
| “Tests after, same thing” | Delete production code. `tdd.md`. |
| “Silence means yes” | Ask. Gates need an explicit yes. |
| “New folder, similar name” | That is a duplicate. Use the existing slug. |

## Hard rules

- Feature ID and slug never change once created.
- Requirement IDs are never reused for a different meaning. Removed → mark removed, keep history.
- Spec/design/plan main sections show **current** approved state. Update those sections before their History table, which is only a short change highlight.
- New requirement IDs use the next unused numeric suffix for their prefix: after `{CODE}-REQ-10`, add `{CODE}-REQ-11`.
- Confirmed vs constraint vs proposal vs assumption vs open question. Assumptions are not requirements.
- Code vs docs disagree: ask which is wrong. Do not silently rewrite the spec from code.
- Hardware tests not run → say they were not run.

## Optional check

`python skills/featureflow/scripts/validate_features.py`
