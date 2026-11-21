# Plan — Idle weather screen

## Feature ID

IDLE-001

## Slug

`idle-screen`

## Implementation status

In progress (simulator slice complete; hardware timing not claimed)

**Acceptance:** Plan accepted 2026-11-21. Inline execute; Figma before firmware UI.

## Testing strategy

Host simulator tests for `idle_minutes` persistence, idle vs sleep clocks,
chrome-off weather enter, awake restore, and sleep-cover wake. Run only
through `.\sim\run.ps1 -Test`. Hardware idle/sleep wall-clock timing is not
claimed until that check is run.

## Current slice

**Goal:** Independent idle timeout that shows chrome-less WX-001 weather, then
existing display sleep from that moment.

**Architecture:** Persist `idle_minutes` next to sleep. `ui_sleep_tick` posts
into `STATE_IDLE_WEATHER`. That state reuses `enter_weather` without the title
bar and hides the status bar. Sleep cover and wake locks stay as today.

**Tech stack:** ESP-IDF C, deck JSON settings, LVGL 9, `figma/` preview, host
CMake tests, `.\sim\run.ps1 -Test`.

**Spec:** `docs/features/idle-screen/spec.md`

**Design:** `docs/features/idle-screen/design.md`

### Global constraints

- Default idle Never (`idle_minutes` 0 / missing key).
- Idle choices 2 / 5 / 10 / 30 / Never; sleep unchanged.
- Firmware UI only after Figma approval.
- Tests use `.\sim\run.ps1 -Test`.
- Do not change WX-001 fetch, place persist, or `--` rules.

### Review focus

- Sleep Never must still enter idle weather.
- Idle Never must never show idle weather (sleep from last touch as today).
- Sleep-cover tap must not restore the pre-idle screen.
- User-opened `STATE_WEATHER` must keep status bar, back, and settings.
- JSON without `idle_minutes` must load as Never, not as sleep minutes.

## File map

- Settings persist: `deck.h` / `deck.c` / `deck_storage_json.c` / `deck_sync.c` /
  `hal.h` / `hal_storage_json.c`
- Clocks: `ui_sleep.c` / `ui_sleep.h`
- SM: `ui_sm.c` / `ui_sm.h`
- Chrome + weather enter: `ui_chrome.c` / `ui_priv.h` / `scr_weather.c`
- Settings UI: `scr_settings.c`
- Figma: `figma/src/App.tsx`, `figma/src/index.css`
- Tests: `sim/test_idle_settings.c` (new), `sim/test_display_sleep.c`,
  `sim/test_idle_ui.c` (new), `sim/CMakeLists.txt`

## Current work

| ID | Objective | Files | Tests | Status | Depends on |
|---|---|---|---|---|---|
| IDLE-T-01 | Persist `idle.min`; default Never | deck, JSON, hal settings | `test_idle_settings` | Completed | none |
| IDLE-T-02 | Idle then sleep clocks; inhibit | `ui_sleep`, SM post | `test_display_sleep` | Completed | IDLE-T-01 |
| IDLE-T-03 | Figma idle weather + idle timeout | `figma/` | visual review | Completed | none |
| IDLE-T-04 | Chrome-off weather enter; settings rows | chrome, weather, settings | `test_idle_ui` | Completed | IDLE-T-01, IDLE-T-03 |
| IDLE-T-05 | Awake restore; sleep-cover wake | SM, `ui_sleep` | `test_idle_ui`, `test_display_sleep` | Completed | IDLE-T-02, IDLE-T-04 |

### IDLE-T-01: Persist idle minutes

**Status:** Completed

**Depends on:** none

**Files:**

- Modify: `components/deck/include/deck/deck.h` (`DECK_ACT_SET_IDLE`,
  `deck_settings_idle_t { uint8_t min; }` on `deck_settings_attr_t`)
- Modify: `components/deck/src/deck.c` (create Settings: `idle.min = 0`;
  `act_settings_idle_min` like sleep; dispatch `DECK_ACT_SET_IDLE`)
- Modify: `components/hw/include/hal/hal.h` (`idle_minutes` on
  `hw_persisted_settings_t`)
- Modify: `components/deck/src/deck_storage_json.c`,
  `components/hw/src/hal_storage_json.c` (write/read `"idle_minutes"`)
- Modify: `components/deck/src/deck_sync.c` (copy `idle.min` <-> `idle_minutes`)
- Test: `sim/test_idle_settings.c` (new); add CMake target next to
  `test_weather_backend`

**Interfaces:**

- Consumes: existing settings JSON object and `DECK_ACT_SET_SLEEP`
- Produces: `settings.idle.min` (0 = Never); `DECK_ACT_SET_IDLE` with
  `arg.u8` in `{0,2,5,10,30}`; missing JSON key leaves 0; `SET_IDLE` does not
  change `sleep.min`

- [ ] **Step 1: Write the failing test** — `test_idle_settings`: after
      `deck_init`, Settings `idle.min == 0` and `sleep.min == 10`.
      `deck_action(sid, DECK_ACT_SET_IDLE, &(deck_act_arg_t){.u8 = 2})` then
      `idle.min == 2` and `sleep.min` unchanged. Persist and re-init: `idle.min
      == 2`. Load JSON settings object without `idle_minutes`: `idle.min == 0`.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `.\sim\run.ps1 -Test` (or the
      `test_idle_settings` binary). Expected: FAIL (`DECK_ACT_SET_IDLE` /
      `idle.min` not defined).
- [ ] **Step 3: Implement `DECK_ACT_SET_IDLE` and JSON `idle_minutes`** in the
      files above. Default and missing key are 0.
- [ ] **Step 4: Run it (expect PASS)** — Run: `.\sim\run.ps1 -Test`. Expected:
      PASS including `test_idle_settings`.

### IDLE-T-02: Idle and sleep clocks

**Status:** Completed

**Depends on:** IDLE-T-01

**Files:**

- Modify: `components/ui/src/ui_sleep.c`, `components/ui/src/ui_sleep.h`
- Modify: `components/ui/src/ui_sm.c`, `components/ui/src/ui_sm.h`
  (`STATE_IDLE_WEATHER`, `EVENT_OPEN_IDLE_WEATHER`; idle may be posted from any
  non-idle state; remember previous state)
- Test: `sim/test_display_sleep.c`

**Interfaces:**

- Consumes: `settings.idle.min`, `settings.sleep.min`, existing wake locks
- Produces: `EVENT_OPEN_IDLE_WEATHER` when idle due; `idle_shown_at` stamp;
  sleep elapsed vs that stamp; idle Never uses last-touch sleep as today;
  Focus/camera locks block idle and sleep

- [ ] **Step 1: Write the failing tests** in `test_display_sleep.c`:
      1. Idle Never, sleep 2: after 120000 ms `hw_backlight_get() == 0` and
         `ui_sm_state() != STATE_IDLE_WEATHER` (today).
      2. Idle 2, sleep 10: after 120000 ms `ui_sm_state() == STATE_IDLE_WEATHER`
         and backlight still the settings pct; after 600000 ms more (720000
         from last touch) backlight 0.
      3. Idle 2, sleep 0: after 120000 ms idle weather; after 600000 ms more
         backlight still on and still `STATE_IDLE_WEATHER`.
      4. Idle 2, Focus `timer.run == true`: after 120000 ms not idle, backlight
         on.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `.\sim\run.ps1 -Test`. Expected:
      FAIL (no idle state / sleep Never still early-returns before idle).
- [ ] **Step 3: Implement tick branches** in `ui_sleep_tick`: do not treat
      `sleep.min == 0` as “do nothing” when `idle.min != 0`. Post
      `EVENT_OPEN_IDLE_WEATHER` once; then sleep vs `idle_shown_at`.
- [ ] **Step 4: Run it (expect PASS)** — Run: `.\sim\run.ps1 -Test`. Expected:
      PASS. Existing Never-sleep and Focus lock cases still pass.

### IDLE-T-03: Figma idle layout and idle timeout

**Status:** Completed

**Depends on:** none

**Files:**

- Modify: `figma/src/App.tsx`, `figma/src/index.css`

**Interfaces:**

- Consumes: existing weather body and sleep timeout list styles
- Produces: `idle-weather` screen (no status bar, no title bar; city through
  7-day shifted up); Sleep display second row “Idle timeout”; idle picker with
  the same 2 / 5 / 10 / 30 / Never options. ASCII `-` only in product strings.

- [ ] **Step 1: Design in `figma/`** using `COL_CARD` / `COL_LINE` / `COL_LIME`
      and existing timeout-row / weather-hero styles. Reuse weather body; do
      not restyle a second forecast.
- [ ] **Step 2: Show the preview to the user** — `figma/` Vite preview. Wait
      for explicit visual OK. Do not start IDLE-T-04 firmware UI before that.
- [ ] **Step 3: No simulator test** — visual gate only.

### IDLE-T-04: Weather idle enter and settings UI

**Status:** Completed

**Depends on:** IDLE-T-01, IDLE-T-03

**Files:**

- Modify: `components/ui/src/ui_chrome.c`, `components/ui/src/ui_priv.h`
  (`ui_chrome_set_idle(bool)`: hide 40px status bar; content 480x480 at y 0
  when idle, 480x440 at y 40 when not)
- Modify: `components/ui/src/scr_weather.c` (`enter_weather`: if
  `ui_sm_state() == STATE_IDLE_WEATHER`, skip `ui_title_bar_action`; still call
  `paint_weather`. Register the same ops for `STATE_IDLE_WEATHER`.)
- Modify: `components/ui/src/scr_settings.c` (Sleep display: second timeout
  row; timeout list writes `DECK_ACT_SET_IDLE` when opened as idle)
- Modify: `components/ui/src/ui_sm.c` (sleep <-> idle-timeout navigation)
- Test: `sim/test_idle_ui.c` (new)

**Interfaces:**

- Consumes: `STATE_IDLE_WEATHER`, `DECK_ACT_SET_IDLE`, WX-001 `paint_weather`
- Produces: idle enter with no back/settings widgets; user `STATE_WEATHER`
  unchanged; settings idle row; `ui_chrome_set_idle(false)` on weather idle
  exit

- [ ] **Step 1: Write the failing test** — `test_idle_ui`: boot, set idle 2,
      advance 120000 ms (or `ui_sm_post(EVENT_OPEN_IDLE_WEATHER)` after home).
      Assert `ui_sm_state() == STATE_IDLE_WEATHER`,
      `lv_obj_get_y(ui_content()) == 0`, `lv_obj_get_height(ui_content()) ==
      480`, city label present (`"No city set"` or place),
      `EVENT_OPEN_WEATHER_SETTINGS` leaves state idle. Open `STATE_WEATHER` from
      home: content y 40, height 440. No place / invalid snapshot: idle still
      opens and temperature label is `"--"`.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `.\sim\run.ps1 -Test`. Expected:
      FAIL (idle enter still builds title bar / chrome).
- [ ] **Step 3: Implement chrome + skip title bar + settings idle row** after
      Figma OK. Do not duplicate `paint_weather`.
- [ ] **Step 4: Run it (expect PASS)** — Run: `.\sim\run.ps1 -Test`. Expected:
      PASS `test_idle_ui` and existing `test_weather_ui`.

### IDLE-T-05: Restore and sleep-cover wake

**Status:** Completed

**Depends on:** IDLE-T-02, IDLE-T-04

**Files:**

- Modify: `components/ui/src/ui_sleep.c` (awake pointer in idle posts restore;
  asleep pointer only wakes backlight)
- Modify: `components/ui/src/ui_sm.c` (`EVENT_IDLE_DISMISS` restores remembered
  state; invalid remembered state -> `STATE_HOME`)
- Test: `sim/test_idle_ui.c`, `sim/test_display_sleep.c`

**Interfaces:**

- Consumes: remembered SM state; `s_asleep` cover
- Produces: awake tap -> previous screen + chrome on + timers reset; sleep
  cover tap -> backlight on, still `STATE_IDLE_WEATHER`

- [ ] **Step 1: Write the failing tests** — From home, enter idle, pointer
      press/release while awake: `ui_sm_state() == STATE_HOME` and content y
      40. Enter idle, wait until backlight 0, press/release: backlight restored
      and `ui_sm_state() == STATE_IDLE_WEATHER`.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `.\sim\run.ps1 -Test`. Expected:
      FAIL (tap wakes and/or leaves idle).
- [ ] **Step 3: Implement dismiss vs wake in `on_pointer` / SM restore.**
- [ ] **Step 4: Run it (expect PASS)** — Run: `.\sim\run.ps1 -Test`. Expected:
      PASS. Hardware timing still not claimed.

## Completed milestones

None.

## Outstanding issues

Hardware idle/sleep wall-clock check is not in this slice.

## Rulings

None.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-21 | IDLE-H-05 | Draft plan: persist idle, clocks, Figma, chrome-off enter, restore. | Design accepted. | design.md |
| 2026-11-21 | IDLE-H-06 | Plan accepted; execute inline; Figma before firmware UI. | User: inline so Figma can be approved first. | chat |
| 2026-11-21 | IDLE-H-07 | Simulator slice implemented; IDLE-T-01..05 Completed. | Figma OK; `.\sim\run.ps1 -Test` passed. | chat |
