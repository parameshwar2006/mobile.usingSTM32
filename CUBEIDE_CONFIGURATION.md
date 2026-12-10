# STM32CubeIDE Configuration & Build Guide

## 1. Importing & Building in STM32CubeIDE
1. Open **STM32CubeIDE** (`1.19.0` or `2.2.0`).
2. Select **File → Open Projects from File System...**.
3. Browse to `STM32_SMART_PLAY_OS/` and click **Finish**.
4. Right-click `STM32_SMART_PLAY_OS` → **Clean Project**, then **Build Project** (`Ctrl+B`).
5. Connect the **NUCLEO-F401RE** via USB Mini-B/Micro-B cable and click **Run → Run** (`Ctrl+F11`) to flash via ST-LINK.

## 2. Peripheral Configuration Summary (`STM32_SMART_PLAY_OS.ioc`)
- **Clock Tree (`RCC`):**
  - Source: `HSI` (16 MHz) → PLL (`/16`, `×336`, `/4`) → **`SYSCLK = 84 MHz`**, `HCLK = 84 MHz`, `APB1 = 42 MHz`, `APB2 = 84 MHz`, Flash Latency = `2 WS`.
  - Low-speed clock: `LSI` enabled (`32 kHz`) for `RTC`.
- **SPI1 (`ST7735 TFT`):**
  - Mode: `Transmit Only Master` (`SPI_DIRECTION_1LINE`)
  - Hardware NSS: `Disable` (Software NSS, `PA6` is `GPIO_Output` `TFT_CS`)
  - Data Size: `8 Bits`, First Bit: `MSB First`
  - Polarity/Phase: `CPOL = Low`, `CPHA = 1 Edge` (SPI Mode 0)
  - Initial Baud Prescaler: `/16` (`5.25 MBits/s`) for safe init; driver steps up to `/8` (`10.5 MBits/s`) after `ST7735_Init()`.
- **TIM1 (`Buzzer PWM`):**
  - Channel 1: `PWM Generation CH1` on `PA8` (`GPIO_AF1_TIM1`)
  - Prescaler `83`, ARR `499` default (dynamically reprogrammed per note frequency in `buzzer.c` using actual APB2 timer clock).
- **USART2 (`Diagnostic Serial`):**
  - Mode: `Asynchronous`, `115200 baud`, `8N1`, `PA2/PA3` (ST-LINK VCP).
- **ADC1 (`Optional Potentiometer`):**
  - `IN0` on `PA0`, 12-bit, single software-triggered conversion, 84-cycle sampling.
- **RTC:**
  - `HourFormat = 24H`, `AsynchPrediv = 127`, `SynchPrediv = 255` (LSI source).
- **SYS:**
  - Debug: `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK), Timebase: `SysTick` (1 ms).

## 3. CLI Build (GNU Make + ARM GCC)
```powershell
cd STM32_SMART_PLAY_OS
"C:\ST\STM32CubeIDE_1.19.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.0.202409170845\tools\bin\make.exe" -j4 all
```
Outputs are generated in `build/`:
- `build/STM32_SMART_PLAY_OS.elf`
- `build/STM32_SMART_PLAY_OS.hex`
- `build/STM32_SMART_PLAY_OS.bin`
- `build/STM32_SMART_PLAY_OS.map`
