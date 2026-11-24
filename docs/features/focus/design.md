# Design — Focus timer pause on navigation

## Feature ID

FOCUS-001

## Status

approved

**Acceptance:** Design accepted 2026-11-24.

## Architecture overview

The Focus screen handles navigation, and the deck owns timer state. Navigation invokes the deck's existing pause action; the timer's remaining seconds stay in the deck object.

## Components

- `scr_focus.c`: pause when switching from Timer to Today or Week, and when leaving Focus for settings or Home while Timer is active.
- `scr_focus.c`: choose the work-phase action label from timer state: Pause when running, Again at zero, Resume when paused with `0 < remain_s < len_s`, and Start when the full duration remains.
- `deck_focus.c`: use the existing `DECK_ACT_PAUSE` behavior, which preserves `remain_s`.
- `figma/src/App.tsx`: mirror the same pause rule for tab and screen navigation in the preview.
- `figma/src/App.tsx`: mirror the work-phase action labels using `seconds` and `sessionLength`.
- `scr_focus.c` and the Figma preview: render LONG BREAK and IN N on two lines, using the existing four-session cycle position for N. Show Ready to Focus, Paused, Stay Focused, or Nice work for fresh, paused, running, and completed work states. Use the approved Focus Settings and routine text.
- The Timer orbit remains 214 px with a 192 px inner face. Use the Figma preview's 48 px time and 14 px supporting text sizes in the firmware so the two-line countdown fits with the same spacing.

## Interfaces

- `deck_action(s_id_focus, DECK_ACT_PAUSE, NULL)` requests a pause. An already paused timer needs no state change.

## Data

- The existing timer `run` and `remain_s` fields express paused state and remaining time. No new persisted field is required.

## Control flow

1. When switching from Timer to Today or Week, pause before showing the selected tab.
2. When leaving Focus for settings or Home while Timer is active, pause before navigating.
3. Return to Timer with the preserved remaining time. The existing timer action resumes counting when pressed.
4. For a paused, partially completed focus session, show Resume and use the existing toggle action to continue the retained time. Fresh, running, and completed sessions show Start, Pause, and Again respectively.

## Error handling and recovery

- A pause request on an already paused timer leaves timer state unchanged.

## Concurrency and resources

- Navigation and timer actions use the existing UI event and deck action paths.

## Requirement mapping

| Requirement ID | Design element |
|---|---|
| FOCUS-REQ-01 | Pause on Timer-tab exit; retain `remain_s`; an explicit timer action resumes. Figma preview mirrors navigation behavior. |
| FOCUS-REQ-02 | Select Resume only when the paused work timer has `0 < remain_s < len_s`; otherwise retain Start, Pause, and Again for fresh, running, and completed work states. |
| FOCUS-REQ-03 | Show two-line long-break countdown from the four-session cycle position and the approved status and settings labels. |

## Decisions and tradeoffs

- Pause at navigation boundaries so time spent in other views cannot count. Reuse the deck pause action and the existing Start control.
- Keep the existing visuals and controls.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-24 | FOCUS-REQ-01 | Pause a running timer on Timer-tab exit. | Prevent counting time spent in other views. | User approval in this chat |
| 2026-11-24 | FOCUS-REQ-02 | Show Resume only for a paused work timer in progress. | Clarify that the existing session continues. | User approval in this chat |
| 2026-11-24 | FOCUS-REQ-03 | Clarify cycle countdown and screen labels. | Match the approved Figma preview. | User approval in this chat |
| 2026-11-24 | FOCUS-REQ-03 | Align firmware timer text sizes to the approved preview. | Restore space inside the timer circle. | User approval in this chat |
