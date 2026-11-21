# Idle weather screen

## Feature ID

IDLE-001

## Slug

`idle-screen`

## Status

approved

**Acceptance:** Spec accepted 2026-11-21. Gate A: `.proposal.md` approved 2026-11-21.

## Purpose

Let the desk sit as a glanceable outdoor weather view after a chosen idle
time with no touch, then still blank the panel with the existing sleep
timeout. Idle and sleep are independent settings.

## Scope

### In scope

- Settings: an idle timeout, stored with other settings, with the same
  duration choices as sleep (2 / 5 / 10 / 30 minutes / Never).
- Default idle **Never** so existing desks keep today’s sleep-only behavior
  until the user opts in.
- When idle is not Never: after that many minutes with no touch, show the
  idle weather view. Sleep time is measured from that moment.
- When idle is Never: sleep works as today (no idle view).
- When sleep is Never and idle is set: idle weather stays until touch; the
  panel does not blank.
- Idle weather is the current weather screen (WX-001) with the status bar
  (clock, Wi-Fi, battery) and weather title bar (back, settings) removed;
  remaining content (city, condition line, temperature, stats, sun/clouds,
  7-day) stays as-is and shifts up into the freed space.
- Touch while the panel is asleep only restores backlight and leaves idle
  weather showing. Touch while awake on idle weather returns to the previous
  screen and resets idle and sleep timers.
- A running Focus session or an active camera view inhibits idle the same
  way it inhibits sleep.

### Out of scope

- Choosing a different idle destination (clock, camera, home, custom).
- Changing Open-Meteo fetch, place storage, or `--` placeholder rules
  (WX-001).
- Changing night-dim.
- Enforcing idle minutes less than sleep minutes in the UI.

## Assumptions

- The desk has the single weather object from WX-001.
- Users may pick any pair of idle and sleep durations; sleep is counted from
  idle-view show time, so idle can be longer than the sleep number.

## Constraints

- Firmware UI source changes require an updated shared Figma design and
  `figma/` preview, then explicit user approval.
- Simulator tests use `.\sim\run.ps1` (or `./sim/run.ps1`).
- Idle minutes persist across reboot with settings.

## Inputs and outputs

**Inputs:** idle timeout from Settings; sleep timeout from Settings; last
touch; Focus running; camera viewing; weather object/data from WX-001.

**Outputs:** idle weather view (chrome-less, content shifted up); return to
the previous screen on awake touch; display sleep (existing backlight-off
cover) after sleep minutes on the idle view, or as today when idle is Never.

## Error handling

No city or no live forecast: idle weather still appears and uses WX-001
placeholders (`--`). Idle must not crash or freeze the UI. Missing weather
object: still enter idle layout with placeholders, not a different app.

## Requirements

| ID | Statement | Status |
|---|---|---|
| IDLE-REQ-01 | Settings shall offer an idle timeout independent of sleep, with choices 2, 5, 10, and 30 minutes, plus Never. The choice shall persist across reboot. Factory/default idle shall be Never. | approved |
| IDLE-REQ-02 | When idle is Never, display sleep shall behave as it does today: after sleep minutes with no touch, the panel blanks; no idle weather view shall appear. | approved |
| IDLE-REQ-03 | When idle is a positive duration, after that many minutes with no touch DeskDECK shall show the idle weather view. Display sleep shall not occur before that view is showing. | approved |
| IDLE-REQ-04 | Once the idle weather view is showing, sleep minutes shall be counted from that moment. After that sleep duration with no touch, the panel shall blank as today. If sleep is Never, idle weather shall remain until touch. | approved |
| IDLE-REQ-05 | The idle weather view shall be the WX-001 weather screen without the status bar (clock, Wi-Fi, battery) and without the weather title bar (back, settings). City, condition line, temperature, stats, sun/clouds, and 7-day forecast shall remain. Layout shall shift up into the space those bars occupied. | approved |
| IDLE-REQ-06 | Idle weather shall have no back control and no settings control. | approved |
| IDLE-REQ-07 | Touch while the display is asleep shall restore backlight and leave idle weather showing. Touch while awake on idle weather shall return to the screen that was showing before idle and shall reset idle and sleep timers. | approved |
| IDLE-REQ-08 | A running Focus session or an active camera view shall inhibit idle entry and display sleep. | approved |
| IDLE-REQ-09 | With no place or no live forecast, idle weather shall still open and show WX-001 placeholders (`--`), not another screen. | approved |
| IDLE-REQ-10 | Settings idle timeout and idle weather layout shall use the shared DeskDECK visual language; firmware UI shall follow an approved Figma screen. | approved |

## Acceptance criteria

- Idle Never + sleep 10 min: after 10 min no touch, panel blanks; weather idle
  never appears.
- Idle 2 min + sleep 10 min: chrome-less weather at 2 min; panel blanks at 12
  min if still untouched.
- Idle 2 min + sleep Never: chrome-less weather at 2 min; panel stays on until
  touch.
- Idle weather has no clock/Wi-Fi/battery bar, no back, no settings; city,
  stats, art, and 7-day remain and sit higher on the panel.
- Awake tap on idle weather restores the previous screen.
- Sleep-cover tap only wakes; idle weather is still showing.
- Focus running or camera viewing does not enter idle or sleep.
- After reboot, the idle timeout choice is unchanged.
- Simulator: `.\sim\run.ps1 -Test`. Hardware sleep/idle timing is not claimed
  until that check is run.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-21 | IDLE-H-01 | Draft spec from Gate A proposal (idle weather, independent sleep). | User approved `.proposal.md`. | `.proposal.md` |
| 2026-11-21 | IDLE-H-02 | Spec accepted; requirements marked approved. | User accepted the draft spec. | chat |
