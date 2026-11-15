# Clock Synchronization Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Correct full date and time from Wi-Fi, preserve it in the RTC for offline use, and keep Pomodoro durations stable across clock corrections.

**Architecture:** Keep PCF85063 boot seeding. Add ESP-IDF SNTP synchronization after Wi-Fi gets an IP address, using its configured hourly update; store successful corrections in the RTC. Drive active countdowns from monotonic elapsed time while wall time remains the source for display and history timestamps.

**Tech Stack:** C11, ESP-IDF 6.1 `esp_netif_sntp`, PCF85063 RTC, Windows SDL simulator.

**Spec:** `docs/superpowers/specs/2026-11-15-wifi-indicator-display-sleep-design.md`

## Global Constraints

- Work on the current branch; do not create, switch, merge, rebase, delete, or push branches.
- Keep RTC in UTC and existing ICT/Asia-Bangkok local-time conversion for UI and Pomodoro history.
- Use the existing `CONFIG_LWIP_SNTP_UPDATE_DELAY=3600000` (one hour); do not create a new application polling task or settings UI.
- Preserve focus phase sequencing, buzzer behavior, and persisted data formats.
- Use only `sim/run.ps1` for simulator builds, runs, and tests.

## Review Focus

- Invalid RTC date at boot: defer history rollover until a trusted date exists (Task 1 test).
- Network correction across midnight or a week boundary: label subsequent sessions correctly without clearing current-week data on a backwards jump (Task 1 test).
- Wall clock jumps forward/backward during active work or break: countdown duration and completion sound remain unchanged (Task 1 test).
- Wi-Fi disconnect or DNS failure: keep RTC-seeded time and retry on reconnection (Task 2 check).
- Repeated IP events: initialize SNTP once and avoid duplicate event registrations or RTC writes (Task 2 check).

---

### Task 1: Monotonic Pomodoro countdown and safe history dates

**Files:**
- Modify: `components/deck/src/deck.c`, `components/deck/src/deck_focus.c`, `components/deck/src/deck_focus.h`
- Modify: `sim/test_focus_backend.c`, `sim/test_pipeline.c` as needed

**Interfaces:**
- Consumes: existing `deck_focus_tick(deck_focus_attr_t *, time_t, bool)` and RTC-seeded `hw_clock_get`.
- Produces: a monotonic elapsed-seconds gate for focus countdown independent of `time_t`; existing public focus model unchanged.

- [ ] **Step 1: Add failing simulator tests** for forward and backward wall-clock steps during running work/breaks, exact one-second progression, completion only after elapsed duration, and no destructive history rollover from an invalid or backwards-corrected date.
- [ ] **Step 2: Run `./sim/run.ps1 -Test`**. Expected: the new tests expose wall-time gating or rollover failures.
- [ ] **Step 3: Replace the `s_last_tick` wall-time gate in `deck.c`** with elapsed monotonic seconds for countdown and player progression; continue passing current wall time to date/history work. Guard week reset against invalid or backwards-corrected dates, while allowing verified new-week rollover.
- [ ] **Step 4: Run `./sim/run.ps1 -Test`**. Expected: all focus and pipeline tests pass, including clock-step cases.
- [ ] **Step 5: Commit** countdown and history-guard changes on the current branch.

### Task 2: SNTP correction and RTC holdover

**Files:**
- Create: `components/board/src/board_time_sync.c`, `components/board/src/board_time_sync.h`
- Modify: `components/board/src/board_wifi.c`, `components/board/CMakeLists.txt`
- Test: board-level verification in an ESP-IDF build and on device; simulator test for the clock integration boundary where feasible.

**Interfaces:**
- Consumes: `IP_EVENT_STA_GOT_IP`, `esp_netif_sntp_init`, `NETIF_SNTP_TIME_SYNC`, `board_rtc_set(time_t)`.
- Produces: `bool board_time_sync_start(void)`; idempotent setup of the ESP-IDF SNTP service and one RTC write for each successful sync.

- [ ] **Step 1: Add a failing board-level test or test seam** for idempotent startup, successful sync writing UTC to RTC, and no RTC write on failure; keep transport-specific tests separate from simulator LVGL tests.
- [ ] **Step 2: Implement `board_time_sync_start`** called after the first got-IP event. Configure `pool.ntp.org`, register sync handling once, use the existing one-hour update interval, and write corrected system time to RTC from the SNTP event context rather than the Wi-Fi/IP callback.
- [ ] **Step 3: Build firmware with the project's ESP-IDF environment** and run `./sim/run.ps1 -Test`; verify SNTP header/API compatibility and that all simulator tests still pass.
- [ ] **Step 4: On hardware, check logs for initial sync, an RTC write, correct local date/time after reboot without Wi-Fi, and resync after disconnect/reconnect.** Document any hardware-only verification not available during implementation.
- [ ] **Step 5: Commit** SNTP integration and verification on the current branch.
