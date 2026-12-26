# LUMI Keychain

A pocket-sized animated companion built around an ESP32-C3, an OLED display, and a touch sensor. LUMI creates its own Wi-Fi hotspot and hosts **LUMI Studio**, a local web dashboard for personalizing its eyes and triggering reactions.

> **Beta:** This sketch has not been compiled or tested on physical hardware in this environment. Library compatibility, wiring, power consumption, and behavior should be verified on your own board before use.

## Features

- Animated OLED eyes with blinking and idle movement.
- Touch gestures for winking, laughing, surprise, heart eyes, and toggling Wi-Fi.
- Local web dashboard with eye shape presets, name, expression, blinking, and movement settings.
- Dashboard reactions including sleepy and excited expressions.
- Settings stored in ESP32 Preferences and restored after restart.

## Hardware

- ESP32-C3 board
- 128 × 64 SH1106 I²C OLED display (address `0x3C`)
- Digital touch sensor with an active-high output
- Suitable 3.3 V power supply and connecting wires

| Device signal | ESP32-C3 GPIO |
| --- | --- |
| OLED SDA | 8 |
| OLED SCL | 9 |
| Touch sensor output | 3 |
| OLED and sensor ground | GND |

Check your particular board, display, and sensor documentation for their power requirements, logic levels, and GPIO restrictions. These pins and the I²C address can be changed at the top of the sketch.

### Wiring diagram

![LUMI wiring diagram showing the ESP32-C3, OLED, touch sensor, switch, charger module, and battery](docs/images/lumi-wiring.webp)

*Diagram supplied for the project. Battery charging, protection, switching, and voltage regulation have not been verified; check the exact modules and board specifications before wiring or powering this circuit. The pin table above describes the firmware configuration.*

## Software setup

1. Install Arduino IDE and the **ESP32 by Espressif Systems** board package.
2. Install the **Adafruit GFX Library**, **Adafruit SH110X**, and **FluxGarage RoboEyes** libraries, along with any dependencies requested by the IDE. `Wire`, `WiFi`, `WebServer`, and `Preferences` come from the Arduino/ESP32 environment.
3. Open `firmware/Lumi_Studio/Lumi_Studio.ino` in Arduino IDE.
4. Select your ESP32-C3 board and serial port. Compile and upload the sketch.
5. Open Serial Monitor at **115200 baud** for startup messages.

Library versions have not yet been pinned or verified; compatibility should be checked before release.

## Connect to LUMI Studio

On startup, LUMI attempts to create the `LUMI` Wi-Fi network with password `12345678`. Connect your phone or computer to that network, then open **http://192.168.4.1**. Choose settings and select **Save to LUMI** to apply them to the device.

The hotspot uses a shared, hard-coded password and the local interface has no separate authentication. Anyone who can connect can control LUMI. Change the credentials in the sketch and the matching dashboard text before using it in an untrusted environment.

## Touch controls

| Gesture | Action |
| --- | --- |
| One tap | Wink |
| Two taps | Laugh |
| Three taps | Surprise |
| Hold 0.9 to under 5 seconds, then release | Heart eyes |
| Hold 5 seconds or longer, then release | Toggle Wi-Fi |
| No interaction for 2 minutes | Close eyes |

The first short touch after sleep wakes LUMI. The sleep behavior is visual only: it does not put the ESP32 into a low-power sleep mode. Dashboard reactions also wake it.

## Project layout

```text
firmware/Lumi_Studio/Lumi_Studio.ino  ESP32 firmware and local dashboard
docs/images/lumi-wiring.webp         Wiring diagram\nLICENSE                              GNU GPL version 3
README.md                            Setup and usage
```

## Known limitations

- No physical-device or compile validation has been completed for this revision.
- The dashboard preview approximates the OLED animations; it is not a pixel-perfect rendering.
- Pet names are filtered to printable ASCII characters and limited to 20 characters.
- Settings are stored separately; a failed write can leave a partially updated configuration.
- The device remains active while its eyes are closed, and Wi-Fi can remain on.

## License

The sketch identifies its license as **GPL-3.0-only**. See [LICENSE](LICENSE). Dependencies have their own licenses.
