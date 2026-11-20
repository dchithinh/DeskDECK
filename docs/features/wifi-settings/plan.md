# Plan — Wi-Fi settings

## Feature ID

WIFI-001

## Slug

`wifi-settings`

## Implementation status

In progress

**Acceptance:** Plan accepted 2026-11-20 (Gate B). Inline execution.

## Testing strategy

Host simulator tests prove the 4-slot store, JSON round-trip, Forget, boot
candidate order, and (after Figma approval) Settings list/sheet/dialog
behavior. Run them only through `./sim/run.ps1 -Test`. Firmware UI source
changes only after the Figma Wi-Fi screen is approved. ESP-IDF STA join,
scan authmode, and boot-with-no-in-range-AP cannot be proven on the host;
those need a device flash after T-05.

## Current slice

**Goal:** Phone-like Wi-Fi settings: one scan list, tap to join, password only
when unknown, Forget, four saved logins, boot reconnect from those logins.

**Architecture:** A 4-slot SSID+password store in `deskdeck.json` is the
source of truth. ESP-IDF STA remains one radio association. Reconnect runs
after JSON load. Settings UI matches Figma: list, password sheet, themed
long-press setup popup (Forget immediately).

**Tech stack:** ESP-IDF C, LVGL, existing deck/settings/JSON storage, host
simulator CMake tests, `figma/` React preview.

**Spec:** `docs/features/wifi-settings/spec.md`

**Design:** `docs/features/wifi-settings/design.md`

### Global constraints

- Shared Figma tokens and helpers (`COL_CARD`, `COL_LINE`, `COL_LIME`,
  shared keyboard, fields, and dialogs).
- Firmware UI source changes only after the Figma Wi-Fi screen is updated
  and explicitly approved.
- Simulator tests use `./sim/run.ps1 -Test`.
- At most 4 saved logins; a new successful connect overwrites the oldest.
- One STA association at a time.
- Credentials on-device only; not published to the MQTT hub.

### Review focus

- Auth/join failure must not delete a saved slot.
- Hub outbox and settings object JSON must not contain Wi-Fi passwords
  (passwords only in the local `settings.wifi_saved` JSON section).
- Boot must issue at most one `hw_wifi_connect` at a time and must not
  auto-join from IDF NVS before JSON load.
- A 5th successful **new** SSID drops index 0 (oldest-out), not LRU.
- Forget of the associated SSID must disconnect and must not be a boot
  candidate.

## Current work

| ID | Objective | Files | Tests | Status | Depends on |
|---|---|---|---|---|---|
| WIFI-T-01 | 4-slot login store, persist, rotate, Forget, hub-safe JSON | deck headers/source/storage; simulator | `test_wifi_backend` | Completed | none |
| WIFI-T-02 | Post-JSON boot reconnect; RAM Wi-Fi storage; scan `open` flag | board Wi-Fi, HAL, deck tick/init, host scan | `test_wifi_backend` | Completed | WIFI-T-01 |
| WIFI-T-03 | Figma scan list, password sheet, Forget dialog | `figma/` | visual review | Completed | none |
| WIFI-T-04 | Settings Wi-Fi UI from approved Figma | `scr_settings.c`, theme if needed | `test_wifi_ui` | In Progress | WIFI-T-01, WIFI-T-03 |
| WIFI-T-05 | Wire `run.ps1 -Test`; IDF build; hardware check | `sim/CMakeLists.txt`, `sim/run.ps1` | `./sim/run.ps1 -Test`; IDF build | Approved | WIFI-T-02, WIFI-T-04 |

### WIFI-T-01: Login store and persistence

**Status:** Completed

**Depends on:** none

**Files:**

- Create: `sim/test_wifi_backend.c`
- Modify: `components/deck/include/deck/deck.h`
- Modify: `components/deck/src/deck.c` (`act_ok`, `act_settings`, `act_settings_connect`, `tick_settings_wifi`, persist path)
- Modify: `components/deck/src/deck_sync.c` (`pack_persisted_cfg`, `apply_restored_settings`, `deck_sync_is_persisted_act`)
- Modify: `components/deck/src/deck_storage_json.c` (settings section ser/parse)
- Modify: `components/hw/include/hal/hal.h` (`hw_persisted_settings_t`)
- Modify: `components/hw/src/hal_storage_json.c` (keep in sync with persisted fields used on host)
- Modify: `sim/CMakeLists.txt` (`test_wifi_backend` target)

**Interfaces:**

- Consumes: existing `hw_wifi_connect`, `deck_action`, JSON settings section
- Produces:
  - `#define DECK_WIFI_SAVED_MAX 4`
  - `#define DECK_WIFI_PASS_LEN 64`
  - `typedef struct { char ssid[DECK_SSID_LEN]; char pass[DECK_WIFI_PASS_LEN]; } deck_wifi_login_t;`
  - On `deck_settings_wifi_t`: `uint8_t saved_count; deck_wifi_login_t saved[DECK_WIFI_SAVED_MAX]; char last_ssid[DECK_SSID_LEN]; char pending_pass[DECK_WIFI_PASS_LEN];`
  - `DECK_ACT_FORGET_WIFI`
  - `bool deck_wifi_login_known(const char *ssid);` — true iff a used slot matches SSID
  - Persist `wifi_saved` (array of `{ssid,pass}`) and `wifi_last_ssid` in the JSON `settings` object. Keep `wifi_ssid` as current/last display SSID. Do not put passwords on settings object `attr` (that path stays without secrets).
  - On `DECK_ACT_CONNECT_WIFI`: copy `arg->s` (or `""`) into `pending_pass`; if `arg->s` is NULL or empty and `deck_wifi_login_known(w->ssid)`, use that slot’s password for `hw_wifi_connect`.
  - On tick transition to `DECK_WIFI_STATE_CONNECTED`: if SSID not in store and `saved_count == 4`, drop `saved[0]` and shift left; append `{ssid, pending_pass}`; if SSID already stored, update password from `pending_pass` when non-empty; set `last_ssid`; request persist. Do **not** drop a slot on AUTH_FAIL/FAIL.
  - `DECK_ACT_FORGET_WIFI` with SSID in `arg->s` (or current `w->ssid` if empty): remove that slot, compact, persist; if it was associated, `hw_wifi_disconnect` (add HAL wrapper if missing) and set disconnected.
  - Remove `DECK_ACT_CONNECT_WIFI` from `deck_sync_is_persisted_act`; persist on successful remember and on Forget instead.
  - Legacy load: if `wifi_saved` absent and `wifi_ssid` non-empty, import at most one slot using `wifi_pass` (may be empty).
  - Settings actions still skip `hub_enqueue_action` (already true).

- [ ] **Step 1: Write the failing test**
      File `sim/test_wifi_backend.c`. After `hw_init` + `deck_init`:
      1. `deck_wifi_login_known("Home")` is false.
      2. Drive four successful remembers (call the remember path the production code will use — either a test-visible `deck_wifi_remember_for_test` **or** simulate CONNECT + force `hw` connected). Assert `saved_count == 4`, order A,B,C,D, `last_ssid` is D.
      3. Fifth **new** success E: slots are B,C,D,E (A gone).
      4. Success again on C with a new password: still 4 slots, C’s password updated, `last_ssid` is C, no extra slot.
      5. JSON round-trip via `deck_storage_to_json` / `from_json`: passwords present in `"wifi_saved"`; settings object `attr` JSON (if present) contains no `"pass"`.
      6. Legacy JSON with only `"wifi_ssid":"Old"` and `"wifi_pass":"secret"` loads as one slot.
      7. `DECK_ACT_FORGET_WIFI` on B: `deck_wifi_login_known("B")` false; B not in JSON.
      8. Failed connect (host `board_wifi_connect` returns false or status AUTH_FAIL): slot count unchanged.
      9. `DECK_ACT_CONNECT_WIFI` with empty password on a known SSID still calls through with the stored password (assert by remembering a distinctive pass and checking the slot is unchanged after a host connect that accepts any pass).
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test` once the target is listed, or build `test_wifi_backend` first. Expected: FAIL (symbols / empty store).
- [ ] **Step 3: Implement store, acts, pack/parse as in Interfaces**
- [ ] **Step 4: Run it (expect PASS)** — Run: `test_wifi_backend` via `./sim/run.ps1 -Test` after T-05 wires it, or cmake target until then. Expected: `Wi-Fi backend tests passed`

### WIFI-T-02: Boot reconnect and scan metadata

**Status:** Completed

**Depends on:** WIFI-T-01

**Files:**

- Modify: `components/board/src/board_wifi.c` (`board_wifi_init`, scan result copy, storage mode)
- Modify: `components/board/include/board/board.h` (`board_wifi_ap_t.open`, `board_wifi_disconnect` if added)
- Modify: `components/hw/include/hal/hal.h` (`hw_wifi_ap_t.open`, `hw_wifi_disconnect`)
- Modify: `components/hw/src/hal.c`, `sim/hw_host.c`, `sim/board_host.c`
- Modify: `components/deck/include/deck/deck.h` (`deck_wifi_ap_t.open`)
- Modify: `components/deck/src/deck.c` (`scan_wifi_aps`, `init_settings_from_storage`, boot helper)
- Modify: `sim/test_wifi_backend.c`

**Interfaces:**

- Consumes: WIFI-T-01 store + `last_ssid`
- Produces:
  - `board_wifi_init` uses `WIFI_STORAGE_RAM` (or equivalent so IDF flash is not the 4-network list) and **does not** call `esp_wifi_connect()` from saved NVS config.
  - `bool open` on board/hw/deck AP structs; scan sets `open` when authmode is open.
  - Host scan fixtures: keep `"Desk Network"` and `"Home 5G"` secured (`open == false`); add `"Cafe Open"` with `open == true`.
  - `void deck_wifi_boot_reconnect(void);` after `deck_sync_load_initial` applies settings: `hw_wifi_scan`; if `last_ssid` is a stored login and appears in the scan, `hw_wifi_connect(last_ssid, that pass)` once; else first remaining saved SSID that appears in the scan; if none, stay disconnected. Never start a second connect while one is in progress.
  - If the first scan is empty (device async), set a one-shot pending flag; the next non-empty scan (user Scan or later tick copy of scan cache) runs the same candidate pick once.

- [ ] **Step 1: Write the failing test**
      In `test_wifi_backend`:
      1. Persist slots last=`Home 5G` plus `Desk Network`; wipe RAM; `hw_init` + `deck_init`; assert connect candidate is `Home 5G` (host `board_wifi_status` connecting/connected to that SSID — expose last connect SSID on host if needed as `board_wifi_last_ssid_for_test`).
      2. Persist last=`MissingNet` (not in scan) plus saved `Desk Network`; boot connects `Desk Network`.
      3. Persist only `GhostNet` (not in scan); boot stays disconnected; `board_wifi_connect` not called (or last connect SSID empty).
      4. Scan results: `Cafe Open` has `open == true`; `Desk Network` has `open == false`.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `test_wifi_backend`. Expected: FAIL (still NVS reconnect / no `open`).
- [ ] **Step 3: Implement init, scan flag, `deck_wifi_boot_reconnect`**
- [ ] **Step 4: Run it (expect PASS)** — Expected: those cases pass; existing tests still pass.

### WIFI-T-03: Figma Wi-Fi screen

**Status:** Completed

**Depends on:** none

**Files:**

- Modify: `figma/src/App.tsx` (`wifi-settings` screen)
- Modify: `figma/src/index.css` (list row, sheet, Forget dialog — reuse `COL_CARD` / lime / outline language already in the file)

**Interfaces:**

- Consumes: existing title bar, `wifi-current` card, shared keyboard, button classes
- Produces: one in-range list (SSID, signal, lock vs saved), tap; password sheet only for unknown secured SSIDs; Forget confirm (card + Cancel outline + Forget primary); no Saved section; no stock `<select>` as the network picker.

- [ ] **Step 1: Design the screen in `figma/`** using the same tokens as neighbouring Settings screens.
- [ ] **Step 2: Show the preview to the user** — Run: `npm run dev` in `figma/`. Expected: user can review list, sheet, Forget.
- [ ] **Step 3: Wait for explicit visual approval.** Do not start WIFI-T-04 until that yes.
- [ ] **Step 4:** No firmware in this task.

### WIFI-T-04: Firmware Settings UI

**Status:** In Progress

**Depends on:** WIFI-T-01, WIFI-T-03 (Figma approved)

**Files:**

- Modify: `components/ui/src/scr_settings.c`
- Modify: `components/ui/src/ui_theme.{h,c}` only if a new shared helper is required (prefer reuse: `ui_style_card`, `ui_style_textarea`, `ui_style_keyboard`, `ui_style_primary_button`, `ui_style_outline_button`; Forget dialog follows `scr_home.c` camera confirm scrim+card, not `lv_msgbox`)
- Create: `sim/test_wifi_ui.c`
- Modify: `sim/CMakeLists.txt`

**Interfaces:**

- Consumes: `DECK_ACT_SCAN_WIFI`, `DECK_ACT_SELECT_WIFI`, `DECK_ACT_CONNECT_WIFI`, `DECK_ACT_FORGET_WIFI`, `deck_wifi_login_known`, `aps[].open`
- Produces:
  - Scan control + one list of `wifi.aps[]` (not a dropdown).
  - Tap known SSID → `DECK_ACT_SELECT_WIFI` then `DECK_ACT_CONNECT_WIFI` with empty password.
  - Tap unknown open AP → connect with empty password, no sheet.
  - Tap unknown secured AP → password sheet (shared textarea + keyboard) then Connect.
  - Forget: themed confirm; on confirm `DECK_ACT_FORGET_WIFI`.
  - Auth fail / fail visible on the current-network card; navigation still works.

- [ ] **Step 1: Write the failing test**
      `sim/test_wifi_ui.c` (same LVGL pump pattern as `test_camera_ui.c`):
      1. Open Wi-Fi settings; Scan; find labels `Desk Network` and `Cafe Open`.
      2. With no logins, tap `Desk Network` → password placeholder / sheet visible.
      3. Seed a login for `Desk Network`; tap it → no password sheet; state connecting/connected.
      4. Tap `Cafe Open` → no password sheet.
      5. Forget confirm appears; confirm removes login so a later tap on `Desk Network` shows the sheet again.
- [ ] **Step 2: Run it (expect FAIL)** — Expected: FAIL (dropdown UI still present).
- [ ] **Step 3: Replace dropdown/password-always layout with the approved Figma structure**
- [ ] **Step 4: Run it (expect PASS)** — Expected: those UI cases pass.

### WIFI-T-05: Test harness, firmware build, hardware

**Status:** Proposed

**Depends on:** WIFI-T-02, WIFI-T-04

**Files:**

- Modify: `sim/CMakeLists.txt` (if T-01/T-04 did not already add targets)
- Modify: `sim/run.ps1` (add `test_wifi_backend` and `test_wifi_ui` to the `-Test` lists)

- [ ] **Step 1:** Ensure `./sim/run.ps1 -Test` builds and runs `test_wifi_backend` and `test_wifi_ui` plus existing tests.
- [ ] **Step 2: Run it (expect PASS)** — Run: `./sim/run.ps1 -Test`. Expected: all listed tests print their pass lines; exit 0.
- [ ] **Step 3:** Build firmware with the project ESP-IDF environment (`IDF_PATH` `C:\esp\v6.1\esp-idf`). Expected: compile success.
- [ ] **Step 4:** Device flash is **not** claimed done in this task unless the user asks to flash. Report hardware not run.

## Completed milestones

None.

## Outstanding issues

- Device-only: IDF `WIFI_STORAGE_RAM` vs last-association cache; async scan empty at boot; real AUTH_FAIL.
- T-04 implements long-press setup and immediate Forget (Figma accepted).

## Rulings

- Ruling: Persist logins on CONNECTED, not on CONNECT_WIFI enqueue — failed joins must not rotate slots — cost if wrong: a typo password would still overwrite the oldest slot.
- Ruling: Passwords live in JSON `settings.wifi_saved` only, not settings object `attr` and not hub jobs — already skipped for SETTINGS — cost if wrong: MQTT/object dump leaks PSK.
- Ruling: Oldest-out is insert-order of **new** SSIDs (index 0), not least-recently used — user confirmed — cost if wrong: a frequently used old network could be dropped instead of a stale one.

## History

The sections above are the canonical current state. Update them before adding a
History highlight below.

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WIFI-PLN-01 | Initial plan WIFI-T-01..05 (draft) | Design WIFI-DSN-02 accepted | design.md |
| 2026-11-20 | WIFI-PLN-02 | Plan accepted; WIFI-T-01 in progress | User accepted Gate B | chat |
| 2026-11-20 | WIFI-PLN-03 | WIFI-T-01 and WIFI-T-02 completed | Simulator `test_wifi_backend` passed | test_wifi_backend |
