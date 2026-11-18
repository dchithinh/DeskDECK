# Document

Goal: draft and obtain explicit acceptance of each canonical document in order:
`spec.md`, then `design.md`, then `plan.md`. Their main sections contain the
approved current state; History only highlights each change.

Announce: `Using FeatureFlow: document`.

## When

Gate A just passed, or a docs-only edit. If the edit could be read as a behavior
change, get a short OK. Draft the earliest affected canonical file only; do not
draft its successor until the user explicitly accepts it.

## Spec (`spec.md`) — WHAT

Use `assets/spec.md`.

- Same meaning → same ID, updated text.
- New requirement → next unused numeric suffix for `{CODE}-REQ-NN`; for
  example, `{CODE}-REQ-10` is followed by `{CODE}-REQ-11`.
- Do not delete a requirement. Mark **deprecated** or **removed** + history line.
- The Requirements table is the latest approved requirements, not a changelog.
- Update the Requirements table before adding its History highlight:
  `Date | Change ID | Summary | Reason | Reference`.

Status per requirement: `proposed` | `approved` | `deprecated` | `removed`.

## Design (`design.md`) — HOW

Use `assets/design.md`. Include only sections that apply: architecture, components, interfaces, data, control flow, errors, concurrency, requirement-ID mapping, decisions.

Update the relevant design section before adding its History highlight. Draft it
only after the user accepts the relevant `spec.md`.

Mermaid when a diagram is clearer. Do not invent timing, memory, or hardware numbers.

If a bug fix changes control flow, update design and record why.

## Consistency

Every approved requirement is in design or explicitly out of scope in spec. Do
not invent completed plan tasks here. Cross-feature: link the other Feature ID;
do not copy its requirements. Draft `plan.md` only after the user accepts both
the relevant `spec.md` and `design.md`.

## Acceptance sequence

1. Draft `spec.md`, show its diff summary and affected requirement IDs, then
   wait for explicit acceptance. Do not draft `design.md` or `plan.md` yet.
2. After spec acceptance, mark its approved state, delete
   `docs/features/<slug>/.proposal.md` if present, draft `design.md`, and wait
   for explicit acceptance.
3. After design acceptance, mark its approved state, draft `plan.md`, and wait
   for explicit acceptance.
4. After plan acceptance, mark its tasks `Approved`; implementation may proceed
   through `implement.md` unless this is docs-only.

## Do not

- Put new requirements only in the history table
- Put a design or plan change only in its history table
- Create `spec2.md`, dated copies, or a new slug for an update
- Overwrite spec from observed code without asking which is wrong
