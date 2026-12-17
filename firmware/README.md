# STM32CubeIDE Firmware (`firmware/`)

Target MCU: **`STM32F767ZI`** (`STM32 NUCLEO-F767ZI`, STM32CubeMX + STM32 HAL in Embedded C, `16 MHz` HSI)

## Included Files (`Core/Src/` & `Core/Inc/`)

| Path | Purpose |
| :--- | :--- |
| `Core/Src/main.c`, `Core/Inc/main.h` | System initialization (`I2C1`, `ADC1`, `TIM6`, `USART3`, `GPIO`), 3-state alarm FSM, OLED UI loop, `15 s` ThingSpeak upload (`YOUR_THINGSPEAK_API_KEY` & `YOUR_WIFI_NAME` placeholders) |
| `Core/Src/bmp180.c`, `Core/Inc/bmp180.h`, `Core/Inc/bmp180_internals.h` | Bosch `BMP180` (`0x77`) EEPROM calibration & temperature/pressure HAL driver |
| `Core/Src/dht11.c`, `Core/Inc/dht11.h` | `DHT11` single-wire driver on `PE0` using `TIM6` `1 µs` timer with `100 µs` timeout guards |
| `Core/Src/esp8266.c`, `Core/Inc/esp8266.h` | `USART3` AT-command driver (`ESP_WaitFor()` clearing `ORE`/`FE`/`NE`) & ThingSpeak HTTP `GET` client |
| `Core/Src/mq_sensor.c`, `Core/Inc/mq_sensor.h` | Dual `ADC1` sensor helper (`MQ135` / `MQ2`) |
| `Core/Src/stm32f7xx_hal_msp.c`, `Core/Src/stm32f7xx_it.c`, `Core/Src/system_stm32f7xx.c`, `Core/Src/syscalls.c`, `Core/Src/sysmem.c` | STM32CubeMX MSP setup, Cortex-M7 interrupt handlers & newlib stubs |
| `Core/Inc/stm32f7xx_hal_conf.h`, `Core/Inc/stm32f7xx_it.h` | HAL module enablement & IRQ declarations |
| `Core/Startup/startup_stm32f767zitx.s` | STM32F767ZITx vector table & `Reset_Handler` GCC startup assembly |
| `OLED/ssd1306.*`, `ssd1306_conf.h`, `ssd1306_fonts.*` | I2C `128×64` SSD1306 OLED graphics & bitmap font driver (`hi2c1`, `0x3C`) |
| `Industrial_IOT_StM32.ioc` | STM32CubeMX hardware pinout, clock tree & peripheral configuration |
| `STM32F767ZITX_FLASH.ld` | GCC linker script for `STM32F767ZITx` (`2048 KB` Flash, `512 KB` RAM) |
| `.project`, `.cproject` | STM32CubeIDE project metadata & GCC Debug/Release build settings (`Industrial_IOT_StM32`) |

> **Note:** ST's generated `Drivers/` HAL/CMSIS folder is excluded to keep the repository lightweight; opening `Industrial_IOT_StM32.ioc` in STM32CubeIDE (`STM32Cube FW_F7 V1.17.4`) regenerates `Drivers/` automatically.
