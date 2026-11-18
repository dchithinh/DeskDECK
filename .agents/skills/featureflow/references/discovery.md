# Discovery

Goal: attach the request to **one** existing feature, or confirm it is new, then **route**. Do not brainstorm solutions, do not write spec, do not fix, do not plan yet.

Announce: `Using FeatureFlow: discovery`. Do not quote this file to the user.

```text
NO OTHER FEATUREFLOW STAGE UNTIL THE FEATURE IS IDENTIFIED
```

This is FeatureFlow’s front door: check the right process before you explore or ask, and look before you ask.

## When to use

- First message of a session about software work
- Unclear which `docs/features/<slug>/` this is
- User names a module, bug, or capability but not a Feature ID
- You are tempted to search the codebase “for context” before classifying

**When not to use:** this session already locked Feature ID + slug **and** they are clearly continuing the same stage (stay on that stage file). If they switched topic, come back here.

## Look before you ask

Read until you can say, in a few sentences, **how the relevant parts work today** and **what this change would touch**. Then stop looking.

Order:

1. What they pointed at (paths, errors, paste, Feature ID).
2. `docs/features/*/spec.md` headers only: Feature ID, name, status, summary. Do not open every full spec.
3. If a header might match: read that spec (and design if behavior or a bug).
4. Search code and tests for names, APIs, files from the request — only enough to attach or rule out a feature.
5. If spec and code disagree: **report the conflict**. Do not silently pick one. That is not a new folder.

Never ask what those files already answer. Never reopen a decided Feature ID.

## Match (our files)

| Finding | Action |
|---|---|
| Exact Feature ID or unique slug in the request | That feature. Read spec. |
| One header/code hit that clearly owns this behavior | That feature. |
| Several plausible features | **One** question: which feature? List ID + name. Do not guess. Do not merge. |
| Same behavior, slightly different name | Existing folder. Do not create a sibling slug. |
| No folder, new capability | Propose kebab-case slug + Feature ID (2–5 letter code, unique in `docs/features`, e.g. `UART-001`). Confirm **before** creating the folder. Scan existing IDs so you do not collide. |
| Touches several features | Name every ID. Next stages update each pack. Do not invent a umbrella folder unless they ask. |
| Code exists, no spec | Say docs are missing. Propose slug/ID for that code. Confirm before creating. Classification still required. |
| Spec exists, little/no code | Still that feature. Classify as new/enhancement/plan/implement from status, not as a second feature. |

Fuzzy match: same subsystem, driver, protocol, or requirement IDs in the request → existing feature until they say otherwise.

Create `docs/features/<slug>/` from `assets/` only after slug and ID are confirmed. Status `draft` until Gate A. Do not copy `.proposal.md` as a canonical file.

## Classify (then leave this file)

Pick **one**. Route as build vs bug vs continue, before any solution.

| Classification | Symptoms | Next |
|---|---|---|
| **New feature** | No folder (after confirm), new behavior | `brainstorm.md` |
| **Enhancement** | Folder exists; new or changed requirements | `brainstorm.md` |
| **Implementation bug** | Failure, flake, wrong result; spec/design still describe what *should* happen | `debug.md` |
| **Design/requirement bug** | Failure or request shows spec/design wrong or silent | `debug.md` Phase 1, then `brainstorm.md` |
| **Docs-only** | Wording/structure; behavior cannot change | `document.md` |
| **Plan** | Spec/design approved for this change; they want tasks | `plan.md` |
| **Implement** | Plan approved; they want code | `implement.md` |
| **Review / verify** | They asked if it is done, or to review | `review.md` / `verify.md` |

Trivial and fully specified (“make the icon cornflower blue”): still attach a feature. If it **cannot** change approved behavior → short echo, do it, stop. If it might → enhancement.

“Fix this”, timeout, race, crash, failing test → bug classes, **not** brainstorm first.

“Add/build/we need X” → new or enhancement, **not** implement first.

## Report (short, then hand off)

- Feature ID, name, slug (or proposed, waiting confirm)
- How it works today / what would be touched
- Classification + next stage file
- Missing, outdated, or conflicting docs (spec vs code)

Then read **only** that next file. Do not keep discovering.

## Red flags

| Thought | Reality |
|---|---|
| “I need more context first” | This file says *how* to look. Read headers, then match. |
| “Let me explore the repo first” | Exploration without a feature is how duplicate folders happen. |
| “Similar name, I’ll make uart-driver-2” | That is a duplicate. Use the existing slug. |
| “I’ll start a spec while I look” | No spec until slug/ID confirmed, no brainstorm until classified. |
| “Probably a new feature” | Guessing. Ask which, or confirm no match. |
| “Simple bug, skip discovery” | Still attach the feature so debug updates the right pack. |
| “I remember this feature” | Re-read the current spec header. Specs change. |

## Do not

- Invent requirements
- Start implementation, scaffolding, or installs
- Open `brainstorm.md` before a match (except after they confirmed a **new** slug)
- Write dated one-off specs outside `docs/features/<slug>/`
