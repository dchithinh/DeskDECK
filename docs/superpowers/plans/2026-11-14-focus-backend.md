# Focus Backend Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make Focus settings, countdown cycles, current-week statistics, and distinct completion sounds work through one persistent Focus object.

**Architecture:** Keep `DECK_TYPE_FOCUS` as the single backend object, with `settings`, `timer`, and `history` attribute sections. A focused C module handles phase transitions and dated aggregation; `deck.c` applies actions and ticks it, `deck_sync` persists settings/history, the board/HAL plays queued buzzer patterns, and `scr_focus.c` renders backend snapshots.

**Tech Stack:** C, ESP-IDF 6.1, LVGL 9, Windows simulator, existing Deck JSON/NVS/SD storage.

**Spec:** `docs/superpowers/specs/2026-11-14-focus-backend-design.md`

## Global Constraints

- One Focus object with clearly separated `settings`, `timer`, and `history` sections.
- Work presets: 15, 25, 45 minutes; short break: 5 minutes; long break: 15 minutes after every fourth completed work phase.
- Daily goal: 30–480 minutes in steps of 30; defaults: 25-minute work, 150-minute goal, auto-start breaks on.
- Current local Monday–Sunday week only; up to three recent sessions; weekly goal 600 minutes; no cloud upload in this feature.
- Settings and current-week history persist; an unfinished timer resets to idle work on reboot.
- No I2C or storage I/O under the Deck lock or in a timer callback. Completion sounds are distinct on/off buzzer patterns, exactly once for natural phase completion.
- Build and run the simulator only through `sim/run.ps1`.

## Review Focus

1. Duplicate or delayed ticks at zero must not double-count a session or play a second sound: Task 1 test.
2. Midnight, Monday rollover, reboot, and clock moving backward must not attribute minutes to the wrong week: Tasks 1 and 2 tests.
3. Invalid RTC time must not create invented dated history, though the break cycle and sound still advance: Task 1 test.
4. Full object snapshots near capacity must not truncate JSON or silently lose unrelated objects: Task 2 test.
5. Bursts of completion events or concurrent backlight I2C use must leave the buzzer off and the display controls responsive: Task 3 test/review.

---

### Task 1: Focus model and backend actions

**Files:**
- Create: `components/deck/src/deck_focus.c`, `components/deck/src/deck_focus.h`
- Modify: `components/deck/include/deck/deck.h`, `components/deck/src/deck.c`, `components/deck/CMakeLists.txt`, `sim/CMakeLists.txt`, `sim/run.ps1`
- Test: `sim/test_focus_backend.c`

**Interfaces:**
- Produce nested `deck_focus_attr_t` sections `settings`, `timer`, `history`. `history` has seven dated day totals/counts, three recent work completions, and a persistent `cycle_position` (0–3); `timer.phase` is `DECK_FOCUS_WORK`, `DECK_FOCUS_SHORT_BREAK`, or `DECK_FOCUS_LONG_BREAK`.
- Produce `deck_focus_complete_t deck_focus_tick(deck_focus_attr_t *focus, time_t now, bool valid_date)` returning `DECK_FOCUS_COMPLETE_NONE`, `_WORK`, `_SHORT_BREAK`, or `_LONG_BREAK`.
- Produce `void deck_focus_reset_runtime(deck_focus_attr_t *focus)` and `bool deck_focus_apply(deck_focus_attr_t *focus, deck_act_t act, const deck_act_arg_t *arg)`.
- Add typed preference actions `DECK_ACT_FOCUS_SET_DURATION`, `DECK_ACT_FOCUS_SET_DAILY_GOAL`, and `DECK_ACT_FOCUS_SET_AUTO_BREAK`. Existing Start/Pause/Reset actions operate on the current phase.

- [ ] **Step 1: Write failing model tests.** Assert default settings; work completion changes to a short break and records one dated session; fourth work completion changes to long break; auto-start off leaves break paused; either break completion prepares idle work; repeated ticks at zero do nothing; invalid date does not enter history; Monday clears last week; a backward clock does not rewrite another week.
- [ ] **Step 2: Run the failing tests through `sim/run.ps1 -Test`.** Add a `-Test` option to the existing script that configures/builds the simulator and runs test executables without opening the GUI. Expected: new tests fail before model implementation.
- [ ] **Step 3: Implement the exact Focus model interfaces.** Keep local calendar conversion in the model; validate presets and goal; use `cycle_position` independently of weekly history. Make action application synchronous under the existing Deck lock. Tick calls the model once per distinct second and handles its completion result outside the lock.
- [ ] **Step 4: Run `sim/run.ps1 -Test`.** Expected: model tests pass and existing simulator tests still pass.
- [ ] **Step 5: Review and commit Task 1.** Include the model, backend integration, simulator script, and tests.

### Task 2: Persistence and migration

**Files:**
- Modify: `components/deck/src/deck_storage_json.c`, `components/deck/src/deck_storage_json.h`, `components/deck/src/deck_sync.c`, `components/hw/include/hal/hal.h`, `components/hw/src/hal.c`, `components/board/src/board_storage.c`
- Test: `sim/test_pipeline.c`, `sim/test_focus_backend.c`

**Interfaces:**
- JSON Focus `attr` uses nested `settings`, `timer`, `history` keys. Restore ignores saved timer state and calls `deck_focus_reset_runtime`.
- `deck_sync` saves after Focus preference actions and natural work completion, never on one-second ticks. Non-JSON storage saves and restores the same logical Focus settings/history in a versioned payload.

- [ ] **Step 1: Write failing round-trip tests.** Save/reload settings and this week's dated sessions through JSON and non-JSON formats; assert running timer resets; parse a legacy flat `duration_s`/`remain_s` Focus object; prune previous-week data; reject invalid or truncated history; preserve other objects at maximum count.
- [ ] **Step 2: Run `sim/run.ps1 -Test`.** Expected: persistence tests fail before new schema/format support.
- [ ] **Step 3: Implement nested JSON, migration, and buffer sizing.** Bound serialization to seven days and three recents, check every `snprintf` result, and keep old-file defaults valid. Use versioned non-JSON Focus persistence while retaining the one-object API. Schedule a save after completed work or week pruning, outside the lock.
- [ ] **Step 4: Run `sim/run.ps1 -Test`.** Expected: new and existing pipeline tests pass.
- [ ] **Step 5: Review and commit Task 2.**

### Task 3: Asynchronous buzzer patterns

**Files:**
- Create: `components/board/src/board_buzzer.c`
- Modify: `components/board/include/board/board.h`, `components/board/CMakeLists.txt`, `components/hw/include/hal/hal.h`, `components/hw/src/hal.c`, `components/deck/src/deck.c`, `sim/board_host.c`, `sim/hw_host.c`
- Test: `sim/test_focus_backend.c`

**Interfaces:**
- Produce `typedef enum { HW_SOUND_WORK_END, HW_SOUND_SHORT_BREAK_END, HW_SOUND_LONG_BREAK_END } hw_sound_t` and `void hw_focus_completion_sound(hw_sound_t sound)` in `hal.h`. Produce matching `board_buzzer_pattern_t` values `BOARD_BUZZ_WORK_END`, `BOARD_BUZZ_SHORT_BREAK_END`, `BOARD_BUZZ_LONG_BREAK_END`, and `bool board_buzzer_queue(board_buzzer_pattern_t pattern)` in `board.h`. HAL maps the three values; Deck maps its completion enum to `hw_sound_t` after unlocking. Board enqueues a bounded pattern; its worker uses `bsp_io_expander_init()` handle and `BSP_BEE_EN`, then ensures the pin ends low. Simulator captures requests.

- [ ] **Step 1: Write failing event tests.** Work, short-break, and long-break natural endings request distinct patterns once; pause/reset/skip/reboot request none; a full sound queue does not block the tick caller.
- [ ] **Step 2: Run `sim/run.ps1 -Test`.** Expected: sound-event tests fail.
- [ ] **Step 3: Implement the nonblocking sound path.** Keep rhythms short, serialize expander access with the existing I2C usage, and never toggle other expander bits. The board worker owns pulse delays; HAL and simulator map the three completion kinds.
- [ ] **Step 4: Run `sim/run.ps1 -Test`, then inspect hardware build configuration if ESP-IDF is available.** Expected: all simulator tests pass; firmware compilation has no missing BSP/I2C dependency.
- [ ] **Step 5: Review and commit Task 3.**

### Task 4: Bind Focus screens to backend state

**Files:**
- Modify: `components/ui/src/scr_focus.c`
- Test: `sim/test_focus_layout.c`

**Interfaces:**
- Read one `deck_focus_attr_t` snapshot to paint Timer, Today, Weekly, full mode, and Focus settings. Settings buttons send the typed actions from Task 1. The UI no longer owns the hard-coded session totals, chart data, streak, best-session, or preference fields.

- [ ] **Step 1: Write failing UI tests.** Change Focus settings and reopen the screen; complete a test work session and check Today time/count, recent row, week chart/goal; switch tabs while timer runs; assert missing previous-week comparison and all-time personal-best placeholders.
- [ ] **Step 2: Run `sim/run.ps1 -Test`.** Expected: new UI assertions fail on the current mock data.
- [ ] **Step 3: Wire actions and repaint from Focus snapshots.** Keep the existing layouts, update each statistic/widget when Focus sequence changes, calculate goal arc/weekly bar from live values, and show truthful zero states. Refresh settings on entry.
- [ ] **Step 4: Run `sim/run.ps1 -Test`, then launch `sim/run.ps1` for visual inspection.** Expected: tests pass and Timer/Today/Weekly/settings remain scrollable and correctly positioned.
- [ ] **Step 5: Review and commit Task 4.**

### Task 5: End-to-end verification

**Files:**
- Modify only failing task files or the plan's test files as needed.

- [ ] **Step 1: Run `sim/run.ps1 -Test`.** Expected: all simulator tests pass in the same entry point the user runs.
- [ ] **Step 2: Run `sim/run.ps1` and inspect Focus, Today, Weekly, settings, full mode, and scroll/touch behavior.** Expected: real values and no clipped controls or hard-coded examples.
- [ ] **Step 3: Run an ESP-IDF firmware build if the local ESP-IDF environment is available.** Expected: build success; if unavailable, record the specific missing prerequisite without claiming firmware verification.
- [ ] **Step 4: Review diff, configuration, and storage migration; commit any final fixes.**
