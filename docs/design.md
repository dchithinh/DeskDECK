# DeskDECK design

> [!TIP]
> **Interactive Diagram Viewer**: Open [diagram_viewer.html](diagram_viewer.html) in any browser for full-screen, mouse drag-to-pan, and scroll-wheel zoom across all diagrams.

The **backend owns object types**. The type is the **key**: schema, default attributes, and allowed commands.

The **UI does not invent ids or attribute layouts**. It passes a **type**. The backend parses that type, allocates an **id**, fills **default attributes**, and **inserts a row** in the database. That row is the object the UI talks to after that.

## Layers

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 80, "rankSpacing": 140, "padding": 28, "htmlLabels": true}}}%%
flowchart LR
    subgraph UI["UI"]
        direction TB
        INPUT["Touch"]
        STATUS["Status bar"]
        SCREEN["Active screen"]
    end

    subgraph Backend["Backend"]
        direction TB
        TYPES["Type catalog"]
        API["Create / get / action"]
        DB[("Object database")]
        TIME["Time tick"]
    end

    subgraph Outside["Hardware / network"]
        direction TB
        HW["Hardware"]
        NET["MQTT / hub"]
    end

    SCREEN -->|create type| API
    INPUT -->|action id| API
        TIME -->|patch snapshot + ids| API
    HW -->|ingest id| API
    NET -->|ingest id| API
    TYPES --> API
    API -->|locked write| DB
    DB -->|locked copy| STATUS
    DB -->|locked copy| SCREEN
    DB -->|read| NET
```

UI never talks to MQTT, GPIO, or I2C. Hardware and network never talk to widgets.

## Type catalog (backend only)

Types are defined **in the backend**. The UI cannot add a type; it can only **request** one that already exists.

Each type record:

| Field | Role |
|--------|------|
| `type` | Key (`light`, `fan`, `climate`, `player`, `focus`, …) |
| Attribute schema | Names and defaults (`on`, `brightness_pct`, …) |
| Actions | Named gestures the UI may send (`set_on`, `set_speed`, …) |

**Supported (initial)**

| Type | Attributes | Actions (touch) |
|------|------------|-----------------|
| `light` | `on`, `brightness_pct` | `set_on`, `set_brightness` |
| `fan` | `on`, `speed`, `wing` | `set_on`, `set_speed`, `set_wing` |
| `climate` | `temp_c`, `target_c` | `nudge_target`, `set_target` |
| `player` | `playing`, `track`, `artist`, `pos_s`, `len_s` | `toggle_play`, `skip` |
| `focus` | `remain_s`, `len_s`, `run` | `set_minutes`, `toggle_run`, `pause`, `skip` |
| `weather` | `temp_c`, `condition` | none (ingest only) |
| `settings` | `backlight_pct` | `set_backlight`, evening |

Create with an unknown `type` → **unsupported**. Do not guess a schema.

A new **kind of thing** (cover, switch) is a new catalog entry in the backend. Then UI may create instances of it.

## Instance (row in the database)

When create succeeds, the backend stores one object:

| Field | Who sets it |
|--------|----------------|
| `type` | From the create request (must be in the catalog) |
| `id` | **Assigned by backend** (unique among instances) |
| `attributes` | **Filled by backend** from that type’s defaults (then patched) |
| `name` | Optional label; UI may pass a name, backend stores it |

The live database is the **list of instances**, plus `seq` (revision of the whole picture).

`seq`: each UI viewer remembers the last version it painted. Paint if `seq` changed. Not one shared dirty bool.

## Create (UI → backend)

When the UI builds a control (tile, card, screen widget) it asks the backend to **create the matching object**:

```text
UI:     create(type = light, name = "Desk light")
Backend:
  type not in catalog → unsupported
  else:
    id = new unique id
    attributes = defaults for light
    insert row
    seq++
    return { type, id, attributes }
```

UI **keeps the `id`** on that widget. It does not invent attribute fields.

**Second light**

```text
create(type = light, name = "Shelf")  →  id = 2 (or "light_2")
```

Same type key, different instance, different attributes (`on` independent of the first light).

The **database** (snapshot) is the unit: `seq`, clock, greeting, Wi‑Fi, battery, plus the object list. The hub talks to this device, not to a special root object.

**Settings** is a normal object (`create(type = settings)`), same as a light. It only owns backlight (and evening, which also dims lights). Clock / Wi‑Fi / battery are snapshot fields, not settings attributes.

## After create: get, action, ingest

Callers never write the live list themselves.

- **Get** — locked copy of all instances, or one instance by `id`.
- **Action** — UI touch: `id` + **action id** + args + source `user`. Backend looks up the instance, checks that action exists on that **type**, applies it to attributes, `seq++`. Unknown id, unknown action, or args that do not match the type → reject.
- **Ingest** — HW / MQTT / timer: `id` + partial attributes + source. Same merge rules; not a user gesture.
- **Destroy** (optional) — remove instance when the UI object is torn down, if it is not shared.

Touch always sends an **action**, not a bag of random fields. The type catalog is what wires “this button” to “these attributes.”

### Type and action are ids, not parsed strings

UI and backend share the catalog as **integers / enums** (the keys). The UI does **not** send `"set_speed"` for the firmware to `strcmp`. The backend does **not** parse free text.

| In firmware | Form |
|-------------|------|
| Type | `DECK_TYPE_FAN` (enum) |
| Action | `DECK_ACT_SET_SPEED` (enum) |
| Args | Small typed payload (`u8` speed, `bool` on, …) |

```text
UI:     action(id, DECK_ACT_SET_SPEED, speed=2)
Backend: switch (type) / table[type][action] → apply
         unknown action for that type → unsupported
```

Names like `set_speed` in this doc are **labels for humans**. In C they are catalog constants.

**MQTT later** is the only place strings appear (`"speed": 2` in JSON). **Net** maps JSON → enum + args, then calls the same action/ingest API. UI never parses MQTT; backend never parses UI strings.

Source: user action may be published to MQTT; MQTT ingest is not published back.

## Touch → action (wiring)

The UI does **not** poke `speed` / `wing` by name unless that control is bound to an **action** on that type.

**1. Create** — fan card asks `create(type = fan)` → backend returns `id` (e.g. `3`). The card stores `id`.

**2. Card layout is per type** — a fan card has one widget per action (not one blob for the whole object):

| Widget | Gesture | Call |
|--------|---------|------|
| Power | tap | `action(id, DECK_ACT_SET_ON, on)` |
| Speed | tap / slider | `action(id, DECK_ACT_SET_SPEED, 2)` |
| Wing | tap | `action(id, DECK_ACT_SET_WING, swing)` |

A light card has different widgets (`set_on`, `set_brightness`). Same `id` rule; different **type** → different actions.

**3. Backend**

```text
action(id, set_speed, { speed: 2 })
  instance = find(id)           missing → fail
  type = instance.type          fan
  catalog[fan] has set_speed?   no → unsupported
  speed allowed for fan?        no → reject
  attributes.speed = 2
  seq++
```

The UI does not need to know how `set_speed` is stored beyond the args the catalog allows. Adding `wing` means: add attribute + action on type `fan`, add one widget on the fan card that calls `set_wing`. Other types unchanged.

**4. Paint** — `get(id)` (or full snapshot). Power/speed/wing widgets read **attributes**. One paint function per card type.

**5. Example (fan tap)**

```text
tap speed
  → action(fan_id, set_speed, { speed: 2 })
  → attributes.speed = 2, seq++
  → paint fan card from get
  → (later) MQTT publish that id
```

A **second fan** is another `id`, same fan card code, same actions. Widgets are bound to **their** `id`.

## Writers

| Who | Call | Example |
|-----|------|---------|
| UI (layout) | create(`type`) | Home builds Desk light tile |
| UI (tap) | action(`id`, name, args) | Fan `set_speed` |
| Time tick | snapshot + objects | Clock on snapshot; focus / player on their ids |
| Hardware | snapshot / `id` | Battery on snapshot; indoor temp on climate |
| MQTT | patch(`id`) | Hub says that light off |

Time tick is backend. UI timer only paints.

## Lock

One lock on the instance list. Get must not see a torn mix of two creates/patches.

Hold it only to insert/merge RAM and bump `seq`. **No** GPIO, **No** MQTT under the lock.

Slow hub/GPIO runs **after** unlock. A fan tap must not wait on light I/O.

## Tap and paint (Synchronous update & immediate poll)

When a user taps a control on the screen, the UI does **not** invent state or wait for a background timer. The flow is strictly synchronous inside the UI task context:

1. **User Gesture**: Touch event handler runs on the UI task (e.g. `on_light()`).
2. **Synchronous RAM Action**: Calls `deck_action(id, act, arg)`.
   - Acquires `db_lock()`.
   - Modifies `s_objs[id].attr` directly in RAM (< 1 µs).
   - Increments object revision `o->seq++` and global database revision `s_seq++` (`bump()`).
   - (Optional) Pushes an outbound notification to `hub_outbox_queue` or `deck_sync`.
   - Releases `db_lock()`.
   - Returns `true` synchronously to the caller.
3. **Immediate Poll**: On the very next instruction, the handler calls the screen's poll function (e.g. `poll_room()`).
   - `poll_room()` checks `seq = deck_seq()`.
   - Since `seq` was just bumped in step 2, `seq != s_seq`.
   - It fetches the **brand-new attributes** via `deck_get_obj(id, &out)`.
   - Updates LVGL widget properties (colors, text, toggle states).
4. **Instant Render**: LVGL renders the updated frame in the current display refresh cycle.

```mermaid
sequenceDiagram
    autonumber
    actor User as "User Touch"
    participant LVGL as "LVGL Framework"
    participant Screen as "Screen Handler (on_light)"
    participant Deck as "Backend (deck_action)"
    participant DB as "In-Memory RAM (s_objs)"
    participant Outbox as "hub_outbox_queue"

    User->>LVGL: Taps Light Card on screen
    LVGL->>Screen: on_light(event) callback

    rect rgb(34, 48, 73)
        Note over Screen,DB: 1. Synchronous Action (< 1 microsecond)
        Screen->>Deck: deck_action(id_light, DECK_ACT_TOGGLE_ON)
        Deck->>Deck: db_lock()
        Deck->>DB: o->attr.light.on = !o->attr.light.on (RAM write)
        Deck->>DB: o->seq++ and bump() (revision incremented)
        opt Network Enabled
            Deck->>Outbox: xQueueSend(outbox_job)
        end
        Deck->>Deck: db_unlock()
        Deck-->>Screen: returns true (RAM already updated!)
    end

    rect rgb(28, 55, 45)
        Note over Screen,DB: 2. Immediate Poll on Next Line (< 1 microsecond)
        Screen->>Screen: poll_room()
        Screen->>Deck: deck_seq()
        Deck-->>Screen: returns new seq (seq != s_seq)
        Screen->>Deck: deck_get_obj(id_light, &light)
        Deck-->>Screen: returns NEW STATE (light.on == true)
        Screen->>LVGL: paint_device(on = true)
    end

    LVGL-->>User: Screen renders new state in current display frame
```

### Why the UI never reads stale values
Because `deck_action()` performs the RAM mutation **synchronously before returning**, it is mathematically impossible for the immediate `poll()` call to get stale or old values. The in-memory database is updated before the function call completes.

### Immediate touch vs. 200ms background heartbeat
- **Immediate touch path**: Touch callback -> `deck_action()` -> `poll()` -> painted in the current frame (~16ms).
- **200ms background heartbeat (`ui_timer`)**: A periodic LVGL timer (`lv_timer_create(on_timer, 200, NULL)`) that polls `deck_seq()` for changes that occur *outside* user taps (such as 1-second clock ticks, focus countdowns, or inbound MQTT server updates). On 99% of ticks where `seq == s_seq`, it exits in 1 assembly instruction with zero redraw overhead.

## UI and types

The screen does not define schemas. It only knows which **type** to create for which widget:

| Widget | Create type |
|--------|-------------|
| Desk light tile | `light` |
| Another light tile | `light` (new id) |
| Air flow | `fan` |
| Climate | `climate` |
| Sounds | `player` |
| Focus / timer | `focus` |
| Weather chip | `weather` |
| Status bar | snapshot (clock, wifi, battery) |
| Settings screen | `settings` object (backlight); wifi row reads snapshot |

UI: “I need a `light`.” Backend: type key → id + attributes.

## Server communication & Hub synchronization (`hub_task`)

DeskDECK synchronizes with home automation servers (e.g. Home Assistant, Mosquitto MQTT broker) via an asynchronous, decoupled outbox queue and a dedicated application worker: **`hub_task`** (distinct from ESP-IDF's low-level `esp_netif` and `wifi` tasks).

### Why an Outbox Queue + Dedicated Task

1. **Zero Touch Latency (< 1 µs Enqueue)**: Network I/O over Wi-Fi/MQTT (TLS crypto, TCP handshakes, broker ACKs) can take 20ms to several seconds. The UI task only takes a microsecond to push a compact event struct to `hub_outbox_queue`. The UI paints immediately without waiting for the server.
2. **Echo Loop Prevention**: The backend inspects the event source:
   - `DECK_SRC_USER`: User touched the screen. Updates RAM and pushes to `hub_outbox_queue`.
   - `DECK_SRC_NET`: Server published an update. Patches local RAM and bumps `seq`, but **never re-enqueues back to the server**.
3. **Transport Independence**: The outbox queue carries typed application events (`id`, `type`, `action`, `args`). The `hub_task` is the only component that knows about MQTT topics, JSON formatting, or Home Assistant schemas.
4. **Offline Resilience**: If Wi-Fi is temporarily lost, the UI remains fully responsive. The `hub_task` manages network reconnections and queue retries in the background.

### Architecture

```mermaid
flowchart TD
    subgraph UI ["UI Layer (Core 1)"]
        TOUCH["User Touch / Gesture"]
        PAINT["Render Widgets"]
    end

    subgraph Backend ["Backend: components/deck (Thread-Safe In-Memory DB)"]
        ACT["deck_action() (UI / User Intent)"]
        RAM[("RAM Database\nProtected by s_lock")]
        INGEST["deck_ingest(id, patch) (Server Fact)"]
    end

    subgraph IPC ["FreeRTOS Inter-Task Queue"]
        QUEUE[("hub_outbox_queue\n(Lightweight Action Structs)")]
    end

    subgraph HubWorker ["Dedicated Worker: hub_task (Core 0, Prio 3)"]
        DEQUEUE["xQueueReceive()"]
        SERIALIZE["Format JSON Payload"]
        MQTT_PUB["MQTT Publish: .../set"]
        MQTT_SUB["MQTT Subscribe: .../state"]
    end

    subgraph Server ["Smart Home Server / Hub"]
        BROKER[("MQTT Broker / Home Assistant")]
    end

    %% Outbound (User Tap)
    TOUCH -->|instant action| ACT
    ACT -->|immediate write & seq++| RAM
    RAM -.->|repaint| PAINT
    ACT -->|xQueueSend| QUEUE
    QUEUE -->|dequeue| DEQUEUE
    DEQUEUE --> SERIALIZE
    SERIALIZE --> MQTT_PUB
    MQTT_PUB -->|Wi-Fi / TCP / TLS| BROKER

    %% Inbound (Server Update)
    BROKER -->|Inbound State Msg| MQTT_SUB
    MQTT_SUB -->|parse JSON| INGEST
    INGEST -->|locked write & seq++| RAM
```

### Sequence: User Tap to Server Delivery (Outbound)

```mermaid
sequenceDiagram
    autonumber
    participant UI as "UI / LVGL Task"
    participant Deck as "Backend (deck)"
    participant Queue as "FreeRTOS Outbox Queue"
    participant HubTask as "hub_task (Core 0)"
    participant Broker as "MQTT Broker / Server"

    UI->>Deck: deck_act(light_id, SET_ON, true)
    Deck->>Deck: apply to RAM DB & bump seq
    Deck-->>UI: return true (UI paints state immediately)
    Deck->>Queue: xQueueSend(outbox_job) [< 1 microsecond]

    Note over UI: UI is free! Never waits for network round-trips

    Queue-->>HubTask: xQueueReceive(outbox_job) wakes task
    HubTask->>HubTask: format JSON {"state": "ON"}
    HubTask->>Broker: MQTT publish "desk/{panel}/dev/light/1/set"
    Broker-->>HubTask: PUBACK / 200 OK
```

### Sequence: Inbound Server Update to Screen Repaint (Ingest)

When an external client (e.g. Home Assistant automation or mobile app) changes a device state, the server publishes to the state topic. The panel receives the update and refreshes the display without echoing the change back:

```mermaid
sequenceDiagram
    autonumber
    participant Broker as "MQTT Broker / Server"
    participant HubTask as "hub_task (Core 0)"
    participant Deck as "Backend (deck)"
    participant UI as "UI / LVGL Task (Core 1)"
    participant Widget as "Active Screen Widget"

    Broker->>HubTask: MQTT Inbound: "desk/{panel}/dev/light/1/state" {"on": false}
    HubTask->>HubTask: Parse topic and JSON payload (id=1, on=false)
    HubTask->>Deck: deck_ingest(id=1, patch)
    Deck->>Deck: acquire db_lock()
    Deck->>Deck: merge patch into s_objs[id] attributes
    Deck->>Deck: bump revision (seq++)
    Note over Deck: Ingest is server state -> do NOT push to outbox queue (Echo loop prevented)
    Deck->>Deck: release db_lock()
    Deck-->>HubTask: return true

    Note over UI: UI poll loop checks deck_seq() on display tick (~16-33ms)

    UI->>Deck: deck_get_obj(id=1)
    Deck-->>UI: return updated object (seq changed)
    UI->>Widget: lv_obj_clear_state(btn, LV_STATE_CHECKED)
    Widget-->>UI: Repaint widget with new server state
```

### Topic Conventions

```text
desk/{panel}/dev/{type}/{id}/set    <- Outbound: hub_task publishes user actions
desk/{panel}/dev/{type}/{id}/state  <- Inbound: hub_task receives server updates
```

### Edge cases: Tapping spam, late failures, and rollback guarantees

Because DeskDECK uses an **Optimistic UI (Local-First)** architecture for instant tactile feedback, distributed edge cases are handled through **queue coalescing** and **sequence revision guarding**:

#### 1. Rapid Tapping Spam (Outbox Coalescing)
If a user taps a toggle 5 times in 1 second (ON → OFF → ON → OFF → ON), sending 5 separate Wi-Fi packets would flood the network and cause light strobing.
- **Solution**: The outbox queue uses **keyed coalescing** (one pending slot per device ID).
- When a new action arrives for an object already pending in the queue, it **overwrites** the slot with the latest desired state.
- `hub_task` transmits only **one packet** representing the user's final intent (`ON`).

#### 2. Late Server Failure after a Newer User Tap (Stale Rollback Prevention)
If a user taps ON (`seq = 10`), changes their mind 300ms later and taps OFF (`seq = 11`), and then the Hub replies late failing request #10:

```mermaid
sequenceDiagram
    autonumber
    actor User as "User"
    participant UI as "Screen (UI)"
    participant Deck as "Backend (RAM)"
    participant Hub as "Hub / Server"

    User->>UI: Tap 1: Turn ON (t=0ms)
    UI->>Deck: deck_action() -> on=true, seq = 10
    UI-->>User: Screen shows ON immediately
    Deck->>Hub: MQTT publish: light/1/set {"on": true, "req_seq": 10}

    Note over User,Hub: User changes their mind 300ms later

    User->>UI: Tap 2: Turn OFF (t=300ms)
    UI->>Deck: deck_action() -> on=false, seq = 11
    UI-->>User: Screen shows OFF immediately
    Deck->>Hub: MQTT publish: light/1/set {"on": false, "req_seq": 11}

    Note over Hub: Hub is slow and fails request #10 at t=800ms

    Hub->>Deck: Inbound failure for req_seq = 10
    Deck->>Deck: Check: req_seq (10) < current_seq (11)?
    Note over Deck: Stale failure detected! Discard failure.
    Deck-->>UI: No change! Screen stays OFF (respects newest Tap 2)
```

- **Rule**:
  - If `req_seq < current_seq`: The user already moved on to a newer action. The old failure is **stale** and discarded.
  - If `req_seq == current_seq`: The failure applies to the user's latest action. The backend rolls back to the actual state via `deck_ingest()`.

#### 3. Summary of Edge Case Behavior

| Edge Case | Problem | DeskDECK Guarantee |
|---|---|---|
| **Rapid button spamming** | Flooding network with contradictory commands | **Queue coalescing**: Only the latest desired state is sent |
| **Late Hub failure after newer tap** | Old failure overwriting newer user intent | **Sequence revision guard**: Stale `req_seq` responses are ignored |
| **Hub failure with no newer tap** | Device offline or command rejected | **Ingest rollback**: Reverts RAM to server truth on next tick with optional error badge |
| **Local settings changes** | Screen brightness, sleep timeout | **Purely local**: Owned by DeskDECK, never depends on Hub ACKs |

## System task map & execution contexts

DeskDECK strictly separates execution contexts so that no slow I/O (flash, network, timers) blocks screen animations:

| Task Name | Created by | Core | Priority | Stack | Role |
|---|---|:---:|:---:|:---:|---|
| **`gui`** | `board_display_start()` | Core 1 | 5 (High) | ~8 KB | LVGL rendering loop, touch gesture events. Calls `deck_act()` on tap. |
| **`esp_timer`** | ESP-IDF kernel | Core 0 | High | ~4 KB | Periodic 1s timer that calls `tick_locked()` to update clock and timers. |
| **`deck_sync`** | `deck_init()` | Core 0 | 1 (Low) | ~2.5 KB | Background storage worker. Waits on task notification to save dirty settings to SD Card / NVS. |
| **`hub_task`** | Network init | Core 0 | 3 (Med) | ~4 KB | Dequeues user actions from outbox queue and publishes to MQTT / Home Assistant. |
| **`tiT` / `wifi`** | ESP-IDF kernel | Core 0 | Varies | Kernel | Underlying lwIP TCP/IP stack and 802.11 Wi-Fi radio drivers. |
| **Simulator** | Host process | N/A | Normal | Default | Host threads mimicking UI render loop, timer queue, and worker threads. |

> [!NOTE]
> The **Backend (`components/deck`) is not a separate task**. It is a thread-safe in-memory database library protected by a mutex (`s_lock`). It executes in the context of whichever task calls it (`gui` on touch, `esp_timer` on clock tick, `hub_task` on server ingest), minimizing context-switch overhead while keeping lock hold times under 2 microseconds.

## What this replaces

- Flat snapshot: one `lights`, one `fan`.
- UI inventing ids or attribute structs.
- Config lists that duplicate the type catalog.
- `TOGGLE_LIGHTS` with no instance; UI writing attributes that are not an action.
- Unknown types silently stored.
- I/O inside the database lock.

## Settings persistence

Settings must persist across reboots without violating layer boundaries or wearing down NOR flash.

### Scope

Only user-configured preferences persist. Dynamic telemetry and hardware state are excluded:

| Section | Field | Persisted | Rationale |
|---|---|:---:|---|
| **Display** | `display.backlight_pct` | Yes | Restores preferred screen brightness on boot |
| **Sleep** | `sleep.min` | Yes | Screen timeout preference (Never, 2m, 5m, 10m, 30m) |
| | `sleep.night_dim` | Yes | Auto-dim toggle preference |
| **Wi-Fi** | `wifi.ssid`, `password` | Yes | Allows auto-reconnect on boot without re-entering credentials |
| | `wifi.auto_connect` | Yes | Enable/disable auto-joining known network on boot |
| **Clock** | `time.hour`, `minute`, `greeting` | No | Restored from RTC / NTP / hardware clock (`hw_clock_get`) |
| **Battery** | `battery.pct` | No | Real-time hardware telemetry from `hal_env` |
| **Status** | `wifi.state`, `wifi.aps` | No | Dynamic runtime connection status and scan cache |

### Architecture

The UI never talks to flash, SD cards, or files. The Backend (`deck`) performs immediate in-memory updates and asynchronously signals a **dedicated storage synchronization task** (`deck_sync`) via FreeRTOS task notifications. 

The storage layer provides a **pluggable driver abstraction** (`hw_storage`), allowing the device to persist settings to an **SD Card** (ideal for testing with zero internal flash wear), **NVS Flash** (production internal storage), or the **Host Filesystem** (PC simulator) without altering any application code:

```mermaid
flowchart LR
    subgraph UI ["UI Layer (Core 1, Prio 5)"]
        TOUCH["Touch / Gesture"]
        SCREEN["Screens & Widgets"]
    end

    subgraph Backend ["Backend (deck)"]
        direction TB
        ACT["deck_act()"]
        RAM[("In-Memory DB")]
        NOTIFY["xTaskNotifyGive()"]
    end

    subgraph Worker ["Dedicated Worker (Core 0, Prio 1)"]
        direction TB
        TASK["deck_sync task"]
        DEBOUNCE["ulTaskNotifyTake(1000ms)"]
        SNAP["Locked snapshot copy"]
    end

    subgraph HAL ["Storage Abstraction (hw_storage)"]
        direction TB
        PORT["Unified API: load() / save()"]
        ROUTER{"Driver Router\n(SD Card / NVS / Host)"}
    end

    subgraph Drivers ["Pluggable Storage Drivers"]
        direction TB
        DRV_SD[("SD Card (FATFS / VFS)\nTesting & Zero Flash Wear")]
        DRV_NVS[("ESP32 NVS Flash\nInternal Production")]
        DRV_HOST[("Host Filesystem\nPC Simulator")]
    end

    TOUCH -->|actions| ACT
    ACT -->|immediate write| RAM
    RAM -->|read / paint| SCREEN
    ACT -->|notify dirty| NOTIFY
    NOTIFY -.->|FreeRTOS signal| TASK
    TASK --> DEBOUNCE
    DEBOUNCE -->|timeout| SNAP
    SNAP -->|save payload| PORT
    PORT --> ROUTER
    ROUTER -->|SD detected / test mode| DRV_SD
    ROUTER -->|fallback / production| DRV_NVS
    ROUTER -->|simulator build| DRV_HOST
```

### Pluggable storage abstraction

The storage subsystem (`hw_storage`) decouples the application from the underlying physical medium behind an abstract interface:

- **SD Card (Current target)**: Used at this stage for persistent storage to protect the ESP32-S3 internal SPI flash from wear during development and testing.
- **Future backends**: Other media (e.g. internal NVS flash, cloud sync) can be plugged in later under the exact same abstraction without modifying the backend or UI.
- **Simulator**: Persists to the host filesystem for local testing.

### Storage Formats: Flexible Dual-Format Support (JSON & Binary)

DeskDECK supports both human-readable **JSON** and an ultra-compact **Binary struct with CRC32**, switchable at build time via the `DECK_STORAGE_FORMAT_JSON` flag:

```cmake
# In CMakeLists.txt (or pass -DDECK_STORAGE_FORMAT_JSON=0/1 to cmake):
set(DECK_STORAGE_FORMAT_JSON 1)  # 1 = JSON (testing/debug), 0 = Binary (production)
```

| Feature | JSON Format (`DECK_STORAGE_FORMAT_JSON=1`) | Binary Format (`DECK_STORAGE_FORMAT_JSON=0`) |
|---|---|---|
| **File Name** | `deskdeck.json` (or `deskdeck_sim.json`) | `deskdeck.cfg` (or `deskdeck_sim.cfg`) |
| **Payload Size** | ~180 – 250 bytes | Exact 112 bytes |
| **Integrity Check**| Schema parser validation | Hardware CRC32 checksum |
| **Human Editable**| Yes (Notepad, VS Code, SD card reader) | No (packed binary struct) |
| **Primary Use** | Development, testing, SD card configuration | Production internal flash / NVS, ultra-fast I/O |

#### 1. Unified JSON Schema (Settings + Objects Array)

Instead of categorizing widgets into arbitrary screens, DeskDECK models every item as an object in the `"objects"` table. The UI screens simply query and render these objects based on their `room`, `type`, or `pinned` status:

```json
{
  "version": 1,
  "settings": {
    "backlight_pct": 80,
    "sleep_minutes": 5,
    "night_dim": true,
    "wifi_ssid": "HomeNetwork",
    "wifi_pass": "MySecretPassword",
    "wifi_autoconnect": true
  },
  "objects": [
    {
      "id": 1,
      "type": "light",
      "name": "Desk light",
      "room": "Office",
      "pinned": true,
      "attr": { "on": false, "brightness": 80 }
    },
    {
      "id": 2,
      "type": "fan",
      "name": "Air flow",
      "room": "Office",
      "pinned": true,
      "attr": { "on": false, "speed": 1, "wing": 0 }
    },
    {
      "id": 3,
      "type": "climate",
      "name": "Climate",
      "room": "Office",
      "pinned": true,
      "attr": { "temp_c": 24, "target_c": 22 }
    },
    {
      "id": 4,
      "type": "focus",
      "name": "Focus",
      "room": "",
      "pinned": false,
      "attr": { "duration_s": 1500, "remain_s": 1500 }
    },
    {
      "id": 5,
      "type": "player",
      "name": "Sounds",
      "room": "",
      "pinned": false,
      "attr": { "playing": false }
    }
  ]
}
```

#### 2. Compact Binary Struct Layout (112 bytes)
```c
typedef struct __attribute__((packed)) {
    uint32_t magic;           // 0x4445434B ("DECK")
    uint16_t version;         // Config schema version (1)
    uint8_t  backlight_pct;   // 0 - 100
    uint8_t  sleep_min;       // Timeout in minutes
    uint8_t  night_dim;       // 0 or 1
    uint8_t  wifi_auto;       // 0 or 1
    char     wifi_ssid[32];   // SSID string
    char     wifi_pass[64];   // WPA2 passphrase
    uint32_t crc32;           // CRC32 checksum of previous fields
} hw_persisted_settings_t;
```

#### 3. Automatic Cross-Format Fallback
Both storage drivers (`hal.c` on ESP32-S3 and `hw_host.c` on simulator) implement intelligent cross-format fallback:
- If configured for JSON (`DECK_STORAGE_FORMAT_JSON=1`) but no `deskdeck.json` exists on the SD card, the driver attempts to load `deskdeck.cfg` before falling back to defaults.
- Conversely, if configured for Binary (`DECK_STORAGE_FORMAT_JSON=0`) but no `deskdeck.cfg` is found, the driver attempts to parse `deskdeck.json`.
- Zero-dependency custom micro-parser (`hal_storage_json.c`) ensures zero heap allocation overhead during parsing and serializing.

### Sequence 1: Boot & restore

On startup, storage is read before the UI initializes so that peripherals and screens start up with the user's saved preferences:

```mermaid
sequenceDiagram
    autonumber
    participant App as "app_main"
    participant Board as "board / hal"
    participant Deck as "deck (Backend)"
    participant Storage as "hw_storage (Port)"
    participant Medium as "Medium (SD Card / NVS / Host)"
    participant UI as "ui (LVGL)"

    App->>Board: board_init() + hw_init()
    Note over Board: Probes SD card, binds active storage driver
    App->>Deck: deck_init()
    Deck->>Storage: hw_storage_load_settings()
    Storage->>Medium: read stored payload (SD file / NVS keys / Host file)
    Medium-->>Storage: return stored values (or defaults if missing)
    Storage-->>Deck: restored settings payload
    Deck->>Deck: populate settings object attributes
    App->>Board: hw_backlight_set(saved_pct)
    opt Wi-Fi auto-connect enabled
        Deck->>Board: hw_wifi_connect(saved_ssid, saved_pass)
    end
    Deck->>Deck: spawn deck_sync task (waiting on notification)
    App->>UI: ui_init()
    UI->>Deck: deck_get_obj(id_settings)
    Deck-->>UI: return populated object
    UI->>UI: paint restored values
```

### Sequence 2: Change & background sync (Dedicated task)

Continuous gestures (e.g. dragging the brightness slider) update the in-memory database and UI immediately. The dedicated sync task debounces writes and executes slow I/O without blocking the UI:

```mermaid
sequenceDiagram
    autonumber
    participant UI as "UI / LVGL Task"
    participant Deck as "Backend (deck)"
    participant Sync as "Sync Task (deck_sync)"
    participant Storage as "hw_storage (Port)"
    participant Medium as "Medium (SD Card / NVS)"

    UI->>Deck: deck_act(id, SET_BACKLIGHT, pct)
    Deck->>Deck: update in-memory attributes and bump seq
    Deck-->>UI: return true (UI paints immediately)
    Deck->>Sync: xTaskNotifyGive() (non-blocking signal)

    Note over UI,Sync: UI continues rendering without storage I/O lag

    loop Continuous dragging (e.g. brightness slider)
        UI->>Deck: deck_act(id, SET_BACKLIGHT, ...)
        Deck->>Sync: xTaskNotifyGive()
        Sync->>Sync: ulTaskNotifyTake(pdTRUE, 1000ms) resets timer
    end

    Note over Sync: 1000ms inactivity elapsed (no new notifications)
    Sync->>Deck: deck_lock()
    Sync->>Deck: copy settings snapshot
    Sync->>Deck: deck_unlock()
    Note over Deck,Sync: Lock held only for microsecond RAM copy

    Sync->>Storage: hw_storage_save_settings(snapshot)
    Storage->>Medium: write payload (to SD card file or NVS commit)
    Medium-->>Storage: OK
    Storage-->>Sync: write complete (sleeps until next notify)
```

### Write guarantees & safety

1. **Zero UI Jitter**: Flash writes (10ms–80ms) run on a lower-priority background task on Core 0, eliminating frame drops.
2. **Minimal Lock Contention**: `deck_lock` is only held for the microsecond duration required to copy snapshot struct into task-local stack memory.
3. **Atomic Key-Value**: ESP-IDF NVS uses copy-on-write page management; a power failure during a write will not corrupt existing records.
4. **Wear Leveling**: NVS distributes writes across free entries on the dedicated flash partition (`partitions.csv`).
5. **Shutdown / Sleep Flush**: If a sleep timeout or user power-off is triggered, the sync task is signaled to flush immediately without waiting for the debounce timeout.
