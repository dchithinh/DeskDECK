# Design — Wi-Fi settings

## Feature ID

WIFI-001

## Status

approved

**Acceptance:** Design accepted 2026-11-20.

## Architecture overview

Wi-Fi stays a Settings attribute, not a catalog object. A **4-slot login
store** in the JSON snapshot is the source of truth for SSID+password.
ESP-IDF STA is only the radio: `esp_wifi_set_config` / `esp_wifi_connect`
for the one network being joined.

```text
Scan -> in-range list (UI)
         |
         v
Tap SSID -> saved login? --no--> password sheet -> connect
                 |
                yes
                 v
            connect -> on GOT_IP save/rotate slot, remember last SSID

Boot: load JSON -> pick candidate (last success if in scan, else next saved
      in scan) -> one connect attempt at a time
```

Today `pack_persisted_cfg` writes SSID and an empty password, and
`hw_init` reconnects from IDF NVS **before** JSON load. This design
moves reconnect to **after** `deck_sync_load_initial`, driven by the
4-slot store.

## Components

- **Login store (deck):** up to 4 `{ssid, password}` plus `last_ssid`.
  Oldest slot is the one inserted or last successfully rotated earliest.
  Forget deletes that slot. Successful connect of a new SSID appends or
  overwrites oldest. Successful connect of an already stored SSID updates
  password if needed and marks it last successful without adding a slot.
- **Board Wi-Fi:** scan, connect(ssid, pass), disconnect, status. No
  multi-AP association. Boot no longer treats IDF flash as the product
  credential store.
- **Settings Wi-Fi UI:** current SSID/state card, Scan, one list of scan
  results (SSID, signal, saved vs lock), short tap to join, optional
  password sheet (shared textarea + keyboard), long-press setup popup
  (X close, Forget text action, no second confirm; DHCP/DNS later).
- **Figma (`figma/`):** single source for the list, sheet, and setup
  popup, using existing tokens and helpers.

## Interfaces

- Persist the 4 slots and `last_ssid` in `deskdeck.json` settings.
  Passwords are not included in hub/MQTT payloads (`WIFI-REQ-07`).
- `DECK_ACT_SCAN_WIFI` fills `wifi.aps[]` (existing scan cap).
- Connect: existing `DECK_ACT_CONNECT_WIFI` with SSID already selected
  and password argument only when the user typed one; saved-login taps
  connect with the stored password inside deck, not via MQTT.
- Forget: new persisted act that removes one SSID from the store and
  disconnects if it is the current association.
- `hw_wifi_connect(ssid, pass)` remains the radio call.

## Data

```text
wifi_saved[4]: { ssid[DECK_SSID_LEN], pass[64] }  // used slots then empty
wifi_last_ssid[DECK_SSID_LEN]
wifi.ssid / wifi.state           // runtime current association
wifi.aps[] / ap_count            // last scan, not persisted
```

JSON settings object gains `wifi_saved` and `wifi_last_ssid`. Legacy
`wifi_ssid` / empty `wifi_pass` may be imported as at most one slot on
load, then rewritten in the new shape.

## Control flow

1. **Scan (WIFI-REQ-01):** User starts Scan. Results replace the on-screen
   list. No second “saved networks” section.
2. **Tap (WIFI-REQ-02, WIFI-REQ-03):** If the SSID has a store slot, connect
   with that password (open networks: empty pass). Else if the AP is open,
   connect with empty pass. Else open the password sheet; Connect uses the
   typed password.
3. **Success (WIFI-REQ-05):** If SSID is new and 4 slots are full, drop
   index 0 (oldest) and append. Set `last_ssid`. Persist.
4. **Forget (WIFI-REQ-04):** Long-press a network card opens the setup
   popup. Forget removes the slot immediately (no second confirm) and
   persist. If that SSID is current, disconnect. Next tap follows the
   unknown-login path.
5. **Boot (WIFI-REQ-06):** After JSON load, scan or use last-known radio
   scan. If `last_ssid` is saved and present in range, connect it. Else
   try other saved SSIDs that appear in range, one at a time. If none,
   stay disconnected (header Wi-Fi hidden) until the user scans and picks.
6. **UI (WIFI-REQ-08):** List, sheet, and setup popup match Figma; shared
   field/keyboard/dialog helpers.

## Error handling and recovery

Auth fail and join fail map to existing `AUTH_FAIL` / `FAIL` and stay on
the list. Do not delete a slot on a failed attempt (password may be right
and the AP busy). Forget is the only user path to drop a login. Boot
gives up after trying in-range saved SSIDs; it does not loop forever as
a product requirement (driver-level retry for the chosen SSID is allowed).

## Concurrency and resources

Scan and connect stay on the existing Wi-Fi/board path; LVGL must not
block on `esp_wifi_scan` / connect. Snapshot write uses the existing
sync worker. No extra task is required beyond current wifi + deck_sync.

## Requirement mapping

| Requirement ID | Design element |
|---|---|
| WIFI-REQ-01 | Scan fills one in-range list |
| WIFI-REQ-02 | Password sheet when no slot (and AP not open) |
| WIFI-REQ-03 | Tap uses stored password when slot exists |
| WIFI-REQ-04 | Long-press setup popup; Forget act immediately; disconnect if current |
| WIFI-REQ-05 | 4-slot store, oldest-out on new success |
| WIFI-REQ-06 | Post-JSON boot candidate order |
| WIFI-REQ-07 | JSON local; hub skips credentials |
| WIFI-REQ-08 | Figma first; shared theme helpers |

## Decisions and tradeoffs

- **JSON 4-slot store over IDF NVS as source of truth:** NVS holds one
  STA config and is not the product “4 saved Wi-Fi.” IDF is still used
  to associate.
- **Oldest-out, not LRU:** Confirmed by the user (“new overrides oldest”).
- **Reconnect after JSON load, not in `hw_init`:** JSON is not available
  at `hw_init`.
- **No on-screen Saved section:** Confirmed; rotation is storage only.
- **Long-press setup, no Forget confirm:** Confirmed on Figma.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WIFI-DSN-01 | Initial design (draft) | Spec WIFI-SPEC-01 | spec.md |
| 2026-11-20 | WIFI-DSN-02 | Design accepted | User accepted design gate | chat |
| 2026-11-20 | WIFI-DSN-03 | Long-press setup popup; Forget has no second confirm | User accepted Figma | chat |
