# Design — Idle weather screen

## Feature ID

IDLE-001

## Status

approved

**Acceptance:** Design accepted 2026-11-21.

## Architecture overview

Idle is a **mode of the existing weather screen** (WX-001), not a second
weather object. Settings store `idle_minutes` next to `sleep_minutes`. The
display idle/sleep tick (`ui_sleep`) owns both clocks. When idle is due it
posts into the UI state machine; weather paints without chrome; sleep then
uses the same backlight-off cover as today.

```text
no touch
  |-- idle Never -----> sleep timer from last touch (today)
  `-- idle N min -----> after N: STATE_IDLE_WEATHER, chrome off
                              `-- sleep M min from idle-show -> backlight 0
                              `-- sleep Never -> stay on idle weather
```

## Components

- **Settings idle field:** `idle.min` on the settings object (0 = Never). Same
  option list as sleep. Shown on the existing Sleep settings area as a second
  timeout so the two stay independent but findable. Persisted as JSON
  `idle_minutes`.
- **Idle/sleep tick:** extends `ui_sleep_tick`. Tracks last touch (existing).
  When idle is enabled and not inhibited, after idle minutes posts
  `EVENT_OPEN_IDLE_WEATHER` (name may match the SM table). Records
  `idle_shown_at`. Sleep minutes then elapse from that stamp, not from last
  touch. When idle is Never, sleep compares last touch as today.
- **UI SM:** `STATE_IDLE_WEATHER`. On enter, remember the previous state.
  Weather screen builds without title bar; chrome hides the status bar and
  stretches content to the full panel. Awake pointer on this state restores
  the remembered state and shows chrome again.
- **Weather screen (WX-001 reuse):** one `paint_weather` path. Idle enter
  skips `ui_title_bar_action`. Data, fetch, and `--` rules stay WX-001.
- **Sleep cover:** unchanged black sys-layer cover + backlight 0. Underneath
  remains idle weather, so wake shows idle weather.

Figma (`figma/`) is the visual source for the idle weather layout (no status
bar, no title bar, content up) and the Settings idle timeout control.
Firmware UI is written only after that preview is approved.

## Interfaces

- Deck: settings action to set idle minutes (0 / 2 / 5 / 10 / 30), parallel
  to sleep minutes.
- Storage: `idle_minutes` in the settings JSON object; missing key → 0
  (Never).
- UI SM: event into `STATE_IDLE_WEATHER`; exit event back to the stored prior
  state. Opening weather from home/chip is still `STATE_WEATHER` with chrome.
- `ui_sleep_set_wake_lock`: Focus and camera keep using it; a held lock
  blocks idle entry and sleep.

## Data

**Persistent:** `idle_minutes` (uint, 0 = Never) with settings. Default 0.

**RAM only:** previous SM state for restore; timestamp when idle weather was
shown (sleep origin); whether idle view is active (the SM state).

No extra weather snapshot. Idle reads the same WX-001 RAM forecast.

## Control flow

```mermaid
stateDiagram-v2
  [*] --> Active: last touch
  Active --> IdleWeather: idle min elapsed and idle not Never and not inhibited
  Active --> Asleep: idle Never and sleep min elapsed and sleep not Never
  IdleWeather --> Asleep: sleep min from idle-show and sleep not Never
  IdleWeather --> Active: awake touch restore prior screen
  Asleep --> IdleWeather: wake (idle was showing)
  Asleep --> Active: wake (idle was Never)
```

1. Touch (press/release) updates last touch while not asleep. If asleep, wake
   backlight only (existing).
2. If wake lock held (Focus run or camera view) or both timeouts Never: do
   not idle, do not sleep.
3. If idle Never: if sleep due from last touch, blank panel.
4. If idle set and not already idle weather: if idle due from last touch,
   enter idle weather, hide chrome, skip title bar, set idle-shown time.
5. If already idle weather: if sleep due from idle-shown time, blank panel.
6. Awake touch in idle weather: show chrome, restore previous SM state, reset
   last touch (and clear idle-shown).

Entering idle does not queue an extra weather fetch beyond WX-001 rules
(opening the view may still queue if WX-001 would on a normal weather open
with a place and no snapshot).

## Error handling and recovery

No weather object / no place / invalid snapshot: still enter idle weather
layout; labels use `--` (WX-001). SM restore target invalid (e.g. object
gone): fall back to home. JSON without `idle_minutes`: Never.

## Concurrency and resources

Idle/sleep decisions run on the UI tick with existing sleep, not on the
weather HTTP worker. No extra threads. Do not invent buffer sizes.

## Requirement mapping

| Requirement ID | Design element |
|---|---|
| IDLE-REQ-01 | Settings `idle.min`, JSON `idle_minutes`, Sleep screen second timeout, default 0 |
| IDLE-REQ-02 | `ui_sleep_tick` idle-Never branch: sleep from last touch only |
| IDLE-REQ-03 | Tick posts idle weather; sleep cover not shown until idle state |
| IDLE-REQ-04 | Sleep elapsed vs `idle_shown_at`; sleep 0 skips blank |
| IDLE-REQ-05 | Hide status bar; skip weather title bar; content full height |
| IDLE-REQ-06 | No title bar / no settings affordance on idle enter |
| IDLE-REQ-07 | Sleep cover wake vs idle-state pointer restore |
| IDLE-REQ-08 | Existing wake locks block idle and sleep |
| IDLE-REQ-09 | Same `paint_weather` placeholders |
| IDLE-REQ-10 | Figma then firmware UI |

## Decisions and tradeoffs

- **Reuse weather + hide chrome** instead of a duplicate screen, so forecast
  widgets cannot drift (proposal pick).
- **Dedicated SM state** so “previous screen” is a real restore, not “always
  home”, and so `STATE_WEATHER` (user opened the app) stays distinct from
  idle (no back/settings).
- **Sleep origin = idle-shown time**, not last touch, so idle always appears
  when enabled even if sleep minutes are shorter than idle minutes.
- **Idle timeout lives on the Sleep settings screen** as a sibling row, not
  a new top-level Settings app, so both timers are configured in one place
  without merging them into one value.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-21 | IDLE-H-03 | Draft design: SM idle state, chrome-off weather, independent timers. | Spec accepted. | spec.md |
| 2026-11-21 | IDLE-H-04 | Design accepted. | User accepted the draft design. | chat |
