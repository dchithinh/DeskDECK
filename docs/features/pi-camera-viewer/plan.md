# Plan — Pi camera viewer

## Feature ID

CAM-001

## Slug

`pi-camera-viewer`

## Implementation status

In progress. Simulator execution deferred at user request; hardware transport
and JPEG receipt are confirmed, while corrected RGB rendering awaits a device
flash and visual check.

## Testing strategy

Use host simulator tests for catalog/object persistence, camera configuration
validation, stream parser/state transitions, worker lifecycle, and UI flow.
Run them only through `./sim/run.ps1 -Test`. Build firmware with the normal
ESP-IDF build once the Figma UI approval gate has passed. Verify actual
MotionEye compatibility on the board and a trusted local network; it cannot be
proven by the simulator.

## Current slice

**Goal:** Add persistent camera objects and an on-device MJPEG viewer for one
selected camera at a time.

**Architecture:** Extend the deck catalog/object JSON with a camera type and
device-local configuration. A camera core owns validation, multipart parsing,
state, and bounded latest-frame lifecycle; a target transport worker supplies
bytes while LVGL consumes only the current state/frame. Camera tiles and
viewer screens use the existing state machine and prevent display sleep while
viewing.

**Tech stack:** ESP-IDF C, FreeRTOS, ESP HTTP/JPEG support, LVGL, existing deck
object store and JSON storage, host simulator/CMake tests.

**Spec:** `docs/features/pi-camera-viewer/spec.md`

**Design:** `docs/features/pi-camera-viewer/design.md`

### Global constraints

- Cameras share the existing system-wide backend object capacity; CAM-001 has
  no separate camera cap or reserved slots.
- Firmware UI source changes require an updated shared Figma Make design and
  `figma/` source, followed by explicit user approval.
- Simulator execution and tests use `./sim/run.ps1`.

### Review focus

- Password/endpoint data must never reach the MQTT outbox, UI status, or logs.
- Switching or deleting a camera must release the old session before a new one
  can be active.
- Parser input must have bounded size and reject malformed multipart/JPEG data.
- Stream outages must not block the UI or retain stale frames indefinitely.
- Full global object capacity must reject another camera without corrupting
  persisted existing objects.

## Current work

| ID | Objective | Files | Tests | Status | Depends on |
|---|---|---|---|---|---|
| CAM-T-01 | Add camera catalog, validation, persistence, and local-only actions. | deck headers/source/storage; simulator | `test_camera_backend` | Implemented; simulator skipped | none |
| CAM-T-02 | Build portable bounded MJPEG parsing and one-session state lifecycle. | camera component; simulator | `test_camera_stream` | Implemented; simulator skipped | CAM-T-01 |
| CAM-T-03 | Update Figma design and obtain visual approval. | `figma/`; design evidence | visual review | Completed | CAM-T-01 |
| CAM-T-04 | Add camera through Home setup/viewer UI and sleep lifecycle. | UI, simulator | `test_camera_ui` | Implemented; simulator skipped | CAM-T-01, CAM-T-02, CAM-T-03 |
| CAM-T-05 | Connect the ESP target HTTP/JPEG worker and verify simulator + hardware. | camera/board build files | all simulator tests; hardware check | Firmware built; hardware pending | CAM-T-02, CAM-T-04 |
| CAM-T-06 | Fill the camera panel with native-size cover output and eliminate unchanged-frame copies. | camera decoder/client; camera UI | focused host seam; firmware build; hardware check | Implemented; build passed; hardware pending | CAM-T-05 |
| CAM-T-07 | Theme camera setup keyboard and Test/Save action row. | Figma; UI theme; camera setup; `test_camera_ui` | `test_camera_ui` | Completed | CAM-T-04 |

### CAM-T-01: Camera backend object and persistence

**Status:** In Progress

**Depends on:** none

**Files:**

- Create: `components/deck/include/deck/camera.h`
- Create: `components/deck/src/camera.c`
- Create: `sim/test_camera_backend.c`
- Modify: `components/deck/include/deck/deck.h`
- Modify: `components/deck/src/deck.c`
- Modify: `components/deck/src/deck_storage_json.c`
- Modify: `components/deck/CMakeLists.txt`
- Modify: `sim/CMakeLists.txt`
- Test: `sim/test_camera_backend.c`

**Interfaces:**

- Consumes: `deck_obj_t`, `deck_type_t`, `deck_create_ext()`, JSON object store.
- Produces: `DECK_TYPE_CAMERA`; `deck_camera_attr_t`; owned
  `deck_camera_config_t`; `bool deck_camera_config_validate(const deck_camera_config_t *)`;
  camera create/update/read APIs; object JSON camera serializer/parser.

- [ ] **Step 1: Write the failing test**
      `test_camera_backend` asserts that a camera object persists and restores
      name/host/port/path/credentials; rejects invalid host/path/port; does not
      enqueue a hub action; and rejects creation when `DECK_OBJ_MAX` is full.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test`.
      Expected: FAIL because `test_camera_backend` and camera interfaces do not
      yet exist.
- [ ] **Step 3: Implement the camera catalog and owned configuration API**
      in the listed deck files. Use bounded copies; do not retain pointer-valued
      action arguments and exclude camera operations from the hub outbox.
- [ ] **Step 4: Run it (expect PASS)** — Run: `./sim/run.ps1 -Test`.
      Expected: all existing tests plus `test_camera_backend` pass.

### CAM-T-02: Portable MJPEG parser and session lifecycle

**Status:** Approved

**Depends on:** CAM-T-01

**Files:**

- Create: `components/camera/include/camera/camera_stream.h`
- Create: `components/camera/src/camera_stream.c`
- Create: `sim/test_camera_stream.c`
- Create: `components/camera/CMakeLists.txt`
- Modify: `sim/CMakeLists.txt`
- Test: `sim/test_camera_stream.c`

**Interfaces:**

- Consumes: `deck_camera_config_t` from CAM-T-01 and byte chunks from a target
  HTTP transport.
- Produces: `camera_stream_t`; `camera_stream_start()`;
  `camera_stream_feed()`; `camera_stream_stop()`; and read-only stream state /
  latest-frame accessors.

- [ ] **Step 1: Write the failing test**
      `test_camera_stream` feeds a multipart MJPEG fixture in split chunks and
      asserts one valid frame becomes current, malformed/oversized input is
      rejected, a new frame replaces the old one, and start/switch/stop never
      leave two sessions active.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test`.
      Expected: FAIL because the stream test target and API do not exist.
- [ ] **Step 3: Implement `camera_stream_*` in the camera component** with
      explicit byte/dimension/frame-buffer/retry/freshness bounds and no LVGL
      dependency.
- [ ] **Step 4: Run it (expect PASS)** — Run: `./sim/run.ps1 -Test`.
      Expected: all simulator tests, including `test_camera_stream`, pass.

### CAM-T-03: Approved camera UI design

**Status:** Approved

**Depends on:** CAM-T-01

**Files:**

- Modify: `figma/src/App.tsx`
- Modify: `figma/src/index.css`
- Modify: `figma/` assets only if required by the approved design
- Test: shared Figma Make preview and user visual approval

**Interfaces:**

- Consumes: camera object fields/states from CAM-T-01 and viewer states from
  CAM-T-02.
- Produces: approved layouts for Home Add > Camera, configuration form plus
  keyboard, failed-test confirmation, launcher edit deletion, and
  live/reconnecting viewer.

- [x] **Step 1: Create the Figma design states** for Home without camera,
      Home with a camera tile, Add > Camera, setup/edit, test outcome,
      launcher deletion, and viewer.
- [x] **Step 2: Show the updated shared Figma design and obtain explicit UI approval.**
      Expected: explicit approval before any firmware UI source is changed.
- [x] **Step 3: Keep the checked-in `figma/` source synchronized** with the
      approved shared design.

### CAM-T-04: Camera tiles and viewer UI

**Status:** Approved

**Depends on:** CAM-T-01, CAM-T-02, CAM-T-03

**Files:**

- Create: `components/ui/src/scr_cameras.c`
- Create: `sim/test_camera_ui.c`
- Modify: `components/ui/src/ui_sm.h`
- Modify: `components/ui/src/ui_sm.c`
- Modify: `components/ui/src/ui_scr_table.c`
- Modify: `components/ui/src/scr_home.c`
- Modify: `components/ui/src/scr_add.c`
- Modify: `components/ui/src/ui_sleep.c`
- Modify: `components/ui/CMakeLists.txt`
- Modify: `sim/CMakeLists.txt`
- Test: `sim/test_camera_ui.c`

**Interfaces:**

- Consumes: camera object/config APIs from CAM-T-01; stream state/lifecycle
  from CAM-T-02; approved Figma behavior from CAM-T-03.
- Produces: Home Add > Camera, configuration, and viewer state-machine events;
  screen-level sleep-inhibit acquisition/release.

- [ ] **Step 1: Write the failing test**
      `test_camera_ui` asserts adding a camera makes it selectable, viewer
      entry starts only that camera, switching/deleting stops the old session,
      password fields remain masked in ordinary view, and exit releases the
      sleep-inhibit lease.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test`.
      Expected: FAIL because camera screen/events are absent.
- [ ] **Step 3: Implement the approved camera UI flow** in the listed UI files;
      keep network/decode work out of LVGL callbacks.
- [ ] **Step 4: Run it (expect PASS)** — Run: `./sim/run.ps1 -Test`.
      Expected: all simulator tests, including `test_camera_ui`, pass.

### CAM-T-05: ESP target transport and end-to-end verification

**Status:** Approved

**Depends on:** CAM-T-02, CAM-T-04

**Files:**

- Create: `components/camera/src/camera_esp_http.c`
- Modify: `components/camera/CMakeLists.txt`
- Modify: `main/idf_component.yml` only if an ESP-IDF dependency is required
- Modify: `sim/CMakeLists.txt` only for host stubs/source selection
- Test: `sim/test_camera_stream.c`, `sim/test_camera_ui.c`, on-device Pi check

**Interfaces:**

- Consumes: `camera_stream_feed()` and selected-camera configuration.
- Produces: target worker creation/destruction and HTTP response byte delivery;
  it owns no LVGL widgets.

- [ ] **Step 1: Write the failing host seam test**
      Extend `test_camera_stream` to assert target-independent worker lifecycle
      accepts bytes only for the active session and releases them on stop.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test`.
      Expected: FAIL until the worker seam is wired.
- [ ] **Step 3: Implement the ESP HTTP worker** with fixed HTTP endpoint
      composition, response validation, bounded retry, and camera-local Basic
      credentials; add only necessary ESP-IDF component dependencies.
- [ ] **Step 4: Run simulator verification (expect PASS)** — Run:
      `./sim/run.ps1 -Test`. Expected: all simulator tests pass.
- [ ] **Step 5: Build and test hardware** — Run the project-supported firmware
      build procedure, then open a configured Pi/MotionEye stream on hardware.
      Expected: fitted current frames, reconnect after interruption, and no
      sleep while viewing. Report this separately from simulator results.

### CAM-T-06: Native cover output and revision-aware display

**Status:** In Progress

**Depends on:** CAM-T-05

**Files:**

- Modify: `components/camera/include/camera/camera_client.h`
- Modify: `components/camera/src/camera_client.c`
- Modify: `components/ui/src/scr_camera.c`
- Modify: `figma/src/App.tsx`
- Modify: `figma/src/index.css`
- Test: `sim/test_camera_stream.c`

**Interfaces:**

- Consumes: 640x480 baseline JPEG frames and the current latest-frame handoff.
- Produces: 432x300 RGB888 centered-cover frames; a copy API that returns zero
  when the caller's revision already matches the published revision.

- [ ] **Step 1: Write the failing host seam test**
      Extend `test_camera_stream` with a 640x480 frame fixture and literal
      assertions that output metadata is 432x300, the source center is
      retained, and a second copy using the same revision returns zero.
- [ ] **Step 2: Run it (expect FAIL)** — Run: `./sim/run.ps1 -Test`.
      Expected: FAIL because current output is 320x240 and the copy API repeats
      unchanged frames. This command remains skipped while the user's existing
      simulator-test opt-out is active.
- [x] **Step 3: Implement native cover mapping and revision-aware copying**
      in `camera_client.c`; map source pixels through a centered proportional
      crop directly into 432x300 RGB888 and keep one latest frame. Update
      `scr_camera.c` to pass its last-seen revision and redraw only on change.
- [x] **Step 4: Build firmware (expect PASS)** — Run the established ESP-IDF
      Ninja build for `build/DeskDECK.bin`. Expected: compile/link/binary and
      partition checks pass.
- [ ] **Step 5: Verify on hardware** — Flash the new image and view the
      configured 640x480 MotionEye stream. Expected: the entire 432x300 panel
      is covered without stretching, motion is more current than the prior
      build, and navigation remains responsive.

### CAM-T-07: Themed camera keyboard and Test/Save row

**Status:** Completed

**Depends on:** CAM-T-04

**Files:**

- Modify: `figma/src/App.tsx`
- Modify: `figma/src/index.css`
- Modify: `components/ui/src/ui_theme.h`
- Modify: `components/ui/src/ui_theme.c`
- Modify: `components/ui/src/scr_camera.c`
- Modify: `components/ui/src/scr_settings.c`
- Create: `sim/test_camera_ui.c`
- Modify: `sim/CMakeLists.txt`
- Modify: `sim/run.ps1`
- Test: `sim/test_camera_ui.c`

- [x] **Step 1: Write the failing test** — `test_camera_ui` asserts Test sits left of Save, Save is lime, Test is outline, feedback is above the row, and Ready hides the themed keyboard while restoring actions.
- [x] **Step 2: Run it (expect FAIL)** — `./sim/run.ps1 -Test`. Failed: `Test sits to the left of Save`.
- [x] **Step 3: Implement shared keyboard/button styles and camera setup layout.**
- [x] **Step 4: Run it (expect PASS)** — `./sim/run.ps1 -Test`.
      Expected: `[PASS] Camera setup uses themed keyboard and Test/Save row` plus the rest of the simulator suite.

## Completed milestones

- The flat camera design was approved in the local Figma preview and remains
  available at `http://127.0.0.1:8443`.
- The Figma prototype builds with `npm run build` and type-checks with
  `npx tsc --noEmit` (2026-11-16).
- Full ESP-IDF firmware build, link, binary generation, and partition size
  check passed on 2026-11-16.

## Outstanding issues

- Simulator tests are intentionally skipped at the user's request; this leaves
  simulator behavior unverified.
- Hardware playback and MotionEye interoperability are confirmed for the
  current centered 320x240 output; cover/smoothness behavior awaits flashing.

## Debug history

- 2026-11-18 — Simulator layout/sleep targets reused the main simulator's
  camera sources but not its target-local include directories, so both failed
  to resolve `camera/camera_client.h`. Added the camera public include path to
  both derived test targets. The newly reachable camera backend test then
  exposed its own missing fixture initialization: it called `deck_create()`
  before `deck_init()` and hung on an uninitialized Windows critical section.
  Aligned it with the established board/HAL/deck test setup and verified both
  fixes through the supported simulator test runner.

- 2026-11-17 — Hardware log `HTTP_CLIENT: Connection timed out before data was
  ready!` traced to the camera worker's 500 ms HTTP timeout. Increased the
  timeout to 5 seconds, enabled TCP keepalive, and added endpoint/status logs.
- 2026-11-17 — Pi firewall counters proved the TCP handshake completed. A direct
  stream capture then found 1280x720 JPEG frames around 94 KB, exceeding the
  firmware's 64 KB buffer and 480x480 validation limit. Raised the bounded
  PSRAM frame capacity to 256 KB and allowed LVGL `CONTAIN` scaling for larger
  source frames.
- 2026-11-17 — After transport connected, the viewer remained blank because its
  reused dynamic JPEG descriptor did not invalidate LVGL's image cache. Added
  cache invalidation, explicit redraw, decoder validation, and visible/logged
  decode failure reporting before hiding the connection status.
- 2026-11-17 — Hardware logs then confirmed successive 1280x720 JPEGs reached
  the viewer, but LVGL's draw path explicitly rejects transforms (including
  `CONTAIN` scaling) for partially decoded TJPGD images. Moved TJPGD decode and
  1/4 downscaling to the camera worker, which now publishes a complete 320x180
  RGB888 frame; LVGL displays that frame centered without a transform.

## Small enhancements

- 2026-11-17 — Add Camera now prefills `10.10.30.104:8081/` in the Figma
  design and firmware setup form, as approved by the user.
- 2026-11-17 — The approved Figma camera viewer demonstrates a centered cover
  image filling the preview for the 640x480 MotionEye stream.

## Rulings

Ruling: Persistent backend camera objects share global object capacity — matches
the existing catalog model and user instruction — capacity is not reserved.

Ruling: One active MJPEG stream — bounds resources and prevents multiple video
sessions from competing for the display — multi-view is outside CAM-001.

Ruling: Simulator RED/GREEN execution remains skipped — the user explicitly
opted out after the simulator runner failed — firmware compilation and the
physical MotionEye stream are the available verification paths for CAM-T-06.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-16 | CAM-001 | Initial implementation plan. | Approved spec/design. | `spec.md`, `design.md` |
| 2026-11-16 | CAM-001-NAV-01 | Revised UI work to flat Home camera tiles. | User-approved navigation revision. | `spec.md` |
| 2026-11-17 | CAM-001-COVER-01 | Planned native 432x300 cover rendering and revision-aware display. | User-approved local Figma preview. | `spec.md`, `design.md` |
| 2026-11-18 | CAM-001-THEME-01 | Implemented themed camera keyboard and Test/Save row. | Approved visual requirements. | `spec.md`, `design.md` |
| 2026-11-18 | CAM-001-THEME-01 | Applied the Wi-Fi `ui_style_keyboard` map and 200px height to camera setup. | User approved the local Figma keyboard. | `scr_camera.c`, `test_camera_ui.c` |
| 2026-11-18 | CAM-001-THEME-01 | Styled camera setup fields to the Figma/Wi-Fi textarea treatment. | Firmware used default LVGL inputs. | `ui_theme.c`, `scr_camera.c` |
| 2026-11-18 | CAM-001-THEME-01 | Grouped each label with its box, added 6/11px gaps, and made the caret light ink. | Labels were flush against boxes and the light-theme caret was invisible on the dark card. | `scr_camera.c`, `ui_theme.c` |
| 2026-11-18 | CAM-001-THEME-01 | Scoped the caret style to the focused field and cleared the keyboard target on Ready. | The unconditional caret style drew it in every box. | `ui_theme.c`, `scr_camera.c` |
| 2026-11-18 | CAM-001-THEME-01 | Moved the Wi-Fi password field onto `ui_style_textarea` for the same field and caret treatment. | Shared style rule in `AGENTS.md`. | `scr_settings.c`, `test_focus_layout.c` |
| 2026-11-18 | CAM-001-DEL-01 | Closing the remove-camera dialog with `lv_msgbox_close_async`; regression test covers remove leaving no overlay. | `lv_msgbox_create(NULL)` adds a top-layer backdrop that `lv_obj_delete_async(box)` left behind, blocking all touches. | `scr_home.c`, `test_camera_ui.c` |
| 2026-11-18 | CAM-001-DEL-02 | Replaced the stock msgbox with a DeskDECK-themed scrim, card, and outline/lime action pair, designed in `figma/` first. | The default msgbox ignored the product design language. | `figma/src/App.tsx`, `figma/src/index.css`, `scr_home.c`, `test_camera_ui.c` |
| 2026-11-18 | CAM-001-DEL-02 | Dialog action row now grows with `LV_SIZE_CONTENT` instead of a fixed 44px height. | The fixed row plus 9px top padding clipped the 44px Cancel/Remove buttons at the card bottom. | `scr_home.c`, `test_camera_ui.c` |
