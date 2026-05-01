# Hardware Setup Guide

Complete wiring and configuration guide for the Rothko Clock system.

## Bill of Materials

| Component | Description | Quantity |
|-----------|-------------|----------|
| Arduino Mega 2560 + WiFi R3 | Or Mega 2560 + separate ESP8266 module | 1 |
| Rothko IN-17 Nixie Shield | 6x IN-17 tube display | 1 |
| DS3231 RTC Module | I2C real-time clock with battery backup | 1 |
| 12V DC Power Supply | 2A minimum recommended | 1 |
| Jumper Wires | For RTC connection | 4 |

## System Block Diagram

```
                    ┌──────────────────────────────────────────────┐
                    │           Mega 2560 + WiFi R3 Board          │
                    │  ┌─────────────┐       ┌─────────────────┐   │
   12V DC ──────────┼─►│  ATmega2560 │◄─────►│    ESP8266      │   │
                    │  │             │ UART  │                 │   │
                    │  │  Pin 20 SDA │       │  WiFi Antenna   │   │
                    │  │  Pin 21 SCL │       └─────────────────┘   │
                    │  └──────┬──────┘                             │
                    │         │ I²C                                │
                    └─────────┼────────────────────────────────────┘
                              │
                        ┌─────▼─────┐
                        │  DS3231   │
                        │   RTC     │
                        │  Module   │
                        └───────────┘
                              │
        ┌─────────────────────┴─────────────────────┐
        │           Rothko IN-17 Shield             │
        │  ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐ ┌───┐     │
        │  │H10│ │H1 │ │M10│ │M1 │ │S10│ │S1 │     │
        │  └───┘ └───┘ └───┘ └───┘ └───┘ └───┘     │
        │     IN-17 Nixie Tubes (6 digits)         │
        └───────────────────────────────────────────┘
```

## Wiring Connections

### DS3231 RTC Module

**Important**: The Mega 2560 uses different I2C pins than the UNO!

| DS3231 Pin | Mega 2560 Pin | Notes |
|------------|---------------|-------|
| VCC | 5V | Power (3.3V also acceptable) |
| GND | GND | Ground |
| SDA | **Pin 20** | I2C Data (NOT A4) |
| SCL | **Pin 21** | I2C Clock (NOT A5) |

**Common Mistake**: Wiring SDA/SCL to A4/A5 (UNO pinout) will cause RTC detection failure.

### Rothko Nixie Shield

The shield mounts directly on the Mega 2560 headers. No additional wiring required - all connections are made through the shield's stackthrough headers.

**Pin Usage by Shield**:
- Digital pins for anode/cathode multiplexing
- 12V input for HV converter
- Shield-specific BCD decoder connections

### ESP8266 UART Connection

On the Mega+WiFi R3 board, the ESP8266 connects to the ATmega2560 via UART, controlled by DIP switches.

**DIP Switch Configuration**:

| Mode | Switches 1-4 | Switches 5-7 | Use Case |
|------|--------------|--------------|----------|
| Flash ESP8266 | OFF | ON | Upload ESP firmware |
| Monitor ESP8266 | OFF | 5-6 ON, 7 OFF | Debug ESP via USB |
| Console ↔ Mega ↔ ESP | ON | OFF | Full bridge mode |
| Mega ↔ ESP (no USB) | 1-2 ON, 3-7 OFF | - | Normal operation |

## Power Configuration

### Power Sources

The system supports multiple power configurations:

1. **12V External + USB** (Development)
   - 12V powers Nixie HV converter and logic
   - USB provides serial communication
   - Backfeed protection prevents USB damage

2. **12V External Only** (Deployment)
   - Full autonomous operation
   - DIP switches set for Mega ↔ ESP mode

3. **USB Only** (Testing - No Tubes)
   - For firmware development without HV
   - Tubes will not illuminate

### Power Specifications

| Rail | Voltage | Current | Source |
|------|---------|---------|--------|
| HV (tubes) | ~170V DC | ~20mA | Shield HV converter |
| Logic | 5V | ~200mA | USB or regulated from 12V |
| RTC backup | 3V | ~1µA | CR2032 coin cell |

### Safety Notes

- **12V Input**: Use a regulated 12V supply, 2A minimum
- **HV Caution**: 170V DC is present on tube anodes - do not touch while powered
- **USB + 12V**: Safe to connect simultaneously (backfeed protected)

## Verification Steps

### 1. RTC Detection Test

After wiring, upload a simple I2C scanner sketch:

```cpp
#include <Wire.h>

void setup() {
  Wire.begin();
  Serial.begin(115200);

  Serial.println("Scanning I2C...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(addr, HEX);
    }
  }
}

void loop() {}
```

**Expected Output**: `Found device at 0x68` (DS3231 address)

### 2. ESP8266 Communication Test

1. Set DIP switches for "Console ↔ Mega ↔ ESP" mode
2. Open Serial Monitor at 115200 baud
3. Type `AT` - ESP should respond with `OK`

### 3. Nixie Tube Test

With shield mounted and 12V connected:
1. All tubes should briefly illuminate during power-on
2. If firmware loaded, startup animation should play
3. If no animation, verify shield seating and 12V connection

## Troubleshooting

| Symptom | Likely Cause | Solution |
|---------|--------------|----------|
| RTC not detected | Wrong I2C pins | Rewire to pins 20/21 |
| Tubes don't light | No 12V power | Check power supply |
| Ghosting on tubes | Poor shield connection | Reseat shield |
| ESP not responding | Wrong DIP setting | Verify switch positions |
| Time resets on power loss | Dead RTC battery | Replace CR2032 |
| Flickering display | PWM frequency too low | Verify firmware version |

## Assembly Checklist

- [ ] DS3231 wired to pins 20 (SDA) and 21 (SCL)
- [ ] DS3231 has fresh CR2032 battery
- [ ] Rothko shield fully seated on Mega headers
- [ ] 12V power supply connected (center positive)
- [ ] DIP switches set for desired mode
- [ ] ESP8266 antenna not obstructed
- [ ] USB connected for initial programming
