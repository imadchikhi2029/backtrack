# BackTrack

A headset that warns backstroke swimmers when they're getting close to the pool wall. Think of a car's parking sensor, but for your head.

Backstroke swimmers can't see the wall behind them. They count strokes from the overhead flags and hope the count is right. One competitive swimmer we interviewed said it takes them anywhere from 4 to 7 strokes after the flags, so they mostly guess when to turn. Some pools don't have the flags up at all.

BackTrack measures the distance to the wall with an ultrasonic sensor and gives stronger cues the closer you get.

![CAD model of the BackTrack headset](docs/design.png)

*CAD model of the final design. What we built and demoed was the breadboard prototype.*

## What's in this repo

| Folder | What it is |
|---|---|
| `prototype/` | Breadboard prototype: HC-SR04 sensor, MP3 module with speaker, and vibration motor |
| `final_design/` | Code for the final design: a waterproof sensor that triggers tracks on waterproof bone conduction headphones. This version still has bugs, listed below. |
| `docs/` | Schematic and CAD render |

## How the prototype works

1. Every 200 ms, the ESP32 triggers the ultrasonic sensor and times the echo.
2. Echo time becomes distance: `time x 0.0343 cm/us / 2` (divided by 2 because the sound travels there and back).
3. The distance picks an audio zone and a vibration zone.
4. The MP3 module only gets a command when the audio zone changes. The motor pulses on its own `millis()` timer, so it keeps its rhythm between sensor readings.

If the sensor hears no echo, the reading counts as "no wall" and both cues stop. If the MP3 module isn't found at startup, the vibration still works.

| Distance | Audio | Vibration |
|---|---|---|
| 250–300 cm | 60 bpm | every 1000 ms |
| 200–250 cm | 60 bpm | every 667 ms |
| 150–200 cm | 120 bpm | every 500 ms |
| 100–150 cm | 120 bpm | every 333 ms |
| 50–100 cm | Closest track | every 250 ms |
| 0–50 cm | Closest track | constant |

## Hardware (prototype)

- Seeed Studio XIAO ESP32-C3
- HC-SR04 ultrasonic sensor
- DFPlayer Mini MP3 module and speaker
- Coin vibration motor, switched by a MOSFET
- 1k resistor on the DFPlayer's RX line

| Signal | GPIO |
|---|---|
| Trigger | 3 |
| Echo | 2 |
| Vibration motor | 4 |
| From DFPlayer TX | 20 |
| To DFPlayer RX | 21 |

![Schematic](docs/schematic.png)

## Final design

The final design swaps in a waterproof IP68 ultrasonic sensor with a longer range and moves the cues out to 6 m. Instead of a separate MP3 module, the ESP32 is wired to the button pads inside waterproof bone conduction headphones and "presses" them to start a track. Swimmers preferred bone conduction over the light and vibration cues in our mockup tests at the pool, and it keeps their ears open.

| Distance | Sound |
|---|---|
| 4–6 m | 90 bpm |
| 2–4 m | 180 bpm |
| Under 2 m | Solid tone: turn now |

## Known issues

**Prototype**

- One missed echo stops the audio, and the next good one restarts the track from the beginning. It should take a few misses in a row before stopping.
- The HC-SR04's echo pin outputs 5 V, and the ESP32-C3's pins are rated for 3.3 V. The schematic needs a voltage divider there.

**Final design code**

- No echo is read as 0 cm, which plays "turn now" with no wall nearby. The prototype already handles this correctly, and the fix needs to be carried over.
- The 30,000 us timeout only covers about 5.1 m. Reaching 6 m takes about 35,000 us.
- `delay()` pauses readings for about 1.1 s after each zone change, and a swimmer can cover more than a meter in that time.

## Next steps

- Bring the prototype's error handling and timing into the final design code.
- Ignore false readings from arms and splashing.
- Alert the swimmer if the sensor stops responding.
- Support other strokes. Sound travels about 4.3x faster in water than in air, so a sensor that keeps going under needs wet/dry detection to keep its distances right.

## Running the prototype

1. Install the ESP32 board package and the **DFRobotDFPlayerMini** library in the Arduino IDE.
2. Put `0001.mp3`, `0002.mp3` and `0003.mp3` in a folder named `mp3` on the microSD card.
3. Open `prototype/prototype.ino`, select **XIAO_ESP32C3**, and upload.
4. Open the Serial Monitor at 115200 baud to watch the distance and zone readings.

## Team

Built by a four-person team for Design Thinking & Communication at Northwestern University, Spring 2026. I did the core electronics design and code.

README and code cleanup done with help from Claude.
