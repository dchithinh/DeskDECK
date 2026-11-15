# Wi-Fi indicator, display sleep, and clock sync

## Intent

Show Wi-Fi in the header only while the device is connected, make the existing Sleep display setting turn off the backlight after a period without touch, and correct the device's date and time from the network. A touch wakes the screen. An active Pomodoro keeps the screen awake. The sleep rule applies to every current and future screen.

## Goals and constraints

- Show the header Wi-Fi icon in the theme's lime green `COL_LIME` color (`#D6F66F`) only when `settings.wifi.state == DECK_WIFI_STATE_CONNECTED`; hide it in every other state, including connecting and failed. Update it as connection state changes.
- Use the persisted `settings.sleep.min` timeout: 2, 5, 10, 30 minutes, or 0 for Never. Count inactivity from the most recent touch and initialize the clock at boot.
- While `focus.timer.run` is true, keep the display awake in work, short break, and long break, regardless of the current screen. When it stops, begin a fresh idle interval. If a running timer starts while the display is asleep, wake it.
- At timeout, set the backlight to 0. Keep LVGL, touch polling, Pomodoro timing, Wi-Fi, and buzzer active. Restore the saved `settings.display.backlight_pct` on wake; do not persist zero as the user's brightness choice.
- The first touch on a sleeping screen wakes it and does not activate a control. The next touch works normally. Keep the screen visually dark in the simulator even though its backlight stub has no physical effect.
- Put the inactivity decision and exemption check in one device-wide controller. Future features can add wake-lock reasons without duplicating sleep logic per screen.
- On boot, seed system time from the PCF85063 RTC as today. After Wi-Fi gets an IP address, synchronize full UTC date and time using ESP-IDF's SNTP service. Retry after reconnection and resynchronize hourly while online. After a successful sync, write the corrected UTC time to the RTC for offline use after reboot. Keep the existing Asia/Bangkok local-time conversion for display and Pomodoro history.
- Keep Pomodoro countdown duration based on elapsed monotonic time, so an SNTP correction cannot shorten, lengthen, or skip a work or break session. Use corrected wall-clock date/time only for the header clock and history dates/timestamps. Guard destructive week rollover until a trustworthy date is available; a clock correction must not silently erase the current week's history.
- Follow repository UI workflow: update shared Figma Make and `figma/`, show the design and get explicit approval before editing firmware UI source. Build/run the simulator only through `sim/run.ps1`.

## Non-goals and anti-goals

- No ESP32 light sleep, CPU shutdown, LCD panel power-down, or GT911 interrupt wake in this version. Backlight power savings are the immediate goal; overall power reduction is not quantified.
- No new time server setting, timezone setting, or dedicated application task solely for time sync.
- No changes to the existing focus full-screen idle overlay, focus phase sequencing, timeout choices, or persistence schema. The countdown's time source may change, but its visible behavior stays the same.
- No accidental tap-through when waking, lost Pomodoro time, or brightness preference overwritten with zero.

## Approaches

1. **Backlight off, normal runtime (chosen).** Use the existing BSP brightness path and a global LVGL wake surface. The timer and network continue normally and the implementation works with the simulator. The RGB panel and MCU remain active, so savings are limited mainly to the backlight.
2. **ESP32 light sleep.** Potentially saves more power, but GT911 wake, RGB display restoration, and runtime continuity require board-specific work and more testing. Defer this until power measurements justify it.

For time sync, use the existing RTC as offline holdover plus ESP-IDF's SNTP service as the online correction source. The alternative of leaving the RTC alone would allow drift to accumulate. A custom polling FreeRTOS task adds scheduling and retry code that the SNTP service already provides. The existing project config specifies a one-hour SNTP update interval.

## Design

`ui_chrome_paint` already receives the settings object and its sequence. It will set the Wi-Fi icon hidden unless `wifi.state` is connected, and color it `COL_LIME` when shown. The Wi-Fi state is updated by `deck_tick`, so the header follows disconnects and reconnects without a new poller.

A small device-wide display sleep controller will run from the existing UI tick. It reads the persisted settings and the focus object, uses LVGL elapsed ticks for inactivity, and remembers whether it is awake or asleep. It observes touch activity independently of whichever screen is open. An active focus timer acts as a wake lock, not as a page-specific exception. The controller exposes a simple way to add other wake-lock reasons later.

When idle time reaches the selected timeout, the controller shows an opaque black, full-screen, top-level wake surface and calls `hw_backlight_set(0)`. The wake surface receives the first press, restores the configured brightness, and continues to intercept input until that touch is released; then it is hidden and the idle clock restarts. This also makes sleep visible in the simulator, where `board_backlight_set` is a no-op. The screen underneath remains mounted, so waking restores the same page and scroll position.

Changing the timeout to Never or starting a Pomodoro wakes the display if needed and resets the idle clock. The controller must use the saved settings brightness rather than `hw_backlight_get()` for restoration because that getter reports the temporary zero while asleep. It should avoid repeated I2C brightness writes when state has not changed.

The board Wi-Fi driver already reports `IP_EVENT_STA_GOT_IP`, and `hw_init` seeds system time from the PCF85063. Initialize SNTP once and let it run asynchronously after connectivity. Successful synchronization updates system time through ESP-IDF, then writes the RTC outside timing-sensitive Wi-Fi callbacks. A failed lookup leaves the RTC-seeded clock running and retries through the service. The header and focus history read local date/time from the corrected system clock; the RTC remains in UTC.

The active Pomodoro countdown must not use wall-clock equality as its second gate: the current `deck_tick` compares `time_t` with `s_last_tick`, which can miss or duplicate a second when SNTP steps the clock. Use a monotonic elapsed-time source for countdown ticks and preserve the existing remaining-seconds, phase, and buzzer behavior. Defer destructive weekly-history rollover while date validity is uncertain, then reconcile it after trusted RTC or SNTP time is available, without discarding the current week on an unverified jump.

## Verification

- Unit or simulator tests exercise the controller's transitions with a controllable clock: initial interval, timeout, Never, wake touch consumed through release, changed timeout, Pomodoro running across every phase, pause/finish, and saved brightness restoration.
- Clock tests exercise boot from RTC, SNTP success/failure and reconnect, hourly resync policy, RTC update, date/week labeling, and an NTP step forward/backward during a running Pomodoro without changing countdown length.
- Simulator UI checks show the Wi-Fi icon for connected state and no icon for disconnecting/disconnected/failed state; verify the header's battery layout when the icon is hidden.
- Run simulator verification only through `sim/run.ps1 -Test`. Hardware verification checks actual backlight off/on and GT911 wake on the board, since the simulator cannot prove physical power behavior.

## Builder decisions left open

- Exact names and file boundaries for the controller and its wake-lock API.
- Whether a focus completion sound wakes the screen; the requested rule only guarantees wake while the Pomodoro is running.
- Exact RTC trust and history rollover guard representation, provided a clock correction cannot erase the current week's data.
