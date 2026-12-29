# ESP32 Fixture Dwell-Time HMI

**Author:** Sivasahoo | **Board:** ESP32-DevKitC V4 (classic ESP32-WROOM-32E)

A tabletop operator display for monitoring minimum fixture hold time. A part-presence contact starts a countdown; a second contact represents a release request. The TFT indicates when the required dwell is reached, records early requests/removals, and shows the last three completed decisions. It measures time inside a fixture, not production throughput. No actuator, industrial interlock or live machinery is connected.

## Components Required

| Quantity | Component | Specification / purpose |
| ---: | --- | --- |
| 1 | Espressif ESP32-DevKitC V4 | ESP32-WROOM-32E; 3.3 V GPIO, USB powered |
| 1 | Adafruit 2.8-inch Color TFT Touchscreen Breakout v2 | ILI9341, 240×320, SPI mode, 3–5 V VIN and 3.3 V logic compatible |
| 1 | SPST maintained toggle switch | Dry contact, simulates part presence |
| 1 | Normally-open momentary pushbutton | Dry contact, simulates release request |
| 1 | Micro-USB cable and regulated USB 5 V supply | Board power and programming |
| As needed | Breadboard, short jumper wires | Low-voltage connections; switch pull-ups internal |

## Connections

| TFT / switch terminal | ESP32-DevKitC V4 |
| --- | --- |
| TFT VIN (3–5 V) | 3V3, if board regulator has adequate current margin |
| TFT GND | GND |
| TFT CLK / SCK | GPIO18 |
| TFT MOSI | GPIO23 |
| TFT MISO | GPIO19 |
| TFT CS | GPIO27 |
| TFT D/C | GPIO26 |
| TFT RST | GPIO25 |
| Part switch | GPIO32 to GND when ON |
| Release pushbutton | GPIO33 to GND when pressed |

With power disconnected, configure the **named Adafruit breakout** for SPI by closing IM1, IM2 and IM3 solder jumpers; leave IM0 open. Alternatively connect IM1–IM3 to the breakout's 3Vo pin as specified by Adafruit. Leave backlight control (Lite), touchscreen, SD and parallel-mode connections unused. The breakout has its own backlight circuitry; do not connect a bare TFT backlight directly to a GPIO. Verify the board labels and power budget. For a separate regulated 3.3 V display supply, share GND but do not tie positive supply rails together. Generic ILI9341 breakouts may have different supply or pin requirements.

## Setup

Install **esp32 by Espressif Systems** in Arduino IDE Boards Manager, and **Adafruit ILI9341**, **Adafruit GFX Library**, and **Adafruit BusIO** via Library Manager. Select ESP32 Dev Module, open `FixtureDwellHMI/FixtureDwellHMI.ino` and upload. Open Serial Monitor at 115200 baud.

- Start with both switches inactive. Turn the part switch ON to begin the 10-second dwell countdown.
- Once the timer reaches zero, the screen indicates READY TO RELEASE. Press the release button or turn the part switch OFF to record the elapsed time at that decision, not time after the request.
- A request or removal before the dwell expires is logged EARLY. A one-hour hold is logged TIMEOUT; this is only a display limit. Clear both inputs before the next cycle.
- The on-screen count and last three records are RAM-only; restarting clears them. Serial reports cycle number, elapsed ms, result and event source.

Change `DWELL_MS` to adjust the required hold, keeping it below `MAX_HOLD_MS`. Both inputs are debounced with a 35 ms stable-state requirement. The display is landscape and refreshes changed fields rather than clearing the entire screen. This prototype is an advisory indicator, not a safety system or release controller. No physical commissioning has been performed.

References: [Espressif DevKitC V4 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) · [Adafruit ILI9341 SPI wiring](https://learn.adafruit.com/adafruit-2-8-and-3-2-color-tft-touchscreen-breakout-v2/spi-wiring-and-test).
