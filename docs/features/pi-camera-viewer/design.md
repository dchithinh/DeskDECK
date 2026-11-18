# Design — Pi camera viewer

## Feature ID

CAM-001

## Status

approved

## Architecture overview

`DECK_TYPE_CAMERA` extends the existing backend catalog. Home's existing Add
flow creates camera objects; each pinned object appears as one Home launcher
tile. Opening a tile starts a single worker for that object's HTTP
multipart-MJPEG endpoint. The worker owns network and JPEG work and hands only
the latest renderable frame and status to the LVGL screen.

```text
Home Add form -> deck camera object store -> persistent object JSON
                                      |
                                      v
Selected camera -> stream worker -> latest-frame handoff -> LVGL viewer
```

## Components

- **Deck catalog and storage:** camera type, attributes, create/edit/delete,
  serialization, validation, and device-local persistence.
- **Home/Add/setup UI:** offers Camera as an optional supported object type;
  supplies configuration keyboard, field validation, masked credentials, and
  connection test. Each saved object is a removable Home launcher tile.
  New setup forms prefill host `10.10.30.104`, port `8081`, and path `/`; every
  value remains editable before testing or saving. Camera entry reuses the
  established Wi-Fi dark/lime keyboard treatment. Test connection and Save
  camera share one two-column action row beneath the feedback label: Test uses
  the secondary outline style and Save uses the lime primary style.
- **Camera worker:** composes fixed HTTP endpoint, receives multipart frames,
  decodes JPEG directly into a centered 432x300 cover crop, maintains
  connection state, retries, and owns frame buffers.
- **Viewer screen:** starts/stops the selected worker, displays the latest
  frame without a second scaling transform, exposes state/error text, and holds
  a sleep-inhibit lease.

## Interfaces

- Camera configuration API must use owned, bounded values; it must not retain
  `deck_act_arg_t.s` pointers.
- Stream worker accepts one immutable selected-camera configuration and exposes
  latest frame plus `connecting`, `live`, `reconnecting`, or error state.
- The worker accepts only `http://` host/port/path endpoints and validates the
  multipart response plus baseline JPEG frames.
- Camera object actions do not enqueue MQTT hub jobs.

## Data

Persistent camera data is held per `DECK_TYPE_CAMERA` object: `name`, host/IP,
port, path, username, and password. Runtime connection status, decoder state,
and frame ownership are not persisted. Input lengths are bounded: name uses the
existing display-name capacity; host, path, username, and password have bounded
camera-specific capacities. Passwords are masked by default and excluded from
library/status/error presentation.

## Control flow

1. Home Add > Camera creates a camera object after field validation and a connection
   test; failed test requires explicit confirmation before saving. Field focus
   opens the themed overlay keyboard; Ready/Cancel hides it and restores the
   setup actions. Test feedback is rendered immediately above the Test/Save row.
2. Selecting a camera stops any active worker, starts one worker with the saved
   configuration, and acquires the viewer sleep-inhibit lease.
3. The worker receives multipart JPEG frames, center-crops and resamples each
   complete supported frame directly to 432x300 RGB888, and atomically replaces
   the latest frame rather than queuing stale frames.
4. The LVGL viewer polls state/latest frame and copies/paints only a changed
   revision, without connecting, decoding, or scaling in callbacks.
5. Exit, switch, or delete stops the worker, releases all its frame resources,
   and releases sleep inhibition when no viewer remains active.

## Error handling and recovery

Invalid data or unsupported responses fail before streaming. Connection and
decode failures set visible status and retry with bounded backoff only while the
viewer remains active. Empty configuration prompts setup. Deleting the active
object requires confirmation and stops its worker first.

## Concurrency and resources

There is exactly one active worker/session. It owns bounded frame/decode
resources and replaces stale frames through a synchronized handoff; LVGL reads
only a stable current frame. The implementation defines limits for JPEG size,
dimensions, frame buffers, retry, and freshness during planning/implementation.

## Requirement mapping

| Requirement ID | Design element |
|---|---|
| CAM-REQ-01, CAM-REQ-02 | Deck camera catalog, bounded configuration, and object JSON persistence |
| CAM-REQ-03, CAM-REQ-04, CAM-REQ-05 | Home Add/setup flow, launcher tile, shared themed keyboard, validation, masking, feedback, and secondary/primary action row |
| CAM-REQ-06 | HTTP multipart worker and centered native-size cover viewer |
| CAM-REQ-07, CAM-REQ-08 | Single-worker lifecycle and latest-frame handoff |
| CAM-REQ-09 | Retry state machine and screen sleep-inhibit lease |
| CAM-REQ-10 | Local-only camera API and hub-outbox exclusion |

## Decisions and tradeoffs

- MJPEG over fixed local HTTP was selected over snapshots because monitoring
  needs successive frames, and over RTSP/H.264 because this firmware lacks a
  compatible player/decoder stack.
- Camera objects were selected over a fixed settings record so users can add
  as many launcher tiles as global object capacity permits.
- Flat Home tiles were selected over a permanent Camera library root because
  Camera is an optional supported object type and should not occupy Home until
  the user adds one.
- A single active stream bounds memory and network work while allowing many
  saved camera objects.
- Worker-side native-size cover output was selected over LVGL scaling to avoid
  repeated display transforms and over stretching to preserve proportions.
- Reusing the Wi-Fi keyboard treatment was selected over a camera-only style so
  text entry remains visually consistent. A side-by-side action row was chosen
  over equal full-width buttons to make Save primary and preserve vertical room.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-16 | CAM-001 | Approved initial architecture. | User-approved design gate. | `spec.md` |
| 2026-11-16 | CAM-001-NAV-01 | Replaced library navigation with flat Home tiles. | User-approved navigation revision. | `spec.md` |
| 2026-11-17 | CAM-001-COVER-01 | Added native-size centered cover output and revision-aware display handoff. | User-approved filled preview and smoother playback. | `spec.md` |
| 2026-11-18 | CAM-001-THEME-01 | Drafted shared keyboard styling and secondary/primary Test/Save action row. | Accepted CAM-REQ-04 and CAM-REQ-05 visual requirements. | `spec.md` |
