# Troubleshooting Guide — Keypad, TFT Display & Peripherals

## 1. Matrix Keypad Troubleshooting (`Keypad_Test()` + USART2 @ 115200)

Launch the standalone diagnostic screen either by **holding `SELECT` (`PB8`) during boot** or opening **App 10 (`Diag & Setup`) → `Launch Keypad Test`**. Observe both the TFT and a serial terminal on ST-LINK VCP (`115200 8N1`).

| Symptom | Likely Cause | Diagnostic Check & Fix |
|---|---|---|
| **No keys detected (`Count=0`, `Cols=0xF`)** | Row or column header disconnected, or wrong port pins | Check `KEY_R1..R4` (`PC0..PC3`) and `KEY_C1..C4` (`PC4..PC7`). With no key pressed, `Cols` must read `0xF` (all 4 pull-ups HIGH). Short `PC0` to `PC4` briefly with a wire—if `'1'` appears, the STM32 driver is working and the issue is the keypad ribbon/wiring. |
| **Incorrect key detected (e.g. pressing `'1'` shows `'D'` or `'3'`)** | Reversed connector order or swapped row/col pin order | Edit `KEYPAD_ROW_PINS` / `KEYPAD_COL_PINS` or `KEYPAD_MAP` in `Core/Src/keypad.c`. Do not rewrite the scanning loop. |
| **Rows and columns swapped (pressing `'2'` shows `'4'`)** | Keypad ribbon plugged in transposed (Cols on `PC0..3`, Rows on `PC4..7`) | Swap the 4 row pins and 4 column pins either physically or in `KEYPAD_ROW_PINS` / `KEYPAD_COL_PINS` in `Core/Src/keypad.c`. |
| **One column always reads `0` (`Cols != 0xF` at idle)** | Missing pull-up, shorted trace, or pin conflict | Verify `GPIO_PULLUP` on `PC4..PC7` and ensure nothing else drives `PC4..PC7`. On Nucleo-F401RE, `PC4..PC7` have no conflicting onboard LEDs/buttons. |
| **Repeated / double key detection** | Contact bounce > 25 ms on worn membrane keypad | Increase `KEYPAD_DEBOUNCE_MS` in `Core/Inc/keypad.h` from `25U` to `35U` or `40U`. |
| **Ghosting / wrong keys when 2 keys held** | Membrane matrix without series diodes | Normal for un-dioded matrix keypads; the driver safely ignores ambiguous >1 key scans (`multi_key_detected`) until released. |
| **Wrong GPIO mode** | Rows configured Push-Pull instead of Open-Drain | Rows **must** be `GPIO_MODE_OUTPUT_OD` initialized `GPIO_PIN_SET` (Hi-Z) so pressing two keys on the same column never shorts a HIGH row to a LOW row. |

## 2. ST7735 TFT White-Screen Troubleshooting
1. **Backlight lights up white, nothing drawn:**
   - Check `PA5 (SCK)`, `PA7 (MOSI)`, `PA6 (CS)`, `PA9 (RESET)`, `PA10 (DC)` continuity.
   - Verify `PA6` is configured as `GPIO_Output`, **never** as `SPI1_MISO` (`SPI1` must be `SPI_DIRECTION_1LINE` Transmit-Only Master).
   - Check `RESET` (`PA9`) toggles LOW for 20 ms then HIGH for 120 ms before `SWRESET`/`SLPOUT`.
2. **Garbled border pixels / 1–2 px shift / swapped Red-Blue colours:**
   - Some 1.8" ST7735S "Green Tab" / "Black Tab" modules have `2, 1` or `0, 0` GRAM offsets or BGR panel order. Call `ST7735_SetOffsets(2, 1)` in `main.c` if edges are clipped, or toggle `MADCTL_RGB`/`MADCTL_BGR` in `st7735.c`.

## 3. Touch Sensors, Push Buttons & Buzzer
- **Touch sensor always triggered or inverted:** Some TTP223 boards have solder jumper `A` bridged for active-LOW. Call `Touch_SetActiveHigh(false)` in `main.c` if your module outputs LOW when touched.
- **Buzzer quiet or distorted:** Ensure a **passive** buzzer is connected to `PA8`. Active DC buzzers only click/buzz at one pitch and should not be driven with variable PWM frequencies. Use an NPN transistor driver if the buzzer draws > 15 mA.
