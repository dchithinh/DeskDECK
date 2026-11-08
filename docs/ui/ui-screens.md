# Screens and how to extend them

Figma `figma/src/App.tsx` is the visual source. Firmware screens live under `components/ui/src/scr_*.c`.

## Content vs chrome

```
lv_screen_active
  status bar (40 px)     chrome — clock, Wi-Fi, battery
  content pane (440 px)  FSM leaf widgets only
```

`ui_sm` deletes children of the content pane on every **external** transition, then calls `enter_*`. Do not store LVGL pointers across `exit_*`.

## Files to touch for a new screen

Example: add **WIFI** opened from SETTINGS.

1. **Chart first** — add leaf `WIFI` and arrows in [ui-fsm.puml](ui-fsm.puml) plus the transition table in [ui.md](ui.md).
2. `sm_state_t` / `sm_event_t` in `components/ui/src/ui_sm.h` — `STATE_WIFI`, `EVENT_OPEN_WIFI`.
3. One row in `s_trans[]` (`SETTINGS --> WIFI`) and `WIFI --> HOME` (or back to SETTINGS).
4. `scr_wifi.c`: keep `enter` / `poll` / `exit` **static**. Export only `scr_wifi_reg()` which calls `ui_scr_reg(&ops)`.
5. One `scr_wifi_reg()` call in `ui_scr_reg_all()` (`ui_scr_table.c`). `ui_scr.h` stays free of per-screen names.
6. `components/ui/CMakeLists.txt` `SRCS`.
7. Optional: a HOME tile or a settings row that `ui_sm_post(EVENT_OPEN_WIFI)`.

The FSM never includes `enter_wifi`. It looks up the registered ops by `sm_state_t`. Do **not** call `enter_*` from another file.

## HOME tiles

Launcher icons are a **table** in `scr_home.c` (`ui_tile_desc_t`):

| Field | Use |
|---|---|
| `title` | Caption under the rounded square |
| `symbol` | LVGL `LV_SYMBOL_*` |
| `tint` | Icon colour |
| `event` | `EVENT_OPEN_*` or `EVENT_NONE` |
| `cmd` | Deck command when `event` is `EVENT_NONE` (toggle, scene) |
| `badge` / `dot` | Optional live bits from the snapshot |

Adding a shortcut that already has a screen: one table row. Adding behaviour without a screen: `cmd` only (Evening, Desk light).

HOME is two snapped pages (4×2). Page-local state is **not** an FSM state.

## FOCUS local controls

Start / pause / preset / skip stay in FOCUS. They call `deck_focus_*` and `poll_focus` refreshes the arc. They are not `OPEN_*` events.

## Naming

States and events are `ALL_CAPS` in the chart and `STATE_*` / `EVENT_*` in C. Entry/do/exit map to `enter_*` / `poll_*` / `exit_*`.
