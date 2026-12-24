# DeskDECK

A desk control panel for the ESP32-S3 with a 4-inch 480x480 touch screen.
It shows the time and the weather, runs a focus timer, and views an IP
camera. The whole interface uses a hand-drawn pirate and sailing theme.

The firmware is written in C with ESP-IDF and LVGL. It also builds as a
desktop program, so the same screens can run and be tested on a PC.

<p align="center">
  <img src="docs/DeskDeckSim.gif"
       alt="A tour of every DeskDECK screen, running in the desktop simulator">
</p>

<p align="center"><em>Every screen above is the real firmware, running on a PC
through the simulator described further down.</em></p>

## What it does

| Screen | What it is for |
| --- | --- |
| Home | Clock, date, weather, and the buttons for everything else |
| Focus | A work timer with breaks. It keeps a history of each day and week |
| Weather | Current weather and a forecast, from the Open-Meteo service |
| Camera | Live view from an IP camera, with buttons to pan and tilt it |
| Settings | Wi-Fi, screen brightness, sleep timeouts, city, panel info |

Other things it does:

- Keeps the time with an on-board clock chip, and corrects it from the
  network when Wi-Fi is up.
- Saves settings and focus history to the SD card, or to internal flash
  when no card is in.
- Makes a short click sound on every touch.

## Not built yet: the device backend

Controlling real devices is **not wired up**. A change to a device is kept
in memory and saved, but nothing leaves the chip. On boot the log says so:

```
HUB: [Mock Transport] Initialized
```

What is already there is the plumbing around it, in
`components/deck/src/deck_hub.c`:

- A `hub_transport_t` interface: `init`, `connect`, `publish`, `disconnect`,
  `status`.
- A job queue with sequence numbers, and a task that sends the jobs.
- `hub_set_transport()`, to drop a real transport in.

The only transport today is a mock. Every call writes a log line and returns
success, and `mock_status()` always reports "connected", so the screen looks
online when it is not.

To make it real, write one `hub_transport_t` and pass it to
`hub_set_transport()`. Nothing in the screens or in the data layer has to
change. The plan is to talk to Home Assistant over its WebSocket API, so one
piece of work covers every device Home Assistant already knows about.

## Hardware

Built for the **Waveshare ESP32-S3-Touch-LCD-4**:

- ESP32-S3 (16 MB flash, 8 MB octal PSRAM, 240 MHz)
- 480x480 RGB screen (ST7701) with a GT911 touch panel
- PCF85063 real-time clock, with its own battery header
- CH32V003 chip that adds extra input and output pins
- Buzzer, micro SD slot, CAN and RS485 ports
- Header for a 3.7 V battery, with charging built in

Two things this board does **not** have, in case you plan around them:

- No motion sensor. The schematic has a QMI8658 at U10, but the part is not
  fitted (the silk screen marks it, and its two capacitors, as "NC").
- No audio chip. The buzzer is a simple on/off pin, so it can click and beep
  but cannot play a tune.

## Build and flash

You need **ESP-IDF v6.1**.

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p <PORT> flash monitor
```

Wi-Fi is set up on the device itself, from the Settings screen. Nothing is
written into the source code.

## Run it on a PC

The same user interface builds as a desktop program, which makes it much
faster to work on the screens. It uses SDL for the window.

```powershell
./sim/run.ps1           # build and open the simulator window
./sim/run.ps1 -Test     # build and run the test programs
```

The tests do not open a window. They build the real screens into an
off-screen buffer and then check them, so they also run on a build server.
There are tests for the screens, for the camera and weather code, for saving
data, for the time sync, and for the touch sound.

## License

The source code is under the MIT license. See `LICENSE`.
