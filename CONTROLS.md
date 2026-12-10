# Application Controls Reference — STM32 SMART PLAY OS V2.0 (Carrier Board)

## 1. Global Controls (4 Push Buttons + 4×3 Keypad + Touch)
| Input | Menu Navigation | Inside Games / Apps |
|---|---|---|
| **Push Button 1 (`PB8`)** | Previous App (cycles all 18) | `UP` (in Racing: Steer Left; in Brick: Left) |
| **Push Button 2 (`PC6`)** | Next App (cycles all 18) | `DOWN` (in Racing: Steer Right; in Brick: Right) |
| **Push Button 3 (`PB9`)** | Short: Launch app / Long: Settings | Short: `SELECT` (Snake: turn CW) / Long: `PAUSE` or `ACTION` |
| **Push Button 4 (`PC5`)** | Short: Next Page / Long: Home | Short: `BACK` / Long: `HOME` |
| **Keypad `2 / 8 / 4 / 6`** | Grid Up / Down / Left / Right | Move / Steer / Adjust |
| **Keypad `5` or `#`** | Launch selected app | `SELECT` / Confirm / Long `#`: `ACTION` |
| **Keypad `*`** | — | `BACK` / Exit (Long `*`: `HOME`) |
| **Keypad `0`** | Open System Settings | `PAUSE` / Resume (Long `0`: `ACTION`, e.g. `1P/2P`, Reset) |
| **Touch Sensor (`PC8`)** | Short: Select / Long: Home | Short: `SELECT` / Long: `HOME` |

## 2. Per-Application Controls
- **Turbo Racing 3D:** `4/6` or `Button 1/2` = Steer, `2/8` = Accelerate/Brake, `0` or Long `Button 3` = Pause.
- **Snake:** `2/4/6/8` = Direction (`Button 3` rotates clockwise), `0` or Long `Button 3` = Pause.
- **Brick Breaker:** `4/6` or `Button 1/2` = Paddle, `0` or Long `Button 3` = Pause.
- **Pong:** `2/8` or `Button 1/2` = Paddle, `0` or Long `Button 3` = Pause.
- **Space Explorer:** `2/4/6/8` or `Button 1/2` = Fly spaceship, `0` or Long `Button 3` = Pause.
- **Flappy Wing:** `5`, `#`, `Button 1`, `Button 3`, or `Touch` = Flap, `0` or Long `Button 3` = Pause.
- **Calculator:** `0–9` = Digits, `*` = `.`, `#` = `=`, `Button 1/2` = Select Operation (`+ - * / % x^2 sqrt +/- . BS C =`), `Button 3`/`5` = Execute Op, Long `Button 4` = Home.
- **Digital Clock:** `4/6` = Toggle 12H/24H, `5`/`Button 3` = Cycle Edit Field, `2/8`/`Button 1/2` = Adjust value.
- **Stopwatch:** `5`/`Button 3` = Start/Stop/Resume, `6`/`2`/`Button 1` = Record Lap, `8`/`Button 2`/Long `0` = Reset.
- **Countdown Timer:** `4/6` = Select HH/MM/SS, `2/8`/`Button 1/2` = Adjust, `5`/`Button 3` = Start/Pause, Long `0`/`Button 3` = Reset.
- **Music Player:** `5`/`Button 3` = Play/Pause, `4/6` = Prev/Next Track, `2/8`/`Button 1/2` = Tempo (50%–175%), Long `0` = Stop.
- **Drawing Pad:** `2/4/6/8` = Move Cursor, `5`/`Button 3` = Pen Toggle / Stamp Shape, `1` = Tool, `3` = Color, `7` = Brush Size, `9`/`0` = Clear.
- **Tic-Tac-Toe:** `1–9` = Direct Mark Cell (or Cursor + `5`/`Button 3`), Long `0` or Long `Button 3` = Toggle `1P vs CPU` / `2P`.
- **Memory Challenge:** `1/2/3/4` or `UP/LEFT/RIGHT/DOWN` = Match Red/Green/Blue/Yellow pads.
- **Reaction Tester:** Any Keypad key, Push Button, or Touch Sensor = Respond on `GO NOW!`.
- **LED Controller:** `2/8`/`Button 1/2` = Select Item, `5`/`Button 3` = Toggle / Activate Pattern, `4/6` = Pattern Speed.
- **Hardware Monitor:** `4/6` or `Button 3` = Switch Page 1 (Inputs/System) / Page 2 (Outputs/ADC).
- **System Settings:** `2/8`/`Button 1/2` = Navigate, `5`/`6`/`Button 3` = Change Option / Confirm Dialog.
