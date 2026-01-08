# Rothko Clock ESP8266 Firmware

## Project Status
- **Phase**: Phase 3 (Web UI + Configuration Layer)
- **Phase 2 Complete**: Foundational tasks T005-T014 implemented
- **Build Status**: SUCCESS (RAM 36.8%, Flash 34.4%)

## Architecture
- ATmega2560: Display engine with Nixie tubes, DS3231 RTC
- ESP8266: WiFi bridge, web UI, configuration storage
- Communication: 115200 baud UART, line-based protocol

## Implemented Components
1. **ConfigManager** - LittleFS JSON storage for WiFi, brightness, night mode, animation
2. **SerialBridge** - Non-blocking UART communication with AVR
3. **ClockWebServer** - ESP8266WebServer with 12 API endpoints, embedded HTML/CSS
4. **main.cpp** - AP+STA dual WiFi, component orchestration

## API Endpoints
- GET/POST /status, /config, /brightness, /nightmode, /animation, /wifi, /time
- POST /reboot

## WiFi Configuration
- AP Mode: RothkoClock / nixieclock @ 192.168.4.1 (always active)
- STA Mode: Connects to saved credentials when available

## Next Steps
- Phase 3: User Story tasks (UI improvements, settings persistence)
- Phase 4-7: Additional user stories from tasks.md