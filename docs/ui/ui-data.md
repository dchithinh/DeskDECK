# Deck: UI ↔ backend

The UI never owns lights, climate, timer, or player. It reads a **snapshot** and sends **commands**. That is the same split you want with MQTT / Home Assistant later: replace the body of `deck_*` without rewriting screens.

```
  touch / timer
       │
       ▼
   screen (FSM leaf) ──cmd──► deck ──► HAL / future net
       ▲                      │
       └── snapshot (seq) ────┘
```

## Snapshot

`deck_get(deck_snapshot_t *out)` copies a POD struct. UI may call it from `poll_*` on the LVGL task.

| Field | UI use | Today | Later |
|---|---|---|---|
| `seq` | Skip paint if unchanged | Increment on any mutate | Same |
| `hour`, `minute` | Status bar | ESP `time()` / RTC | SNTP |
| `greeting` | HOME eyebrow | From local hour | Same |
| `weather_c` | HOME chip | Dummy / `hw_climate_read` | Weather API / MQTT |
| `wifi_on`, `wifi_ssid` | Status + Settings | Stub connected | `net` STA |
| `battery_pct` | Status | Stub 75 | `hw_power_read` |
| `lights`, `fan` | HOME dots, ROOM cards | RAM | GPIO / MQTT |
| `temp_c`, `target_c` | ROOM | RAM + climate | Sensor + HVAC |
| `brightness` | Settings slider, evening scene | `hw_backlight_set` | NVS |
| `playing`, `track`, `artist`, `pos_s`, `len_s` | MUSIC | Fake progress | Bluetooth / HTTP radio |
| `focus_remain_s`, `focus_len_s`, `focus_run` | FOCUS arc | Software timer in deck | Same (survives if you stop pausing on exit) |
| `device_count` | HOME badge | Constant 3 | Device list length |

`seq` is the only dirty signal. Screens do not subscribe to MQTT.

## Commands

| Command | HOME / screen | Effect now |
|---|---|---|
| `deck_toggle_lights` | Desk light tile, ROOM card | Flip `lights` |
| `deck_toggle_fan` | Air flow tile, ROOM card | Flip `fan` |
| `deck_set_target_c` | ROOM ± | Clamp 16–30 |
| `deck_set_brightness` | Settings, Evening | 20–100, push HAL |
| `deck_apply_evening` | Evening tile | Lights on, brightness 35 |
| `deck_toggle_play` | MUSIC | Flip `playing` |
| `deck_skip_track` | MUSIC ± | Stub |
| `deck_focus_set_min` | FOCUS presets | 15 / 25 / 45, stop |
| `deck_focus_toggle_run` | Start / Pause | Arm software timer |
| `deck_focus_reset` | Reset | Remain = length, stop |
| `deck_focus_skip_s` | Skip | Subtract seconds |

Commands are synchronous and cheap. Network I/O belongs **inside deck** (or a `net` component called by deck), not in the click callback. A click may set a “pending” flag; `deck_poll` completes the I/O.

## Threading

| Caller | Allowed |
|---|---|
| `app_main` | `deck_init` before `ui_init` |
| LVGL task | `deck_get`, all `deck_*` commands, `deck_poll` |
| Wi-Fi / MQTT task | Copy into deck under a short critical section (add a mutex when net exists) |

Until net exists there is no mutex: only the LVGL task mutates after init.

## Real-world mapping

When you add MQTT:

1. Keep `deck_snapshot_t` stable so screens do not change.
2. `deck_toggle_lights` publishes `cmnd/...` and may optimistic-update the snapshot.
3. Incoming `stat/...` in the MQTT task writes the snapshot and bumps `seq`.
4. `poll_*` already picks up `seq`.

NVS belongs in deck (or a `settings` component used by deck), not in `scr_settings.c`. The slider writes `deck_set_brightness`; persistence is deck’s job.

## FOCUS on navigate away

Figma stops the timer when leaving Focus (`open()` sets `running` false). `exit_focus` calls `deck_focus_pause`. To keep a session running in the background, delete that call; HOME can then show remaining time from the same snapshot.
