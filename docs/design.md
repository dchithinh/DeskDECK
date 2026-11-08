# DeskDECK design

The **backend owns object types**. The type is the **key**: schema, default attributes, and allowed commands.

The **UI does not invent ids or attribute layouts**. It passes a **type**. The backend parses that type, allocates an **id**, fills **default attributes**, and **inserts a row** in the database. That row is the object the UI talks to after that.

A second light: UI calls create with `type = light` again. Backend issues a **different id**, same type, own attributes.

Unknown type → **unsupported**. No row, no id.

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

## Tap and paint

1. **Action** on that widget’s `id` (attributes match the tap).
2. Paint from **get** (same paint as the display tick).
3. Return.

On/Off is instance attributes, not button pressed look.

Display tick still paints clock and objects changed without a tap (HW / hub).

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

## MQTT (later)

Net is not a second database. Publish from **get** of that `id`. Inbound JSON → patch that `id` (type already on the row).

```text
desk/{panel}/dev/{type}/{id}/state
desk/{panel}/dev/{type}/{id}/set
```

Outbound queue = MQTT jobs, not cloned objects. UI does not wait for the hub.

## What this replaces

- Flat snapshot: one `lights`, one `fan`.
- UI inventing ids or attribute structs.
- Config lists that duplicate the type catalog.
- `TOGGLE_LIGHTS` with no instance; UI writing attributes that are not an action.
- Unknown types silently stored.
- I/O inside the database lock.
