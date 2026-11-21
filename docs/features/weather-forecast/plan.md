# Plan — Outdoor weather screen

## Feature ID

WX-001

## Slug

`weather-forecast`

## Implementation status

In progress (WX-T-05 remaining: device HTTPS).

**Acceptance:** Plan accepted 2026-11-20.

## Testing strategy

Host simulator tests for place persistence, RAM snapshot/`--` rules, Open-Meteo
JSON parse, geocode pick, and UI chip/screen with a **mock** provider. Run only
through `.\sim\run.ps1 -Test` (or `./sim/run.ps1 -Test`). Do not call live
Open-Meteo in tests. Firmware IDF build after Figma UI approval. Hardware fetch
is a separate check; not claimed from the simulator.

## Current slice

**Goal:** One weather object, user-set city, Open-Meteo current + 7-day screen,
home chip `--` until a live fetch.

**Architecture:** Extend `DECK_TYPE_WEATHER` with persistent place and RAM
snapshot. A worker performs HTTPS off the LVGL thread. UI polls the object.

**Tech stack:** ESP-IDF C, existing deck JSON store, LVGL 9, `figma/` preview,
host CMake tests, mock HTTP in sim.

**Spec:** `docs/features/weather-forecast/spec.md`

**Design:** `docs/features/weather-forecast/design.md`

### Global constraints

- Persist place only; never persist forecast.
- `--` when snapshot is invalid (boot, Wi-Fi down, fetch fail).
- Firmware UI only after Figma approval.
- Tests use `.\sim\run.ps1 -Test` and a mock provider.

### Review focus

- No MQTT outbox for weather fetch.
- No LVGL-thread HTTP.
- No fake 23° on the chip.
- Single named Weather object.

## Current work

| ID | Objective | Files | Tests | Status | Depends on |
|---|---|---|---|---|---|
| WX-T-01 | Place persist; RAM snapshot; invalid → no temps | deck weather attrs, JSON, apply | `test_weather_backend` | Completed | none |
| WX-T-02 | Parse forecast + geocode; worker with mock HTTP | weather worker; sim mock | `test_weather_fetch` | Completed | WX-T-01 |
| WX-T-03 | Figma weather app + city settings | `figma/` | visual review | Completed | none |
| WX-T-04 | Firmware weather screen, settings, home chip | UI, SM | `test_weather_ui` | Completed | WX-T-01, WX-T-02, WX-T-03 |
| WX-T-05 | ESP HTTPS worker; sim suite; hardware fetch | board/IDF | `.\sim\run.ps1 -Test`; device | Approved | WX-T-02, WX-T-04 |

### WX-T-01: Weather object and persistence

**Status:** Completed

**Depends on:** none

**Files:**

- Modify: `components/deck/include/deck/deck.h`, `deck.c`, `deck_storage_json.c`
- Test: `sim/test_weather_backend.c` (new), CMake target

**Interfaces:**

- Consumes: existing deck create/find/JSON
- Produces: place fields persisted; snapshot RAM + valid flag

- [x] **Step 1: Write the failing test** — place survives JSON round-trip;
  snapshot does not; default has no live 23° as valid outdoor data
- [x] **Step 2: Run it (expect FAIL)** — `.\sim\run.ps1 -Test` (or the
      `test_weather_backend` target once wired)
- [x] **Step 3: Implement place + RAM snapshot**
- [x] **Step 4: Run it (expect PASS)**
- [ ] **Step 5: Commit** (optional; only if the user asks)

### WX-T-02: Fetch/parse worker (mock HTTP)

**Status:** Completed

**Depends on:** WX-T-01

**Files:**

- Create: weather fetch/parse module (name chosen at implement)
- Modify: sim HAL/mock
- Test: `sim/test_weather_fetch.c`

**Interfaces:**

- Consumes: place lat/lon; fixture JSON
- Produces: current + 7 daily rows or invalid snapshot

- [x] **Step 1: Failing tests** — fixture forecast/geocode; Wi-Fi down clears
      snapshot
- [x] **Step 2: Run expect FAIL**
- [x] **Step 3: Implement parse + worker against mock**
- [x] **Step 4: Run expect PASS**
- [ ] **Step 5: Commit** (optional)

### WX-T-03: Figma

**Status:** Completed

**Depends on:** none (can parallel T-01)

**Files:** `figma/src/App.tsx`, `figma/src/index.css`

- [x] **Step 1: Weather app + settings in Figma, DeskDECK tokens**
- [x] **Step 2: Show user; wait for explicit visual approval**
- [x] **Step 3: Do not start firmware UI until that yes**

### WX-T-04: Firmware UI

**Status:** Completed

**Depends on:** WX-T-01, WX-T-02, WX-T-03

**Files:** `scr_home.c`, new `scr_weather.c` (or equivalent), UI SM, theme
icons as needed

**Tests:** `sim/test_weather_ui.c`

- [x] **Step 1: Failing UI tests** — chip `--`; after mock live data, temp
      shown; tap opens screen
- [x] **Step 2: Run expect FAIL**
- [x] **Step 3: Implement screens with shared helpers**
- [x] **Step 4: Run expect PASS**
- [ ] **Step 5: Commit** (optional)

### WX-T-05: Target HTTPS and verify

**Status:** Proposed

**Depends on:** WX-T-02, WX-T-04

**Files:** IDF HTTP client wiring, certs as required by existing camera TLS
patterns if any

- [ ] **Step 1: Wire `esp_http_client` on device; keep mock in sim**
- [ ] **Step 2: `.\sim\run.ps1 -Test`**
- [ ] **Step 3: Hardware: set city, confirm current + 7 days; reboot shows
      `--` then refresh** — do not claim until that flash is done

## Completed milestones

- WX-T-01: weather place persist + RAM snapshot (`test_weather_backend`).
- WX-T-02: Open-Meteo parse + mock fetch; Wi-Fi down clears live (`test_weather_fetch`).
- WX-T-03: Figma weather layout approved (city, orb, 7-day cards).
- WX-T-04: home chip `--` / live temp; weather + city screens (`test_weather_ui`).

## Outstanding issues

None.

## Rulings

- Ruling: Persist place only; `--` without a live fetch — user rejected stale
  forecast — cost if wrong: empty screen until Wi-Fi.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WX-H-06 | First plan draft (T-01…T-05). | Design accepted. | `design.md` |
| 2026-11-20 | WX-H-07 | Plan accepted; T-01 in progress. | User accepted Gate B. | chat |
| 2026-11-20 | WX-H-08 | T-01 completed; T-02 started. | `test_weather_backend` passed. | `.\sim\run.ps1 -Test` |
| 2026-11-20 | WX-H-09 | T-02 completed; Figma weather screens drafted. | `test_weather_fetch` passed. | `.\sim\run.ps1 -Test` |
| 2026-11-21 | WX-H-10 | Figma weather visually approved; T-04 started. | User: all look good, proceed. | chat |
| 2026-11-21 | WX-H-11 | T-04 completed. | `test_weather_ui` passed. | `.\sim\run.ps1 -Test` |
