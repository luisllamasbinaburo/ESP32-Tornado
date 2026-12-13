# ESP32-Tornado

A swirling particle tornado with a moving funnel and a ground-level dust cloud on ESP32 and M5Stack.

<p align="center"><img src="docs/images/demo.gif" width="275" alt="A winding funnel behind a fence with airborne debris"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Gesture | Action |
|---|---|
| Tap A | Trigger a gust that widens the funnel |
| Hold A | Pause or resume the animation |
| Tap B | Cycle the three palettes |

The first automatic event starts after two seconds. It repeats every eight seconds by default. Tapping A restarts the event and resets the countdown. You can change palettes while paused.

![Storm blue, sand and violet](docs/images/themes.png)

## How it works

The funnel follows a moving centreline and narrows towards the ground. A shaded mist layer gives it depth. The renderer projects 2,400 particles travelling along helical paths, hiding those behind the dense part of the funnel. Depth changes the size and brightness of each particle. Another 440 dust particles circle the base, with a stationary fence in the foreground.

| Steady wind | Gust |
|---|---|
| ![Resting scene](docs/images/scene.png) | ![Trigger a gust that widens the funnel](docs/images/peak.png) |

The ESP32 generates every frame in C++. A 135 × 240 RGB565 canvas uses 64,800 bytes. Two eight-row DMA strips let the sketch prepare one strip while the display receives the other.

## Hardware and setup

| Board | Portrait output |
|---|---|
| M5StickC Plus | Native 135 × 240 |
| M5Stack Core2 | 180 × 320 centred on 240 × 320 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [Tornado.ino](Tornado/Tornado.ino), select your serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

With Git, Arduino CLI and m5stack:esp32 2.0.8 installed, these commands compile a fresh checkout with local library copies.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified Tornado
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified Tornado
~~~

Physical display timing and button behaviour still need testing on a device.

## Configuration

Edit [Config.h](Tornado/Config.h) and rebuild. Set Automatic to false for manual events only. IntervalMs controls the period in milliseconds, with a default of 8000. Brightness controls the backlight. MinFrameMs defaults to 25, which caps refresh at 40 FPS.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
Tornado/
├── Tornado.ino    Display, DMA, buttons and serial output
├── Config.h          Shared settings
└── Scene.h / .cpp    Animation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) by [Luis Llamas](https://www.luisllamas.es).
