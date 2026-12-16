# STM32 Register-Level SPI Driver + BMP280 Temperature Sensor

A bare-register SPI1 master driver for the **STM32F401RE (NUCLEO-F401RE)** and a BMP280 temperature driver built on top of it. The SPI driver uses no HAL calls: GPIO, alternate functions and SPI are configured by writing `RCC`, `GPIOA` and `SPI1` registers directly.

## Hardware

| BMP280 pin | NUCLEO-F401RE | STM32 function |
|---|---|---|
| SCK / SCL | PA5 (D13) | SPI1_SCK (AF5) |
| SDO | PA6 (D12) | SPI1_MISO (AF5) |
| SDI / SDA | PA7 (D11) | SPI1_MOSI (AF5) |
| CSB | PA4 (A2) | GPIO output (chip select) |
| VCC / GND | 3V3 / GND | |

## SPI driver (`spi.c`, `spi.h`)

`SPI_INIT()` sets everything up at register level:

1. Enables the clocks: `RCC->AHB1ENR` bit 0 for GPIOA and `RCC->APB2ENR` bit 12 for SPI1.
2. Sets PA5/PA6/PA7 to alternate function **AF5** (`MODER = 10`, `AFR[0] = 5`). PA4 becomes a push-pull output for CS and starts high.
3. Configures `SPI1->CR1`: master (`MSTR`), baud rate fPCLK/16 (`BR = 011`), software slave management (`SSM` + `SSI`), mode 0 and 8-bit MSB-first (the reset defaults). `SPE` is enabled last.

| Function | What it does |
|---|---|
| `SPI_Transfer(byte)` | Waits for `TXE`, writes `DR`, waits for `RXNE`, returns `DR` |
| `SPI_Transmit(byte)` | Sends a byte and discards the received byte |
| `SPI_Receive(&byte)` | Sends a `0xFF` dummy byte to clock the slave's data in |

SPI is full duplex: every byte sent also brings one byte in. `SPI_Transfer` **always reads `DR`**, so `RXNE` is cleared every time. If it skipped that read, the byte received during the address phase would stay in the RX buffer, the slave's real reply would be lost to an overrun (`OVR`), and every read would return the stale byte.

## BMP280 driver (`bmp280.c`, `bmp280.h`)

| Function | Registers |
|---|---|
| `BMP280_Init()` | Reads `id` (0xD0). If it's `0x58` (BMP280), writes `ctrl_meas` (0xF4) = `0x27`: temperature and pressure oversampling ×1, normal mode |
| `BMP280_ReadCalibration()` | Reads `dig_T1`–`dig_T3` (0x88–0x8D, little-endian) |
| `BMP280_ReadRawTemp()` | Reads `temp_msb/lsb/xlsb` (0xFA–0xFC) → 20-bit raw value |
| `BMP280_CompensateTemp(raw)` | Bosch integer compensation formula → °C × 100 |

In SPI mode the register address goes out with bit 7 = 1 for a read and 0 for a write. CS is pulled low for each register access.

The compensation was checked against the worked example in the BMP280 datasheet: `dig_T1 = 27504`, `dig_T2 = 26435`, `dig_T3 = -1000` and `adc_T = 519888` give **2508, which is 25.08 °C**.

## Clock configuration

The only CubeMX setting that differs from the defaults is the **clock**. The SPI clock depends on it, since SPI1 runs from APB2.

| Setting | Value |
|---|---|
| PLL source | HSI (16 MHz) |
| PLLM / PLLN / PLLP / PLLQ | 16 / 336 / ÷4 / 7 |
| SYSCLK = HCLK | **84 MHz** (PLL) |
| AHB prescaler | ÷1 → 84 MHz |
| APB1 prescaler | ÷2 → 42 MHz |
| APB2 prescaler | ÷1 → **84 MHz** |
| Flash latency | 2 wait states |
| Voltage scaling | Scale 2 |

**SPI clock = APB2 / 16 = 84 MHz / 16 = 5.25 MHz**, within the BMP280's 10 MHz limit.

No pins or peripherals need to be set up in CubeMX, because `SPI_INIT()` does all of that in code.

## Using it in a project

1. Create an STM32CubeIDE project for **NUCLEO-F401RE** and set the clock as shown above.
2. Copy `Core/Inc/spi.h`, `Core/Inc/bmp280.h`, `Core/Src/spi.c` and `Core/Src/bmp280.c` into the project's `Core/Inc` and `Core/Src`.
3. In `main.c`, inside the `USER CODE` blocks:

```c
/* USER CODE BEGIN Includes */
#include "spi.h"
#include "bmp280.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
volatile int32_t g_temp;   /* degC * 100, watch it in the debugger */
/* USER CODE END PV */

  /* USER CODE BEGIN 2 */
  SPI_INIT();
  BMP280_Init();
  BMP280_ReadCalibration();
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    g_temp = BMP280_CompensateTemp(BMP280_ReadRawTemp());
    /* USER CODE END 3 */
  }
```

4. Build, flash, and add `g_temp` to the debugger's Live Expressions. Room temperature reads around `2300`–`2500`.

Keeping the driver in its own files, and the calls inside `USER CODE` blocks, means CubeMX code regeneration never overwrites it.

## Files

```
Core/
├── Inc/
│   ├── spi.h       SPI1 driver API, CS macros
│   └── bmp280.h    BMP280 API
└── Src/
    ├── spi.c       register-level SPI1 init and byte transfer
    └── bmp280.c    BMP280 register access, calibration, compensation
```
