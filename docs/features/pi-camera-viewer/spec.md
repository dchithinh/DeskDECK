# Pi camera viewer

## Feature ID

CAM-001

## Slug

`pi-camera-viewer`

## Status

approved

## Purpose

Let DeskDECK users add locally reachable Raspberry Pi/MotionEye cameras as
backend objects and view one selected camera's live MJPEG feed on the display.

## Scope

### In scope

- Persistent `camera` backend objects sharing the normal object capacity.
- Home launcher integration, Add-button setup, tile removal, edit, test, and
  viewer flows.
- Local HTTP multipart-MJPEG viewing for one selected camera at a time.
- On-device configuration for name, host/IP, port, path, and optional Basic
  credentials.
- Automatic reconnection, bounded latest-frame rendering, and sleep inhibition
  while viewing.

### Out of scope

- Camera capture, Pi/MotionEye installation, cloud/public access, or router
  configuration.
- Recording, snapshots, audio, pan/tilt, motion alerts, RTSP/H.264, HTTPS,
  redirects, and multi-stream viewing.

## Assumptions

- Each configured Pi exposes a reachable HTTP multipart-MJPEG endpoint with
  baseline-JPEG frames.
- Pi and DeskDECK share a trusted local network.

## Constraints

- Cameras share the existing system-wide backend object capacity; CAM-001 has
  no separate camera cap or reserved slots.
- Firmware UI source changes require an updated shared Figma Make design and
  `figma/` source, followed by explicit user approval.
- Simulator execution and tests use `./sim/run.ps1`.

## Inputs and outputs

Camera input is a named object configuration created through Home's Add button:
host/IP, port, MJPEG path, and optional Basic-auth credentials. Each saved
camera object produces one named launcher tile. Output is a centered,
proportionally cropped cover image plus a user-visible connection state.

## Error handling

Invalid fields, unsupported endpoint responses, connection failures, and decode
failures must show a readable state without blocking UI navigation. The viewer
retries while active; a failed test may be saved only with explicit confirmation.

## Requirements

| ID | Statement | Status |
|---|---|---|
| CAM-REQ-01 | The backend shall support a persistent `camera` object type whose instances share the existing global object capacity. | approved |
| CAM-REQ-02 | A camera object shall store its display name, HTTP host/IP, port, MJPEG path, and optional HTTP Basic-auth credentials across restart. | approved |
| CAM-REQ-03 | DeskDECK shall offer Camera through Home's Add-button flow; each saved camera object shall create one named, removable Home launcher tile, and no camera tile shall exist before a camera object is added. | approved |
| CAM-REQ-04 | The on-device setup flow shall collect and validate every required camera field, prefill new cameras with host `10.10.30.104`, port `8081`, and path `/`, mask passwords by default, never expose credentials in ordinary status or error text, and render every field and the on-screen keyboard with the shared DeskDECK field and keyboard treatment also used by the Wi-Fi password field, so camera setup and Wi-Fi password share one field style, one keyboard style, and a caret that appears only in the focused field. Save camera shall be the lime primary action. | approved |
| CAM-REQ-05 | Test connection shall require a successful HTTP response, multipart-MJPEG content type, and one decodable JPEG before reporting success. It shall appear as a secondary outline action beside Save camera, with its feedback immediately above the action row. | approved |
| CAM-REQ-06 | The viewer shall play the selected object's local `http://` multipart-MJPEG stream, preserve aspect ratio while center-cropping frames to cover the full 432x300 preview, and show connection state. | approved |
| CAM-REQ-07 | Only one camera stream may be active; opening, leaving, or deleting a camera tile shall stop and release the prior stream. | approved |
| CAM-REQ-08 | Network and JPEG work shall not block LVGL; the viewer shall retain only the newest completed frame and shall not copy or redraw an unchanged revision. | approved |
| CAM-REQ-09 | The viewer shall reconnect after stream/Wi-Fi interruption while active and inhibit display sleep during an active viewing session. | approved |
| CAM-REQ-10 | Camera configuration and credentials shall remain device-local and shall not be published to the MQTT hub outbox. | approved |
| CAM-REQ-11 | Removing a camera from the Home launcher shall first ask for confirmation in the themed DeskDECK dialog: a full-screen dimming scrim behind a centered card holding a lime camera icon, a title, muted body text, and a two-column footer with a Cancel outline action and a lime Remove primary action. It shall not use a stock LVGL message box, and cancelling, confirming, or dismissing it shall leave no overlay behind that blocks or greys the Home screen. | approved |

## Acceptance criteria

1. A valid saved camera remains a Home launcher tile after restart and can be opened.
2. A reachable selected stream shows successive, undistorted, fitted frames.
3. The library and viewer remain navigable during connection, failure, and
   retry states.
4. Switching/deleting the active camera releases its session before another
   stream starts.
5. Relevant simulator tests pass; Pi/MotionEye interoperability is reported
   separately from simulator results.
6. Camera setup reuses the DeskDECK field and keyboard treatment shared with the
   Wi-Fi password field: same field style, same keyboard style, and a caret only
   in the focused field. Test connection and Save camera form a side-by-side
   secondary/primary action row with readable test feedback above it.
7. Removing a camera asks for confirmation in the themed dark/lime dialog with
   Cancel and a lime Remove, and the Home screen remains fully usable after
   cancelling or removing.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-16 | CAM-001 | Approved initial camera-object and MJPEG viewer requirements. | User-approved design gate. | User conversation |
| 2026-11-16 | CAM-001-NAV-01 | Replaced the All cameras library with optional flat Home launcher tiles. | User chose flat navigation. | User conversation |
| 2026-11-17 | CAM-001-DEFAULT-01 | Prefilled the known local MotionEye endpoint in Add Camera. | Avoid retyping the same camera connection values. | User conversation |
| 2026-11-17 | CAM-001-COVER-01 | Changed the live preview to centered cover and reduced redundant frame work. | Fill the camera panel and improve playback smoothness for a 640x480 MotionEye stream. | User-approved local Figma preview |
| 2026-11-18 | CAM-001-THEME-01 | Drafted themed camera keyboard and secondary/primary Test/Save action hierarchy. | Align camera setup with the current DeskDECK visual language. | Approved proposal |
| 2026-11-18 | CAM-001-THEME-02 | Unified camera and Wi-Fi fields/keyboard/caret on shared helpers and replaced the stock remove-camera message box with the themed confirmation dialog. | Keep every product control on the shared design language and stop the stock dialog backdrop from greying and blocking Home. | User-approved local Figma preview |
