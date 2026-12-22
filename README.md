# Логер параметрів середовища на ESP32-S3

Автономний логер параметрів навколишнього середовища на базі **ESP32-S3-DevKitC-1 (N16R8V)** з датчиком температури, вологості й тиску **BME280**, високоточним годинником реального часу **DS3231** (з резервною батарейкою **CR2032**), OLED-дисплеєм **SSD1306 (128×64)** та виводом телеметрії через **UART0 (115200 8N1)**.

---

## Основні можливості

- **Точне вимірювання клімату (BME280):** зчитування заводських калібрувальних коефіцієнтів і повна компенсація температури (`°C`), вологості (`%`) та атмосферного тиску (`hPa`) за алгоритмом Bosch Sensortec.
- **Точний час та резервування (DS3231 + Internal RTC):** автономний хід годинника від батарейки `CR2032`, автоматична ініціалізація часом збірки (`__DATE__`/`__TIME__`) при втраті живлення та автоматичний fallback на внутрішній RTC ESP32 при недоступності DS3231.
- **Апаратний таймер (GPTimer ISR):** періодичність без `delay()` — переривання раз на `1 с` будить задачу `env_logger` через `vTaskNotifyGiveFromISR()`; секунди на OLED оновлюються щосекунди, а вимірювання датчика та запис у UART виконуються кожні `5 с`.
- **Єдина структура `LogEntry`:** одноразове зчитування сенсора в циклі та передача ідентичного запису одночасно в UART Logger і Display Manager.
- **Стійкість шини I2C (Retry × 3 + Bus Recovery):** синхронізація транзакцій через FreeRTOS Mutex, до `3` повторних спроб при NACK/таймауті та апаратне відновлення шини (`9` тактів `SCL` + `STOP`) з переініціалізацією контролера; збій OLED не блокує роботу BME280, RTC і UART.
- **Контроль зависань (Task Watchdog Timer):** таймаут `5 с` для задачі `env_logger` та логування причини перезавантаження (`esp_reset_reason()`) при старті.

---

## Архітектура програми

Проєкт побудований у модульному стилі на чистому C (**ESP-IDF 6.0.1**) із 5-рівневою архітектурою та інверсією залежностей (шар `app/` повністю ізольований від ESP-IDF та апаратної платформи):

```text
Environmental_logger_esp32/
├── platformio.ini                         # Конфігурація PlatformIO (ESP-IDF, esp32-s3-devkitc-1-n16r8v)
├── app/                                   # Бізнес-логіка (чистий C, без залежностей від ESP-IDF)
│   ├── include/
│   │   ├── app_main_logic.h               # Контекст додатку, залежності та цикл вимірювання
│   │   └── display_manager.h              # Менеджер виводу телеметрії на дисплей
│   └── src/
│       ├── app_main_logic.c               # app_init(), app_tick_1s(), app_step()
│       └── display_manager.c              # Рендеринг LogEntry на OLED SSD1306
├── interfaces/                            # Абстрактний шар інтерфейсів і спільних типів
│   └── include/
│       ├── common_types.h                 # Єдині статуси помилок status_err_t
│       ├── log_entry.h                    # Уніфікована структура LogEntry
│       ├── i_i2c.h                        # Інтерфейс шини I2C
│       ├── i_sensor.h                     # Інтерфейс кліматичного сенсора
│       ├── i_rtc.h                        # Інтерфейс годинника реального часу
│       ├── i_display.h                    # Інтерфейс дисплея
│       ├── i_logger.h                     # Інтерфейс логера телеметрії
│       ├── i_timer.h                      # Інтерфейс періодичного таймера
│       └── i_watchdog.h                   # Інтерфейс сторожового таймера
├── services/                              # Платформо-незалежні сервіси форматування
│   ├── include/
│   │   ├── telemetry_formatter.h          # Форматування рядків телеметрії для UART
│   │   └── time_formatter.h               # Парсинг часу збірки та форматування HH:MM:SS
│   └── src/
│       ├── telemetry_formatter.c
│       └── time_formatter.c
├── lib/                                   # Платформо-незалежні драйвери периферії
│   ├── bme280/                            # Драйвер BME280 (компенсація T/H/P)
│   ├── ds3231/                            # Драйвер DS3231 (BCD, статус втрати живлення)
│   └── ssd1306/                           # Драйвер OLED SSD1306 (128×64, шрифти 1× і 2×)
├── bsp/esp32/                             # Board Support Package для ESP32-S3
│   ├── include/                           # bsp_config.h, bsp_i2c.h, bsp_uart.h, bsp_timer.h, bsp_watchdog.h, ...
│   └── src/                               # Реалізація інтерфейсів на базі ESP-IDF та FreeRTOS
└── src/
    └── main.c                             # Точка входу app_main(), DI-контейнер та задача env_logger
```

### Потік даних та задача FreeRTOS

1. **`app_main()`:** ініціалізує UART0, системну діагностику (`esp_reset_reason()`), шину I2C зі скануванням адрес, драйвери BME280 / DS3231 / SSD1306 і зв'язує залежності в `app_dependencies_t`.
2. **`GPTimer ISR` (`1 с`):** апаратний таймер кожну секунду викликає легкий обробник переривання, який надсилає сповіщення через `vTaskNotifyGiveFromISR()`.
3. **`env_logger` (Core 1, пріоритет 5, стек 4096):** очікує сповіщення від таймера та викликає `app_tick_1s()`:
   - щосекунди оновлює великий годинник `HH:MM:SS` на OLED;
   - кожні `5 с` (`app_step()`) зчитує час (DS3231 або fallback ESP32 RTC), зчитує BME280, формує єдиний `LogEntry`, передає його в UART0 і Display Manager та скидає `Task Watchdog` (`5 с`).

---

## Апаратна частина та розпіновка (GPIO)

Усі цифрові лінії працюють на логічному рівні **3.3 В** на спільній шині I2C Fast Mode (**400 кГц**). Призначення виводів задається у [`Environmental_logger_esp32/bsp/esp32/include/bsp_config.h`](Environmental_logger_esp32/bsp/esp32/include/bsp_config.h).

| Периферія | Інтерфейс | Призначення пінів |
| :--- | :--- | :--- |
| **BME280 (`0x76` / `0x77`)** | `I2C_NUM_0` (400 кГц) | `SDA` → `GPIO 8` · `SCL` → `GPIO 9` |
| **DS3231 (`0x68`)** | `I2C_NUM_0` (400 кГц) | `SDA` → `GPIO 8` · `SCL` → `GPIO 9` |
| **OLED SSD1306 (`0x3C` / `0x3D`)** | `I2C_NUM_0` (400 кГц) | `SDA` → `GPIO 8` · `SCL` → `GPIO 9` |
| **UART0 (Телеметрія)** | `UART_NUM_0` (115200, 8N1) | `TX` → `GPIO 43` · `RX` → `GPIO 44` |

---

## Формат телеметрії та інтерфейс OLED

Кожні `5 с` система формує ідентичний запис `LogEntry` та передає його в UART і на екран:

- **UART0 (`115200 8N1`):**
  ```text
  [12:32:52] T:25.0 H:34.1% P:1001.6 ERR:0
  ```
- **OLED SSD1306 (`128×64`):** верхній рядок виводить поточний час збільшеним шрифтом `2×` (`HH:MM:SS`, оновлення кожну секунду), нижче — `TEMP`, `HUM` та `PRES` (оновлення кожні `5 с`).

---

## Друкована плата (KiCad)

Усі вихідні файли кастомної двошарової друкованої плати (`90 × 58 мм`, пройдено **ERC** та **DRC** з `0` помилок) розміщені в каталозі [`kicad/custom_pcb/`](kicad/custom_pcb/):

- Схема та плата: [`env_logger_custom_pcb.kicad_pro`](kicad/custom_pcb/env_logger_custom_pcb.kicad_pro), [`env_logger_custom_pcb.kicad_sch`](kicad/custom_pcb/env_logger_custom_pcb.kicad_sch), [`env_logger_custom_pcb.kicad_pcb`](kicad/custom_pcb/env_logger_custom_pcb.kicad_pcb)
- Список компонентів (BOM): [`kicad/custom_pcb/bom.csv`](kicad/custom_pcb/bom.csv)
- Принципова схема у форматі PDF: [`kicad/custom_pcb/env_logger_custom_pcb_schematic.pdf`](kicad/custom_pcb/env_logger_custom_pcb_schematic.pdf)

<details>
<summary><b>Список компонентів (BOM)</b></summary>

| Позиція | Номінал / Компонент | Корпус (Footprint) | К-сть |
| :--- | :--- | :--- | :---: |
| BT1 | CR2032 3V | `BatteryHolder_Keystone_1060_1x2032` | 1 |
| C1, C5 | 10uF | `C_0603_1608Metric` | 2 |
| C2, C4, C6, C8, C9, C10, C11 | 100nF | `C_0603_1608Metric` | 7 |
| C3 | 22uF | `C_0603_1608Metric` | 1 |
| C7 | 1uF | `C_0603_1608Metric` | 1 |
| J1 | USB_C_5V | `USB_C_Receptacle_GCT_USB4105-xx-A_16P_TopMnt_Horizontal` | 1 |
| J2 | OLED_SSD1306_0x3C | `PinHeader_1x04_P2.54mm_Vertical` | 1 |
| J3 | UART0_115200 | `PinHeader_1x03_P2.54mm_Vertical` | 1 |
| R1, R2 | 5.1k | `R_0603_1608Metric` | 2 |
| R3, R4 | 10k | `R_0603_1608Metric` | 2 |
| R5, R6 | 4.7k | `R_0603_1608Metric` | 2 |
| R7 | 0R (0x76) | `R_0603_1608Metric` | 1 |
| SW1 | RST | `SW_Push_1P1T_NO_CK_KMR2` | 1 |
| SW2 | BOOT | `SW_Push_1P1T_NO_CK_KMR2` | 1 |
| U1 | ESP32-S3-WROOM-1-N16R8 | `ESP32-S3-WROOM-1` | 1 |
| U2 | AMS1117-3.3 | `SOT-223-3_TabPin2` | 1 |
| U3 | BME280 | `Bosch_LGA-8_2.5x2.5mm_P0.65mm_ClockwisePinNumbering` | 1 |
| U4 | DS3231SN | `SOIC-16W_7.5x10.3mm_P1.27mm` | 1 |

</details>

### Принципова схема, розводка та 3D-вигляд

| Принципова схема (KiCad) | 3D-вигляд плати |
| :---: | :---: |
| ![Схема KiCad](docs/schemes/env_logger_custom_pcb.svg) | ![3D-вигляд плати](docs/images/pcb_in_3d.png) |

| Верхній шар міді (F.Cu) | Нижній шар міді (B.Cu) |
| :---: | :---: |
| ![Верхній шар міді](docs/images/front_copper_layer.svg) | ![Нижній шар міді](docs/images/back_copper_layer.svg) |

---

## Прототип та демонстрація роботи

| Зібраний прототип | Модулі I2C (OLED, DS3231, BME280) |
| :---: | :---: |
| ![Зібраний прототип](docs/images/prototype_full.jpg) | ![Модулі I2C](docs/images/prototype_modules.jpg) |

| Вивід телеметрії в UART0 |
| :---: |
| ![Лог UART0](docs/images/uart_log.jpg) |

---

## Збірка та прошивка (PlatformIO)

**Вимоги до середовища:** PlatformIO Core або PlatformIO IDE (VS Code) з платформою `espressif32`, фреймворком **ESP-IDF** та цільовим профілем `esp32-s3-devkitc-1-n16r8v`.

1. Перехід у каталог прошивки:
   ```bash
   cd Environmental_logger_esp32
   ```
2. Збірка та завантаження прошивки:
   ```bash
   pio run -t upload
   ```
   *(Для примусового оновлення часу збірки в DS3231 виконайте чисту перезбірку перед прошивкою: `pio run -t clean && pio run -t upload`.)*
3. Перегляд телеметрії через послідовний порт (`115200 baud`):
   ```bash
   pio device monitor -b 115200
   ```
