# Wi-Fi settings

## Feature ID

WIFI-001

## Slug

`wifi-settings`

## Status

approved

**Acceptance:** Spec accepted 2026-11-20.

## Purpose

Let the user join Wi-Fi from a scan list like a phone, reuse up to four saved
logins, forget a network when the password changes, and auto-join after boot
from those logins.

## Scope

### In scope

- Scan list UI; tap to join.
- Password only if that SSID has no saved login.
- Forget a saved or connected network.
- At most 4 saved SSID+password slots; a new successful connect overwrites
  the oldest.
- Boot reconnect using those candidates (last successful first, then others
  in range).
- One STA association at a time.
- Credentials on-device only.

### Out of scope

- Associating with more than one AP at a time.
- A second Saved list on screen.
- Enterprise/802.1X, WPS, hotspot AP mode.
- A separate hidden-SSID flow.
- Publishing passwords to the MQTT hub.

## Assumptions

- Open networks (no password) join on tap with no password sheet.
- Forget of the active network disconnects it.

## Constraints

- Shared Figma tokens and helpers (`COL_CARD`, `COL_LINE`, `COL_LIME`,
  shared keyboard, fields, and dialogs).
- Firmware UI source changes only after the Figma Wi-Fi screen is updated
  and explicitly approved.
- Simulator tests use `./sim/run.ps1 -Test`.

## Inputs and outputs

User input is Scan, a tap on an in-range SSID, an optional password, and
long-press Forget on a network card. Output is STA connection state
(disconnected, connecting, connected, auth fail, fail) and the current SSID.
Persistent output is up to four logins plus which SSID last connected
successfully.

## Error handling

Auth failure and join failure must be visible on the list or current-network
card without blocking navigation. A forgotten network must not be used for
the next boot reconnect.

## Requirements

| ID | Statement | Status |
|---|---|---|
| WIFI-REQ-01 | Wi-Fi settings shall present a single list of in-range networks after the user starts Scan. | approved |
| WIFI-REQ-02 | Tapping a network with no saved login shall ask for a password (if required) and then connect. | approved |
| WIFI-REQ-03 | Tapping a network that has a saved login shall connect with that login and shall not ask for a password. | approved |
| WIFI-REQ-04 | The user shall be able to Forget a saved or connected network from a long-press setup popup on that network card, without a second confirm, so a new password can be entered. | approved |
| WIFI-REQ-05 | DeskDECK shall remember at most 4 logins (SSID + password). A new successful connect shall store that login and, if 4 exist, overwrite the oldest. | approved |
| WIFI-REQ-06 | After boot, DeskDECK shall try to connect using saved logins: last successful SSID if in range, else another saved SSID that is in range. At most one AP at a time. If none are in range, it shall stay disconnected until the user scans and picks. | approved |
| WIFI-REQ-07 | Wi-Fi credentials shall stay on-device and shall not be published to the MQTT hub. | approved |
| WIFI-REQ-08 | The Wi-Fi settings list, password sheet, and network setup popup shall use the shared DeskDECK visual language (cards, lime primary, outline secondary, shared keyboard/fields). | approved |

## Acceptance criteria

- Scan shows one in-range list; tap joins; password only if that SSID is
  unknown (and the AP requires one).
- Long-press a network card opens setup; Forget runs immediately and the
  next tap asks for a password if the AP is secured.
- A 5th successful connect drops the oldest of 4.
- Boot tries saved candidates one at a time; never two associations.
- No firmware UI until Figma for this screen is approved.

## History

| Date | Change ID | Summary | Reason | Reference |
|---|---|---|---|---|
| 2026-11-20 | WIFI-SPEC-01 | Initial spec WIFI-REQ-01..08 | User accepted scan-list + 4-slot rotate + boot candidates | chat |
| 2026-11-20 | WIFI-SPEC-02 | WIFI-REQ-04/08 long-press setup; Forget has no second confirm | User accepted Figma popup | chat |
