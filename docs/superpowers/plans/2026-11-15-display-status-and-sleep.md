# Display Status and Sleep Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Show a lime Wi-Fi icon only when connected and blank the display after the saved touch inactivity timeout, except while Pomodoro runs.

**Architecture:** Keep Wi-Fi display logic in the existing chrome. Add one global UI sleep controller, driven by the UI tick and touch input, with a black wake surface that consumes the first touch. The hardware backlight is turned off and restored to the persisted brightness.

**Tech Stack:** C11, LVGL 9, ESP-IDF 6.1, Waveshare BSP, SDL simulator.

**Spec:** `docs/superpowers/specs/2026-11-15-wifi-indicator-display-sleep-design.md`

## Global Constraints

- Work on the current branch; do not create, switch, merge, rebase, delete, or push branches.
- Before firmware UI source changes, update the shared DeskDECK Figma Make design and `figma/`, show it to the user, and wait for explicit approval per `AGENTS.md`.
- Use `COL_LIME` (`#D6F66F`) for connected Wi-Fi; hide the icon in all other states.
- Respect the persisted 2, 5, 10, 30 minute and Never timeout choices; preserve saved brightness and the current page.
- Use only `sim/run.ps1` for simulator builds, runs, and tests.

## Review Focus

- Disconnect/reconnect while navigating: icon visibility and battery alignment update without reopening a page (Task 1 check).
- Touch held during wake: no tap-through to the page underneath (Task 2 test).
- Timeout changed to Never while asleep: display wakes and stays awake (Task 2 test).
- Pomodoro starts remotely while asleep or runs on another page: display wakes and remains awake through breaks (Task 2 test).
- Brightness changed before a later sleep: wake restores the latest saved percentage, not zero or an old value (Task 2 test).

---

### Task 1: Figma review and connected Wi-Fi icon

**Files:**
- Modify: shared Figma Make project and matching `figma/src/App.tsx` / `figma/src/index.css` as needed
- Modify: `components/ui/src/ui_chrome.c`

**Interfaces:**
- Consumes: `deck_settings_wifi_t.state` and `DECK_WIFI_STATE_CONNECTED` from `deck/deck.h`.
- Produces: no new public interface.

- [ ] **Step 1: Update the shared Figma Make header** to show `#D6F66F` Wi-Fi only when connected, with the battery remaining aligned when the icon is hidden; sync `figma/`.
- [ ] **Step 2: Show both connected and disconnected Figma states to the user and obtain explicit approval** before touching `components/ui/src/ui_chrome.c`.
- [ ] **Step 3: Change `ui_chrome_paint(void)`** to use `lv_obj_set_hidden(s_wifi, state != DECK_WIFI_STATE_CONNECTED)` and recolor the shown icon to `COL_LIME`; initialize hidden state before first paint.
- [ ] **Step 4: Run `./sim/run.ps1 -Test`** and check connected, disconnecting, and disconnected UI states through the simulator using its Wi-Fi settings. Expected: green only when connected; battery remains at the right edge.
- [ ] **Step 5: Commit** only the Figma and Wi-Fi header changes on the current branch.

### Task 2: Global touch inactivity controller

**Files:**
- Create: `components/ui/src/ui_sleep.c`, `components/ui/src/ui_sleep.h`
- Modify: `components/ui/src/ui.c`, `components/ui/CMakeLists.txt`, `sim/CMakeLists.txt`, `sim/run.ps1`
- Test: `sim/test_display_sleep.c`

**Interfaces:**
- Consumes: `deck_get_obj(deck_find(DECK_TYPE_SETTINGS), ...)`, `deck_get_obj(deck_find(DECK_TYPE_FOCUS), ...)`, `hw_backlight_set(uint8_t)`, LVGL pointer input and tick APIs.
- Produces: `void ui_sleep_init(void)` and `void ui_sleep_tick(void)` in `ui_sleep.h`; internal wake-lock bitmask for future inhibitors.

- [ ] **Step 1: Write failing `test_display_sleep` cases** for 2-minute timeout, Never, waking touch consumed through release, saved brightness restoration, timeout change, and focus running in all three phases on another page.
- [ ] **Step 2: Run `./sim/run.ps1 -Test`** with the new target wired into the script and confirm the new tests fail for missing sleep behavior.
- [ ] **Step 3: Implement `ui_sleep_init` and `ui_sleep_tick`** with a monotonic LVGL idle clock, a full-screen black top-level wake surface, backlight 0 on sleep and saved brightness on wake. Observe pointer press globally while awake; keep the wake surface active through release while asleep. Do not persist the temporary zero.
- [ ] **Step 4: Wire the controller into `ui_init` and the existing 200 ms UI timer**, and add it to firmware and simulator builds. Keep touch registration independent of screen state.
- [ ] **Step 5: Run `./sim/run.ps1 -Test`**. Expected: all existing and new simulator tests pass. Launch the simulator through `./sim/run.ps1` for a visual sleep/wake check; verify physical GT911 wake and backlight behavior on hardware when available.
- [ ] **Step 6: Commit** the controller, wiring, and tests on the current branch.
