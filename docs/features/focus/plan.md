# Plan — Focus timer pause on navigation

## Feature ID

FOCUS-001

## Slug

`focus`

## Implementation status

In progress

**Acceptance:** Current work and implementation approved 2026-11-24.

## Testing strategy

- Exercise the Figma preview's Timer-to-Today, Timer-to-Week, settings, and Home paths.
- Add a failing simulator regression check before firmware UI source changes.
- Run `./sim/run.ps1 -Test` after the change. Device timing remains unverified until tested on hardware.

## Current slice

**Goal:** Pause a running Focus timer whenever the user leaves the Timer tab, while preserving the remaining time for explicit resume.

**Architecture:** The Focus UI sends the existing deck pause action at navigation boundaries. The deck retains remaining time. The Figma preview mirrors this behavior and is approved before firmware UI source changes.

**Tech stack:** React Figma preview, C/LVGL firmware UI, and the existing simulator.

**Spec:** `docs/features/focus/spec.md`

**Design:** `docs/features/focus/design.md`

### Global constraints

- Before changing firmware UI source, update Figma, keep the `figma/` preview in sync, and obtain explicit design approval.
- Build and run the simulator only through `./sim/run.ps1`; use `-Test` for tests.

### Review focus

- Switching between Today and Week after the timer has paused must not resume it.
- Returning from settings or Home must show the retained time with Start available.
- An already paused timer must stay paused on navigation.

## Current work

| ID | Objective | Files | Tests | Status | Depends on |
|---|---|---|---|---|---|
| FOCUS-T-01 | Update the Figma preview and obtain explicit approval. | `figma/src/App.tsx`, `figma/src/index.css` | Preview build and user review | Completed | None |
| FOCUS-T-02 | Add failing regression checks, then pause on Focus navigation and align labels. | `sim/test_focus_layout.c`, `components/ui/src/scr_focus.c` | `./sim/run.ps1 -Test` | In Progress | FOCUS-T-01 approval |

### FOCUS-T-01: Figma behavior preview

**Status:** Completed

**Depends on:** None

**Files:**

- Modify: `figma/src/App.tsx`
- Test: Figma preview interaction

**Interfaces:**

- Consumes: existing `running`, `focusTab`, and screen navigation state.
- Produces: preview that pauses when Timer loses focus.

- [x] Make Timer-to-Today, Timer-to-Week, settings, and Home navigation set `running` false.
- [x] Show Resume only for a paused session in progress and align the approved countdown and labels.
- [x] Build the preview and show it for explicit approval (approved in chat 2026-11-24).

### FOCUS-T-02: Firmware navigation pause

**Status:** In Progress

**Depends on:** FOCUS-T-01 and its explicit design approval

**Files:**

- Modify: `sim/test_focus_layout.c`
- Modify: `components/ui/src/scr_focus.c`
- Test: `sim/test_focus_layout.c`

**Interfaces:**

- Consumes: `deck_action(s_id_focus, DECK_ACT_PAUSE, NULL)`.
- Produces: pause on Timer-tab exit while retaining the deck timer's `remain_s`.

- [ ] Add simulator checks: start a timer, navigate to Today, Week, settings, and Home in turn, and assert `run == false` and unchanged `remain_s`; check Resume continues. Assert the four work-state labels, long-break countdown, and settings text.
- [ ] Run `./sim/run.ps1 -Test` and observe the new check fail before changing production code.
- [ ] Add the pause action to the Focus navigation paths.
- [ ] Run `./sim/run.ps1 -Test` and confirm all simulator tests pass.

## Completed milestones

None.

## Outstanding issues

None.

## Rulings

None.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-24 | FOCUS-REQ-01 | Plan Figma preview and firmware navigation pause. | Prevent counting time away from Timer. | User approval in this chat |
