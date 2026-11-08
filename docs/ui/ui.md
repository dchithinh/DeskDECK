# DeskDECK UI

LVGL 9 on the Waveshare ESP32-S3-Touch-LCD-4 **480×480** panel. Screens follow the Figma Make app in `figma/` (launcher + Focus / Room / Sounds / Settings / Add).

Display bring-up is **Board**. All `lv_*` from a non-LVGL task must take `board_display_lock`. The UI timer already runs on the LVGL task.

## Layers

| Layer | Owns | Must not own |
|---|---|---|
| **Board / HAL** | LCD, touch, backlight, RTC | Screens, room model |
| **Deck** | Snapshot + commands (lights, climate, timer, player, brightness) | Widgets |
| **UI FSM** | Which screen is active; entry / do / exit | GPIO, NVS, MQTT |
| **Screen** | LVGL tree + `scr_*_reg()` | Navigation table; other screens' widgets |

Boot: `board_init` → `board_display_start` → `hw_init` → `deck_init` → `ui_init`.

## FSM (flat)

Navigation is a **UML 2.5 flat FSM**: one region, sibling leaves, no outer box.

Spec: [ui-fsm.puml](ui-fsm.puml). How to add a screen: [ui-screens.md](ui-screens.md). Deck contract: [ui-data.md](ui-data.md).

| From | EVENT [GUARD] / action | To |
|---|---|---|
| `[*]` | `BOOT [DISPLAY_READY] / boot_ui` | HOME |
| HOME | `OPEN_FOCUS [ ] / nop` | FOCUS |
| HOME | `OPEN_ROOM [ ] / nop` | ROOM |
| HOME | `OPEN_MUSIC [ ] / nop` | MUSIC |
| HOME | `OPEN_SETTINGS [ ] / nop` | SETTINGS |
| HOME | `OPEN_ADD [ ] / nop` | ADD |
| FOCUS | `OPEN_HOME [ ] / nop` | HOME |
| ROOM | `OPEN_HOME [ ] / nop` | HOME |
| MUSIC | `OPEN_HOME [ ] / nop` | HOME |
| SETTINGS | `OPEN_HOME [ ] / nop` | HOME |
| ADD | `OPEN_HOME [ ] / nop` | HOME |

**Internal (not in the arrow table):** `TICK` and `DATA_CHANGED` run the active leaf `do / poll_*` without exit/entry. Rebuilding widgets on every tick would flicker and drop scroll position.

Each leaf:

| Hook | When | Typical work |
|---|---|---|
| `entry / enter_*` | After leaving the previous screen | Create widgets on the content pane, bind labels |
| `do / poll_*` | LVGL timer (~200 ms) | Copy `deck_get()` into labels if `seq` changed |
| `exit / exit_*` | Before the next screen is entered | Drop widget pointers (objects are deleted with the pane) |

Status bar is **chrome**: created once in `boot_ui`, not destroyed on screen change.

## Palette (Figma)

| Token | Hex |
|---|---|
| Background | `#1C1E1A` |
| Ink | `#F5F6F2` |
| Muted | `#8E9289` |
| Card | `#252722` |
| Lime | `#D6F66F` |
| Lime ink | `#20231B` |

Type on device is Montserrat (LVGL built-in). Figma uses Space Grotesk / DM Sans; sizes map to 14 / 16 / 20 / 28 / 48.
