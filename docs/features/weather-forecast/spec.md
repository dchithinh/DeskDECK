# Outdoor weather screen

## Feature ID

WX-001

## Slug

`weather-forecast`

## Status

approved

**Acceptance:** Spec accepted 2026-11-20.

## Purpose

Let the user see **outdoor** current conditions and a **7-day forecast** on a
phone-like DeskDECK screen, for a **place they choose**, fetched over Wi-Fi
from free Open-Meteo.

## Scope

### In scope

- One persistent `weather` object for the desk that stores **place only**
  (display name, latitude, longitude).
- Weather **app screen**: current conditions and seven daily highs/lows/icons
  when a fresh fetch has succeeded; otherwise placeholders (`--`).
- Weather **settings**: city name search, pick a geocode match, save label +
  coordinates.
- Home greeting **chip**: current temperature and matching condition icon when
  live data exists; `--` otherwise; tap opens the weather screen.
- Existing Add-app Weather entry opens the same object (not a second city).
- Background fetch over Wi-Fi while a place is set. Forecast is **not**
  persisted; a reboot or no connection shows `--` until a new fetch succeeds.
- Shared DeskDECK visual language; Figma before firmware UI.

### Out of scope

- Home Assistant / MQTT as the weather source of truth.
- GPS, radar, maps, hourly strip, air quality, severe-weather alerts.
- Indoor board climate sensor as outdoor weather.
- Multiple cities or extra weather tiles with different places.
- On-device LLM / 小智.

## Assumptions

- The panel has internet, not only LAN Wi-Fi, when a live fetch is required.
- Open-Meteo forecast and geocoding stay available without an API key for
  personal use at a low poll rate.
- One place is enough for a desk that rarely moves.

## Constraints

- Fetch and JSON parse must not run on the LVGL thread.
- Firmware UI source changes require an updated shared Figma design and
  `figma/` preview, then explicit user approval.
- Simulator tests use `./sim/run.ps1` (or `.\sim\run.ps1`) and must not depend
  on the live Open-Meteo network.
- This feature replaces the catalog idea that `weather` is MQTT ingest-only
  with only `temp_c`.

## Inputs and outputs

**Inputs:** user-chosen place (search query → selected geocode hit: display
name, latitude, longitude). Open-Meteo current + daily forecast for that
point.

**Outputs:** weather screen (current + 7 days) after a successful fetch; home
chip (temperature + icon, or `--`). Only the place persists across reboot.
Current/forecast values are RAM-only for this session.

## Error handling

No place set, Wi-Fi down, HTTP/TLS failure, unusable JSON, or waiting on the
first fetch must show placeholders (`--`) for numeric/condition fields and
must not crash or freeze the UI. Stale forecast from a previous session or
from before Wi-Fi dropped shall not be shown as current weather.

## Requirements

| ID | Statement | Status |
|---|---|---|
| WX-REQ-01 | DeskDECK shall keep exactly one `weather` object that persists only the user-selected place (display name, latitude, longitude) across restart. Current conditions and forecast shall not be persisted. | approved |
| WX-REQ-02 | The user shall set the place by typing a city (or place) name, choosing from geocoding matches, without typing raw coordinates as the primary flow. | approved |
| WX-REQ-03 | With a saved place and internet, DeskDECK shall fetch outdoor data from Open-Meteo (no API key) on a background interval of about 15–30 minutes, and after the place is saved or Wi-Fi connects. | approved |
| WX-REQ-04 | The weather screen shall show current outdoor temperature, a condition derived from the provider weather code, and at least feels-like, humidity, and wind. | approved |
| WX-REQ-05 | The weather screen shall show seven local calendar days, each with high, low, and a condition icon. | approved |
| WX-REQ-06 | Network and parse work shall not block LVGL. | approved |
| WX-REQ-07 | Until a successful fetch in this session while Wi-Fi is connected, the weather screen and home chip shall show `--` (or equivalent placeholders) for temperatures and conditions — never a crash, never a hardcoded 23°, and never a previous session’s forecast. If Wi-Fi disconnects, placeholders return until a new fetch succeeds. | approved |
| WX-REQ-08 | When live data exists, the home greeting chip shall show the current temperature and a matching condition icon; tap shall open the weather screen. Otherwise the chip shall show `--`, not a live-looking 23°. | approved |
| WX-REQ-09 | Add-app Weather and the home chip shall open the same single weather object; the user shall not create a second place. | approved |
| WX-REQ-10 | Weather settings and the weather screen shall use the shared DeskDECK field, keyboard, card, and button treatment; firmware UI shall follow an approved Figma screen. | approved |

## Acceptance criteria

- After choosing a city and waiting for a successful fetch, the weather screen
  shows current outdoor conditions and seven daily rows from Open-Meteo.
- Changing the city changes the place label and the data on the next successful
  fetch.
- Home chip matches live temperature when a fetch has succeeded this session;
  otherwise `--`. Tap opens the weather screen.
- After reboot or without Wi-Fi: place is remembered; numbers show `--` until
  a new fetch succeeds.
- Simulator tests pass with a mock provider (`.\sim\run.ps1 -Test`). Device
  fetch is verified on hardware when that task is run; until then it is not
  claimed.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WX-H-01 | Draft spec from Gate A proposal (city place, Open-Meteo, current + 7-day). | User chose location model B and approved the proposal. | `.proposal.md` |
| 2026-11-20 | WX-H-02 | Persist place only; UI uses `--` until a fresh fetch (no saved forecast). | User: stale data after reboot/offline must not look current. | chat |
| 2026-11-20 | WX-H-03 | Spec accepted; requirements marked approved. | User accepted the draft spec. | chat |
