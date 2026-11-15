# Wi-Fi indicator and display sleep

## Intent

Show Wi-Fi in the header only while the device is connected, and make the existing Sleep display setting turn off the backlight after a period without touch. A touch wakes the screen. An active Pomodoro keeps the screen awake. The sleep rule applies to every current and future screen.

## Goals and constraints

- Show the header Wi-Fi icon in the theme's lime green `COL_LIME` color (`#D6F66F`) only when `settings.wifi.state == DECK_WIFI_STATE_CONNECTED`; hide it in every other state, including connecting and failed. Update it as connection state changes.
- Use the persisted `settings.sleep.min` timeout: 2, 5, 10, 30 minutes, or 0 for Never. Count inactivity from the most recent touch and initialize the clock at boot.
- While `focus.timer.run` is true, keep the display awake in work, short break, and long break, regardless of the current screen. When it stops, begin a fresh idle interval. If a running timer starts while the display is asleep, wake it.
- At timeout, set the backlight to 0. Keep LVGL, touch polling, Pomodoro timing, Wi-Fi, and buzzer active. Restore the saved `settings.display.backlight_pct` on wake; do not persist zero as the user's brightness choice.
- The first touch on a sleeping screen wakes it and does not activate a control. The next touch works normally. Keep the screen visually dark in the simulator even though its backlight stub has no physical effect.
- Put the inactivity decision and exemption check in one device-wide controller. Future features can add wake-lock reasons without duplicating sleep logic per screen.
- Follow repository UI workflow: update shared Figma Make and `figma/`, show the design and get explicit approval before editing firmware UI source. Build/run the simulator only through `sim/run.ps1`.

## Non-goals and anti-goals

- No ESP32 light sleep, CPU shutdown, LCD panel power-down, or GT911 interrupt wake in this version. Backlight power savings are the immediate goal; overall power reduction is not quantified.
- No changes to the existing focus full-screen idle overlay, focus timer rules, timeout choices, or persistence schema.
- No accidental tap-through when waking, lost Pomodoro time, or brightness preference overwritten with zero.

## Approaches

1. **Backlight off, normal runtime (chosen).** Use the existing BSP brightness path and a global LVGL wake surface. The timer and network continue normally and the implementation works with the simulator. The RGB panel and MCU remain active, so savings are limited mainly to the backlight.
2. **ESP32 light sleep.** Potentially saves more power, but GT911 wake, RGB display restoration, and runtime continuity require board-specific work and more testing. Defer this until power measurements justify it.

## Design

`ui_chrome_paint` already receives the settings object and its sequence. It will set the Wi-Fi icon hidden unless `wifi.state` is connected, and color it `COL_LIME` when shown. The Wi-Fi state is updated by `deck_tick`, so the header follows disconnects and reconnects without a new poller.

A small device-wide display sleep controller will run from the existing UI tick. It reads the persisted settings and the focus object, uses LVGL elapsed ticks for inactivity, and remembers whether it is awake or asleep. It observes touch activity independently of whichever screen is open. An active focus timer acts as a wake lock, not as a page-specific exception. The controller exposes a simple way to add other wake-lock reasons later.

When idle time reaches the selected timeout, the controller shows an opaque black, full-screen, top-level wake surface and calls `hw_backlight_set(0)`. The wake surface receives the first press, restores the configured brightness, and continues to intercept input until that touch is released; then it is hidden and the idle clock restarts. This also makes sleep visible in the simulator, where `board_backlight_set` is a no-op. The screen underneath remains mounted, so waking restores the same page and scroll position.

Changing the timeout to Never or starting a Pomodoro wakes the display if needed and resets the idle clock. The controller must use the saved settings brightness rather than `hw_backlight_get()` for restoration because that getter reports the temporary zero while asleep. It should avoid repeated I2C brightness writes when state has not changed.

## Verification

- Unit or simulator tests exercise the controller's transitions with a controllable clock: initial interval, timeout, Never, wake touch consumed through release, changed timeout, Pomodoro running across every phase, pause/finish, and saved brightness restoration.
- Simulator UI checks show the Wi-Fi icon for connected state and no icon for disconnecting/disconnected/failed state; verify the header's battery layout when the icon is hidden.
- Run simulator verification only through `sim/run.ps1 -Test`. Hardware verification checks actual backlight off/on and GT911 wake on the board, since the simulator cannot prove physical power behavior.

## Builder decisions left open

- Exact names and file boundaries for the controller and its wake-lock API.
- Whether a focus completion sound wakes the screen; the requested rule only guarantees wake while the Pomodoro is running.
