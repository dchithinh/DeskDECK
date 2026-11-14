# Focus backend design

## Intent

Make the existing Focus, Today, Weekly, and Focus settings screens show real backend state. Current-week completed work sessions and Focus preferences survive reboot. An unfinished timer resets on reboot. Play distinct buzzer patterns when work and break countdowns end. Preserve the existing Deck rule that the backend owns object attributes and actions, while the UI reads snapshots and sends actions.

## Scope and behavior

- One `DECK_TYPE_FOCUS` object owns three clearly separated attribute sections: `settings`, `timer`, and `history`. These are logical sections of the same object and appear as corresponding nested sections in its saved representation.
- `settings`: selected work duration (15, 25, or 45 minutes), daily goal (30–480 minutes in steps of 30), and auto-start breaks (boolean). Defaults follow the current screen: 25 minutes, 150 minutes, enabled.
- `timer`: current phase (work, short break, long break), phase length, remaining seconds, and running state. Short break is 5 minutes; long break is 15 minutes. Selecting a new work duration resets the current timer to a fresh work phase, matching the current screen behavior.
- A work phase reaching zero is completed once. Record its configured duration and completion date/time, then prepare a 5-minute break, except after every fourth completed work phase, when the break is 15 minutes. When auto-start is enabled, start that break immediately; otherwise leave it ready for the Start button. After a break reaches zero, prepare the next work phase and wait for Start. Breaks do not add focused minutes or completed sessions.
- Each completed countdown emits exactly one local completion event: one sound pattern for work, another for short break, and a third for long break. Pausing, resetting, skipping, switching presets, or rebooting must not sound a completion. The board's buzzer is an on/off enable (`BSP_BEE_EN`) on its I2C expander, so distinguish endings by short, pleasant pulse rhythms rather than pitch. Keep I2C and pulse delays out of the timer callback and Deck object lock; a board/HAL worker plays queued patterns. The simulator records the requested pattern without hardware sound.
- Start/Pause/Again and the timer and full-screen read the same backend timer. Opening Today, Weekly, settings, or another screen does not destroy the running timer; the backend tick owns it.
- On reboot, restore `settings` and `history`, but initialize `timer` to an idle work phase at the saved work duration. Do not count interrupted work or breaks.
- `history` stores dated daily totals and session counts for **the current local Monday–Sunday calendar week only**, plus the most recent three completed work sessions from that week. At rollover, discard the previous week's local data; cloud export is future work, with no upload or deferred queue in this feature. Day and week rollover must derive from dates, including after reboot or skipped days; do not assume a fixed weekday. Daily average, best day, best session, and streak are computed only from retained current-week data. Weekly comparison with last week and all-time personal best are unavailable locally; hide or relabel those Figma placeholders rather than display invented values. The weekly goal remains the screen's fixed 600 minutes.
- Today and Weekly render empty/zero states when there are no sessions. The Focus settings screen reads the stored preference values. All hard-coded example statistics in the C screen are replaced by backend values.
- Date-bearing history is recorded only when the clock reports a usable date. If clock time is unavailable, the work completion still advances the break cycle and plays its sound, but is excluded from Today/Weekly history. Do not later assign it an invented date. This is a builder call to keep dated statistics truthful when the RTC has failed.

## Data and persistence

- Reuse the existing `deck_action`, object lock, sequence revision, `deck_sync` worker, and storage backend. Add typed Focus actions for setting the work duration, daily goal, and auto-start breaks. Existing timer actions may be adapted, with validation and no network publication for local Focus preferences/history.
- Persist Focus settings on change and history on completed work sessions. Do not write storage every second. The storage worker makes a locked snapshot copy, then performs I/O outside the lock. Retain the existing debounce, while ensuring a completed session is eventually written even if no further UI action occurs.
- In JSON mode, encode `settings`, `timer`, and `history` as separate named sections inside the Focus object's `attr`. `timer` may be serialized for structural clarity but is always reset on restore. Read old flat `duration_s` and `remain_s` Focus objects without losing unrelated objects; derive the work duration from the old length and initialize missing settings/history with defaults. Increase or bound the JSON snapshot capacity so the maximum object count plus bounded Focus history fits, and reject truncated serialization.
- The build also has a non-JSON storage option. It must retain Focus settings/history across reboot too, using a versioned persistent representation while keeping one logical Focus object. Avoid a format-specific feature gap.
- Bound retained daily history to the seven days of the current week and recent sessions to three from that week, to fit embedded RAM/NVS. Use existing RTC/local-time integration for calendar keys. Validate loaded lengths, counts, dates, and settings before applying them. At startup and on date change, discard records whose week key differs from the current week, and schedule a persistence update for that pruning. Preserve the four-work-session break-cycle position independently of the weekly history so the break rotation still works after reboot/week rollover.

## Approaches

1. **Chosen: extend the existing Focus object and snapshot.** Reuse the backend object ID, action flow, and storage worker. Nested sections make preferences, live timer, and history clear. This requires schema and storage migration and buffer sizing work.
2. **Separate Focus history store.** Keeps the timer object small but adds another storage format and restore path. Rejected because it fragments one screen's backend state and duplicates existing persistence machinery.

## Constraints and boundaries

- Use the project C backend and LVGL UI. The Figma React app is a visual/behavior reference; it is not the firmware backend.
- Avoid flash writes from the tick callback and avoid storage I/O under the object lock.
- Use the board's existing I2C expander buzzer output through a board/HAL abstraction. Do not use blocking pulse sequences on the UI or timer task, and do not alter unrelated expander pins or backlight settings.
- Keep UI statistics derived from backend state; do not maintain independent counters in `scr_focus.c`.
- Run the simulator only through `sim/run.ps1`, per the project's user instruction. Firmware and simulator verification should include timer completion, four-session break rotation, both auto-start values, date rollover and pruning, reboot restore/reset, JSON/non-JSON persistence, and one distinct sound request per naturally completed phase.

## Builder decisions

Choose compact in-memory date and session encodings, exact action names, reasonable clock-validity checks, and the UI's empty-state wording. Maintain the existing screen layout while wiring the values and controls.
