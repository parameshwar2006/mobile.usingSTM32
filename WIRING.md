# Hardware Wiring & Carrier Board Pin Mapping (`STM32F401RE` + `tce.` Carrier Board)

> **Voltage Rule:** STM32F401RE GPIOs operate at **3.3 V logic** (5 V-tolerant FT pins support 5 V module outputs where specified on the carrier board). All peripherals below match the `tce.` STM32 Nucleo Carrier Board Manual (Section 10.1).

## Complete Pin Assignment Table

| Peripheral | Signal | STM32 Pin | STM32 Mode | Notes |
|---|---|---|---|---|
| **ST7735 TFT** | `SCK` | **PA5** | `SPI1_SCK` (AF5) | Shared with Nucleo green LD2 |
| **ST7735 TFT** | `MOSI` | **PA7** | `SPI1_MOSI` (AF5) | 1-line TX-only master |
| **ST7735 TFT** | `D/C` | **PA9** | `GPIO_Output` (PP) | Low=Command, High=Data |
| **ST7735 TFT** | `CS` | **PB6** | `GPIO_Output` (PP) | Active-low chip select |
| **ST7735 TFT** | `RST` | **PC7** | `GPIO_Output` (PP) | Active-low hardware reset |
| **ST7735 TFT** | `VCC` | **5V** | Power | Carrier board 5V rail |
| **4×3 Keypad** | `Row 1` (`1 2 3`) | **PA10** | `GPIO_Output_OD` | Initial HIGH (Hi-Z), driven LOW during scan |
| **4×3 Keypad** | `Row 2` (`4 5 6`) | **PB15** | `GPIO_Output_OD` | Initial HIGH (Hi-Z) |
| **4×3 Keypad** | `Row 3` (`7 8 9`) | **PB14** | `GPIO_Output_OD` | Initial HIGH (Hi-Z) |
| **4×3 Keypad** | `Row 4` (`* 0 #`) | **PB13** | `GPIO_Output_OD` | Initial HIGH (Hi-Z) |
| **4×3 Keypad** | `Col 1` (`1 4 7 *`) | **PB3** | `GPIO_Input` Pull-Up | Reads LOW when key pressed |
| **4×3 Keypad** | `Col 2` (`2 5 8 0`) | **PC4** | `GPIO_Input` Pull-Up | Reads LOW when key pressed |
| **4×3 Keypad** | `Col 3` (`3 6 9 #`) | **PB5** | `GPIO_Input` Pull-Up | Reads LOW when key pressed |
| **Push Button 1** | `BTN_UP` | **PB8** | `GPIO_Input` Auto (PU/PD) | Auto-detects active-LOW or external pull-down active-HIGH |
| **Push Button 2** | `BTN_DOWN` | **PC6** | `GPIO_Input` Auto (PU/PD) | Auto-detects active-LOW or external pull-down active-HIGH |
| **Push Button 3** | `BTN_SELECT` | **PB9** | `GPIO_Input` Auto (PU/PD) | Long-press: Pause (Game) / Settings Action (Menu) |
| **Push Button 4** | `BTN_BACK` | **PC5** | `GPIO_Input` Auto (PU/PD) | Long-press: Return Home |
| **Touch Sensor** | `OUT` | **PC8** | `GPIO_Input` NoPull | `VCC -> 3.3 V` (Short: Select, Long: Home) |
| **Buzzer** | `DIN` | **PA4** | `GPIO_Output` (PP) | `TIM3` 1 MHz IRQ tone generator (`VCC -> 5V`) |
| **LED 1 (Red)** | `LED1` | **PC1** | `GPIO_Output` (PP) | Status / game feedback LED 1 |
| **LED 2 (Green)** | `LED2` | **PB0** | `GPIO_Output` (PP) | Status / game feedback LED 2 |
| **LED 3 (Blue)** | `LED3` | **PB10** | `GPIO_Output` (PP) | Status / game feedback LED 3 |
| **LED 4 (Yellow)** | `LED4` | **PA1** | `GPIO_Output` (PP) | Status / game feedback LED 4 |
| **RGB LED** | `R / G / B` | **PC3 / PC0 / PC2** | `GPIO_Output` (PP) | System state & LED Controller RGB |
| **Rotation Sensor** | `OUT` | **PA0** | `ADC1_IN0` | `VCC -> 3.3 V` |
| **Ambient Light** | `OUT` | **PB1** | `ADC1_IN9` | `VCC -> 3.3 V` (Hardware Monitor) |
| **Relays 1 & 2** | `CTRL` | **PD2 / PB12** | `GPIO_Output` (PP) | Held safely LOW (OFF) at boot |
| **Debug / DWIN UART** | `USART2_TX / RX` | **PA2 / PA3** | `USART2` (AF7) | `115200 8N1` ST-LINK VCP & DWIN header |
| **SWD Debugger** | `SWDIO / SWCLK` | **PA13 / PA14** | `SYS_SWD` | Reserved — do not connect peripherals |
