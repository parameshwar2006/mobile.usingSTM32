# STM32 SMART PLAY OS V2.0 — Embedded Gaming & Application Console

A complete, bare-metal **18-application** embedded gaming and utility console for the **STM32F401RE Nucleo-64** and **ST7735 1.8" 128×160 SPI TFT LCD** (`160×128` landscape).

## Home Menu (3 Pages × 6 Apps = 18 Complete Applications)
- **Page 1 — GAMING ZONE:** `Turbo Racing 3D`, `Snake`, `Brick Breaker`, `Pong`, `Space Explorer`, `Flappy Wing`
- **Page 2 — SMART APPS:** `Calculator`, `Digital Clock`, `Stopwatch`, `Countdown Timer`, `Music Player`, `Drawing Pad`
- **Page 3 — FUN & SYSTEM:** `Tic-Tac-Toe`, `Memory Challenge`, `Reaction Tester`, `LED Controller`, `Hardware Monitor`, `System Settings`

## Key Technical Highlights
- **Themed V2.0 GUI:** 4 selectable themes (`Dark Neon`, `Ocean Blue`, `Forest Green`, `Classic Light`), gradient headers, rounded tiles with selection glow, status bar (`SND/MUT`, live uptime), pause overlay, and confirmation dialogs.
- **Non-Blocking Cooperative Architecture:** `InputManager_Update()`, `Buzzer_Update()`, `LED_Update()`, `AppManager_ProcessInput()`, `AppManager_Update()`, and `AppManager_Render()` run continuously without blocking delays.
- **Memory Efficient:** Uses a 320-byte SPI line buffer for TFT transfers and a compact 5.88 KB 4-bit nibble canvas for the Drawing Pad—zero dynamic allocation and <11 KB total static SRAM.
- **Docs:** [WIRING.md](WIRING.md) | [CONTROLS.md](CONTROLS.md) | [CUBEIDE_CONFIGURATION.md](CUBEIDE_CONFIGURATION.md) | [TROUBLESHOOTING.md](TROUBLESHOOTING.md) | [BUILD_REPORT.md](BUILD_REPORT.md)
