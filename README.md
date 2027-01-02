# ESP32 Fixture Dwell-Time HMI

**Author:** Sivasahoo | **Board:** ESP32-DevKitC V4 (classic ESP32-WROOM-32E)

A tabletop operator display for monitoring minimum fixture hold time. A part-presence contact starts a countdown; a second contact represents a release request. The TFT indicates when the required dwell is reached, records early requests/removals, shows the last three completed decisions, and summarizes the latest ten decisions on screen. It measures time inside a fixture, not production throughput. No actuator, industrial interlock or live machinery is connected.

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
- The on-screen counters (`R` = READY, `E` = EARLY, `TO` = TIMEOUT) and rolling ten-record window are RAM-only; restarting clears them. Serial reports cycle number, elapsed ms, result and event source, unchanged from the original firmware.

Change `DWELL_MS` to adjust the required hold, keeping it below `MAX_HOLD_MS`. Both inputs are debounced with a 35 ms stable-state requirement. The display is landscape and refreshes changed fields rather than clearing the entire screen. This prototype is an advisory indicator, not a safety system or release controller. No physical commissioning has been performed.

## Rolling dwell analytics

The new TFT row uses the latest **up to ten completed decisions** (including timeout decisions), not the current in-progress hold. `N` is the actual sample count, `READY` is the percentage of those decisions classified READY (rounded to the nearest whole percent), and `AVG R/E` is the mean measured dwell of READY and EARLY decisions only, displayed to tenths of a second. Timeouts are limited observations and are excluded from the mean, not from the READY percentage. An all-timeout window shows `AVG R/E --`; before the first decision it shows `LAST 10: NO DECISIONS`. Once ten decisions are recorded, each new decision evicts the oldest. The three newest records remain visible below. No additional hardware or wiring changes are required. These indicators are not a certified quality or productivity measurement.

Example: a 7 s early release, 12 s ready release and a timeout produce `N=3 READY 33% | AVG R/E 9.5s`. A later valid 10 s removal changes the row to `N=4 READY 50% | AVG R/E 9.6s` (display truncates to tenths). The lifetime counters remain separate from the rolling window.

## Validation

Desktop C++11 checks on 2 Jan 2027 ran the actual sketch with mocked GPIO, time, serial and TFT calls: empty state, early release, ready release, timeout, part removal, rolling eviction, all-timeout window, large-value arithmetic, and 320×240 text bounds passed. The complete sketch also compiled with Arduino CLI 1.6.1 for `esp32:esp32:esp32` (Espressif core 2.0.17, Adafruit ILI9341 1.7.1, GFX 2.0.1, BusIO 1.17.4): 285,141 bytes flash (21%) and 22,344 bytes global RAM (6%). Display appearance, physical switch response and timing under load still require a real ESP32/TFT bench check.

References: [Espressif DevKitC V4 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) · [Adafruit ILI9341 SPI wiring](https://learn.adafruit.com/adafruit-2-8-and-3-2-color-tft-touchscreen-breakout-v2/spi-wiring-and-test).
