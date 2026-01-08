# AVR Serial Protocol Reference

## Command Format
- Line-based, 115200 baud
- Commands terminated with newline
- Response: OK or ERROR or data

## Commands
| Command | Parameters | Response |
|---------|------------|----------|
| PING | - | PONG |
| GET_STATUS | - | STATUS TIME=HH:MM:SS MODE=n BR=n NIGHT=n NSTART=n NEND=n NDIM=n PROFILE=n |
| GET_TIME | - | TIME HH:MM:SS |
| SET_BRIGHTNESS | value (0-255) | OK |
| SET_NIGHT_MODE | startHour endHour dim | OK |
| SET_ANIMATION | FULL/MINIMAL | OK |
| SET_TIME | YYYY MM DD HH MM SS | OK |

## Mode Values
- 0: STARTUP
- 1: NORMAL
- 2: TOP_OF_HOUR

## Animation Profiles
- FULL: All animations enabled
- MINIMAL: Reduced animations for night mode