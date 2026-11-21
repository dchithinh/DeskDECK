# Design — Outdoor weather screen

## Feature ID

WX-001

## Status

approved

**Acceptance:** Design accepted 2026-11-20.

## Architecture overview

`DECK_TYPE_WEATHER` is a single catalog object (same uniqueness pattern as
Focus). JSON persistence stores **place only**. A background worker fetches
Open-Meteo over HTTPS, parses a small JSON body, and publishes a RAM snapshot
the UI polls. Disconnect or reboot clears the snapshot so the UI shows `--`.

```text
City search -> geocode HTTPS -> save place on weather object (JSON)
                                      |
                                      v
Wi-Fi up + place set -> forecast HTTPS -> RAM snapshot -> LVGL
Wi-Fi down / reboot  -> snapshot invalid -> UI "--"
```

## Components

- **Deck weather object:** one instance named `Weather`. Persistent attributes:
  place display name, latitude, longitude. Runtime-only: current/forecast
  snapshot, fetch status, valid flag. Saving place does not write temperatures
  to storage.
- **Weather worker:** HTTPS GET to Open-Meteo geocoding (on search) and
  forecast (on interval / place save / Wi-Fi connect). Owns sockets and parse
  buffers. Simulator uses a mock provider; tests must not call the live
  network.
- **Weather screen:** current block (temp, condition, feels-like, humidity,
  wind) and seven daily rows. Settings affordance opens place search.
- **Weather settings:** one text field + shared keyboard; geocode results as
  tappable rows; selecting a row writes place and requests a fetch.
- **Home chip:** reads the same object; live temp+icon or `--`; tap opens the
  weather screen. Add-app Weather `deck_create`s the same named object.

Figma (`figma/`) is the visual source for the weather app and settings. Firmware
UI is written only after that preview is approved.

## Interfaces

- Place set: deck action with owned strings/floats (copy into the object; do
  not keep `deck_act_arg_t.s` pointers).
- Worker: immutable place in, snapshot + `idle` / `fetching` / `live` /
  `unavailable` out. LVGL does not perform HTTP.
- Provider: Open-Meteo forecast (`current` + `daily` for seven local days) and
  geocoding; no API key. Query includes timezone consistent with the device
  (`ICT-7` / Asia/Ho_Chi_Minh or provider `timezone=auto`).
- Weather is not published on the MQTT hub outbox.
- WMO `weather_code` maps to a small shared icon set (clear, cloud, rain,
  storm, snow, other). Unknown codes use a generic cloud/other icon, not a
  sun-by-default that implies clear weather.

## Data

**Persistent (JSON with other objects):** `name` (place label), `lat`, `lon`.
Empty/zero coordinates mean no place.

**RAM only:** current temperature, feels-like, humidity, wind, weather code;
seven days of date key, high, low, code; snapshot-valid flag. Cleared on boot
and when Wi-Fi is not connected.

**Geocode results:** short-lived RAM list for the settings screen (bounded
count, e.g. a handful of hits). Not persisted.

## Control flow

1. Boot / restore loads place if stored; snapshot stays invalid; UI shows `--`.
2. User opens weather (home chip or Add Weather → same object). If no place,
   settings/search is the path to a city.
3. Search: worker geocodes the query; user picks a row; deck stores label +
   coordinates and persists place only.
4. When place is set and Wi-Fi is connected, worker fetches forecast (also on
   the WX-REQ-03 interval and on Wi-Fi connect).
5. On parse success, snapshot becomes valid; screens paint numbers and icons.
6. Wi-Fi disconnect or failed fetch: snapshot invalid; UI returns to `--`
   until a later success. Place remains.
7. Home chip polls the same snapshot; tap posts open-weather.

## Error handling and recovery

- No place: `--` and a prompt to set location; no fake 23°.
- Wi-Fi down: `--` immediately (do not keep this-session numbers on screen).
- HTTP/TLS/JSON failure: `--`; retry on the next interval or when Wi-Fi
  returns; no crash, no LVGL block.
- Zero geocode hits: visible empty search state; previous saved place unchanged
  until the user picks a new match.

## Concurrency and resources

One weather worker. HTTPS and parse run off the LVGL thread (same idea as the
camera worker). The UI copies a stable snapshot under the deck lock. Response
bodies stay bounded to current + seven daily rows. Interval is that of
WX-REQ-03; this design does not add extra timing numbers.

## Requirement mapping

| Requirement ID | Design element |
|---|---|
| WX-REQ-01 | Persistent place fields only; snapshot RAM + valid flag |
| WX-REQ-02 | Settings search + geocode pick list |
| WX-REQ-03 | Worker fetch on save, Wi-Fi connect, interval |
| WX-REQ-04 | Weather screen current block |
| WX-REQ-05 | Seven daily rows |
| WX-REQ-06 | Worker off LVGL thread |
| WX-REQ-07 | Invalid snapshot → `--`; clear on disconnect/boot |
| WX-REQ-08 | Home chip from same snapshot |
| WX-REQ-09 | Single named `Weather` object |
| WX-REQ-10 | Shared theme helpers; Figma-first UI |

## Decisions and tradeoffs

- **Open-Meteo on-device HTTPS** over HA or a Pi proxy: matches Wi-Fi-only
  source in the spec.
- **Place persisted, forecast not:** user rejected stale post-reboot/offline
  numbers.
- **`--` while disconnected even if RAM still has a parse:** avoids presenting
  last-poll data as current when the radio is down.
- **One object** like Focus: avoids two cities and two chips.
- **City geocode, not lat/lon typing:** primary flow in WX-REQ-02.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WX-H-04 | First design draft after spec acceptance. | Spec accepted; place-only persist and `--` placeholders. | `spec.md` |
| 2026-11-20 | WX-H-05 | Design accepted. | User accepted the design draft. | chat |
