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
- **Shared field and keyboard helpers:** camera fields and the Wi-Fi password
  field are styled only through `ui_style_textarea(ta)` in
  `components/ui/src/ui_theme.c` (43px height, 14px radius, `COL_CARD` fill,
  `COL_LINE` outline, muted placeholder), and both keyboards through
  `ui_style_keyboard(kb)` (`COL_BG` surface, `COL_LINE` top rule, `COL_CARD`
  keys). Screens no longer apply local field styles. The caret is drawn only by
  the focused field: the cursor part keeps a zero-width border normally and
  renders a 2px `COL_INK` left border under `LV_STATE_FOCUSED`, so unfocused
  fields never paint a caret. Camera setup groups each uppercase muted label
  with its field in one container (6px inner gap) and spaces those groups 11px
  apart, matching the Figma form.
- **Home remove-camera dialog:** `components/ui/src/scr_home.c` builds the
  confirmation overlay directly on `lv_layer_top()` as scrim > card > content:
  a full-screen dimming scrim (dark `0x11120F` at ~72% opacity) that closes
  on click, a centered `COL_CARD` card with 22px radius and a `COL_LINE` 1px
  border, a rounded `COL_ICON_BG` tile holding a lime camera icon, a Space
  Grotesk title, muted body text, and a two-column footer with Cancel
  (`ui_style_outline_button`) and Remove (`ui_style_primary_button`). Cancel,
  Remove, and scrim dismissal all delete the whole scrim subtree through one
  asynchronous teardown helper. A stock `lv_msgbox` is deliberately not used,
  because its top-layer backdrop survived deletion and left Home greyed out and
  unresponsive.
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
   test; failed test requires explicit confirmation before saving. Every camera
   field uses `ui_style_textarea` and the shared `ui_style_keyboard` overlay, so
   camera setup and Wi-Fi password entry look identical. Field focus opens the
   keyboard and shows the caret in that field only; Ready/Cancel hides both and
   restores the setup actions. Test feedback is rendered immediately above the
   Test/Save row.
2. Selecting a camera stops any active worker, starts one worker with the saved
   configuration, and acquires the viewer sleep-inhibit lease.
3. The worker receives multipart JPEG frames, center-crops and resamples each
   complete supported frame directly to 432x300 RGB888, and atomically replaces
   the latest frame rather than queuing stale frames.
4. The LVGL viewer polls state/latest frame and copies/paints only a changed
   revision, without connecting, decoding, or scaling in callbacks.
5. Exit, switch, or delete stops the worker, releases all its frame resources,
   and releases sleep inhibition when no viewer remains active.
6. Removing a camera tile opens the themed confirmation dialog on the top layer.
   Cancel, Remove, or a scrim tap closes it; Remove deletes the object, syncs,
   and rebuilds the launcher, and the teardown deletes the entire scrim subtree
   so no backdrop remains over Home.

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
| CAM-REQ-03, CAM-REQ-04, CAM-REQ-05 | Home Add/setup flow, launcher tile, shared `ui_style_textarea`/`ui_style_keyboard` field and keyboard treatment with a focus-scoped caret, validation, masking, feedback, and secondary/primary action row |
| CAM-REQ-06 | HTTP multipart worker and centered native-size cover viewer |
| CAM-REQ-07, CAM-REQ-08 | Single-worker lifecycle and latest-frame handoff |
| CAM-REQ-09 | Retry state machine and screen sleep-inhibit lease |
| CAM-REQ-10 | Local-only camera API and hub-outbox exclusion |
| CAM-REQ-11 | Themed remove-camera confirmation dialog built directly in `scr_home.c` on top of the shared button helpers, with no stock `lv_msgbox` |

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
- Camera fields, the Wi-Fi password field, and both keyboards were routed through
  `ui_style_textarea`/`ui_style_keyboard` instead of per-screen style calls so the
  two entry flows cannot drift. The caret was scoped to `LV_STATE_FOCUSED` so an
  unfocused field never paints a caret the user could mistake for an insertion
  point.
- The remove-camera confirmation was hand-built in `scr_home.c` with the shared
  card/button helpers instead of `lv_msgbox`, because the stock message box is
  off-language for the product and its backdrop was not torn down with the box,
  leaving Home dimmed and non-interactive.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-16 | CAM-001 | Approved initial architecture. | User-approved design gate. | `spec.md` |
| 2026-11-16 | CAM-001-NAV-01 | Replaced library navigation with flat Home tiles. | User-approved navigation revision. | `spec.md` |
| 2026-11-17 | CAM-001-COVER-01 | Added native-size centered cover output and revision-aware display handoff. | User-approved filled preview and smoother playback. | `spec.md` |
| 2026-11-18 | CAM-001-THEME-01 | Drafted shared keyboard styling and secondary/primary Test/Save action row. | Accepted CAM-REQ-04 and CAM-REQ-05 visual requirements. | `spec.md` |
| 2026-11-18 | CAM-001-THEME-02 | Moved camera/Wi-Fi fields and keyboards onto shared `ui_style_textarea`/`ui_style_keyboard`, focus-scoped the caret, and replaced the stock remove-camera message box with the themed scrim/card dialog in `scr_home.c`. | Keep setup on the shared design language and remove the stale top-layer backdrop bug. | `spec.md`; user-approved local Figma preview (`.confirm-scrim`/`.confirm-card`) |
