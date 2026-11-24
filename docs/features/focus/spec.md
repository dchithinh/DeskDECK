# Focus timer

## Feature ID

FOCUS-001

## Slug

`focus`

## Status

approved

**Acceptance:** The Timer-tab pause requirement and spec were accepted 2026-11-24.

## Purpose

Count focus time only while the user is on the Focus Timer tab.

## Scope

### In scope

- Pause a running timer when the user leaves the Timer tab for Today, Week, Focus settings, or Home.
- Preserve the remaining time and require an explicit Resume to continue a paused, partially completed focus session.

### Out of scope

- Changes to session duration, completed-session history, or break settings.
- New controls or styling beyond the approved two-line timer label.

## Assumptions

- The existing pause action preserves the remaining time.

## Constraints

- Follow the project's Figma-first approval process before changing firmware UI source.

## Inputs and outputs

- Input: navigation away from the Timer tab while the timer is running.
- Output: the timer is paused with its remaining time retained; Resume continues a partially completed focus session.

## Error handling

- Leaving the tab when the timer is already paused requires no timer state change.

## Requirements

| ID | Statement | Status |
|---|---|---|
| FOCUS-REQ-01 | When the user leaves the Focus Timer tab while its timer is running, including switching to Today or Week, opening Focus settings, or returning Home, the timer shall pause and retain its remaining time. Returning to the Timer tab shall display that time and require an explicit action to resume counting. | approved |
| FOCUS-REQ-02 | For a paused, partially completed focus session only, the Timer action shall read Resume and continue that session when pressed. A focus session that has not started shall read Start; a running session shall read Pause; a completed session shall read Again. | approved |
| FOCUS-REQ-03 | The Timer circle shall show a two-line LONG BREAK / IN N countdown, where N is the number of focus sessions remaining before the fixed four-session long break. The timer status shall show Ready to Focus when fresh, Paused when stopped partway, Stay Focused while running, and Nice work when complete. Focus settings shall show Focus Settings and Focus - Short Break - Long Break. | approved |

## Acceptance criteria

- Start a timer, switch to Today or Week, wait, and return. The remaining time has not decreased while away and counting resumes only after Resume.
- Repeat through Focus settings and Home.
- Verify Resume appears only for a paused, partially completed focus session; Start, Pause, and Again remain for fresh, running, and completed sessions respectively.
- Verify the long-break countdown and timer status labels for fresh, paused, running, and completed focus states, and the approved Focus settings text.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-24 | FOCUS-REQ-01 | Pause on leaving Timer tab, retaining time. | Prevent time away from the Timer tab from counting as focus. | User approval in this chat |
| 2026-11-24 | FOCUS-REQ-02 | Show Resume only for a paused focus session in progress. | Distinguish continuing a session from starting one. | User approval in this chat |
| 2026-11-24 | FOCUS-REQ-03 | Clarify the long-break countdown, timer status, and settings text. | Remove daily-limit ambiguity and align the approved preview. | User approval in this chat |
