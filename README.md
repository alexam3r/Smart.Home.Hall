# Smart Home Hall — умный коридор на ESP8266

Прошивка контроллера «умного коридора» (актуальная итерация **Neon**, `neon-1.0.0`): LED-подсветка с плавным розжигом, тёплый пол с TPI-термостатом и защитой от аварий, неблокирующий опрос датчиков, управление и телеметрия по MQTT для Home Assistant и Node-RED, обновление по Wi-Fi (OTA).

> **Статус: итерация Neon завершена, проверена на железе и законсервирована (тег `neon-2026-12-13`).** 82 native-теста с ASan/UBSan зелёные; сборка `d1_mini` и `d1_mini_ota` без предупреждений; DHCP-имя `Smart.Hall` и прошивка по Wi-Fi (OTA) работают на плате. Новые правки — только по запросу.

## Возможности

- **Свет.** LED-лента 24 В (122 Вт): ШИМ 4 кГц / 10 бит, кривая CIE1931 с линейной интерполяцией в `PROGMEM`, пропорциональный плавный переход (2 с на 0→100%, мин. 150 мс), реверс с текущей точки.
- **Автосвет по движению.** PIR с прогревом 10 с и программным антидребезгом 60 мс включает свет и продлевает таймеры; бездействие выключает свет через 1 мин (авто) или 1 ч (защита).
- **Тёплый пол.** SSR-40 DA (600 Вт): диапазон уставки `25.0 … 35.0 °C`, аварийная отсечка перегрева `42.0 °C`, режим TPI (медленный ШИМ с окном 5 мин для точности ±0.1–0.2 °C) и классический гистерезис ±0.5 °C, детектор аномалий (`overheat`, `ssr_stuck_on`, `heater_no_response`), таймауты 1 ч / 12 ч.
- **Неблокирующие датчики.** DS18B20 (пол, 1-Wire, асинхронно, кэш адреса, допуск 2 случайных сбоев с быстрым ретраем 2 с), AM2320 (воздух, I²C, собственный 3-фазный драйвер `< 0.5 мс` без `delay()` и библиотек Adafruit), PIR.
- **Работа 24/7.** 64-битный счётчик времени (`micros64()`) — таймеры и `uptime` для MySQL никогда не переполняются через 24.85 / 49.71 суток.
- **MQTT и живучесть.** Разделённые топики `targetTemp` / `targetTemp_state`, LWT `availability`, диагностика `home/hall/diag`, автоматическая ресинхронизация состояний при реконнекте, `setSocketTimeout(2)`, 5-минутный watchdog с сохранением настроек в RTC-память (с CRC32).
- **OTA по Wi-Fi.** Прошивка без разборки корпуса через `ArduinoOTA` с паролем и принудительным отключением пола и света в момент старта заливки.

## Архитектура

```mermaid
flowchart TD
    subgraph ext["Внешний контур"]
        Ha["Home Assistant / Node-RED"]
        Broker["MQTT broker<br/>gateway:1883"]
    end

    subgraph net["Сеть и OTA"]
        Manager["NetworkManager<br/>Wi-Fi · MQTT · LWT · watchdog"]
        Ota["OtaManager<br/>ArduinoOTA · safe shutdown"]
    end

    subgraph core["Ядро (C++17 · native-тесты + ASan/UBSan)"]
        Router["MqttRouter · StatePublisher"]
        Light["LightController · Cie1931"]
        Floor["FloorThermostat<br/>TPI · гистерезис · аномалии"]
        Sensors["SensorManager · Am2320Protocol"]
        Format["TelemetryFormatter · DiagFormatter"]
        Rtc["RtcState (CRC32)"]
    end

    subgraph hal["HAL"]
        Pwm["ArduinoPwm (4 кГц · кэш)"]
        Relay["ArduinoRelay (SSR)"]
        HwSensors["ArduinoSensors · Am2320Driver"]
        EspRtc["EspRtcStorage"]
    end

    Broker <--> Ha
    Manager <--> Broker
    Manager --> Router
    Router --> Light
    Router --> Floor
    Light --> Router
    Floor --> Router
    Sensors --> Light
    Sensors --> Floor
    Sensors --> Format
    Light --> Format
    Floor --> Format
    Format --> Manager
    Light --> Pwm
    Floor --> Relay
    HwSensors --> Sensors
    Rtc --> EspRtc
    Ota -.->|"safe off"| Relay
    Ota -.->|"safe off"| Pwm
```

Чистое ядро в `src/core/` не зависит от Arduino, не использует `ArduinoJson` и `Adafruit` и проверяется хост-тестами `pio test -e native` с AddressSanitizer и UBSan.

## Железо

| Компонент | Подключение | Примечание |
|---|---|---|
| MCU | Wemos D1 Mini (ESP8266) | Платформа `espressif8266`, Arduino framework |
| Питание | 24 В → XL4015 → 5 В / L7812 → 12 В | 5 В для Wemos, 12 В для драйвера MOSFET |
| LED-лента 24 В, 122 Вт | **D7** (GPIO13) → TC4420 → IRFZ48N | ШИМ 4 кГц / 10 бит, 0 = выкл, 1023 = макс |
| Тёплый пол, SSR-40 DA 600 Вт | **D8** (GPIO15) через BS170 | Активный HIGH |
| DS18B20 (пол) | **D5** (GPIO14) | 1-Wire, трёхпроводное питание |
| AM2320 (воздух) | **D1** (GPIO5) — SCL, **D2** (GPIO4) — SDA | I²C, 100 кГц |
| PIR (движение) | **D6** (GPIO12) | Цифровой вход |

> ⚠️ Устройство коммутирует нагреватель 600 Вт через SSR и питается от 24 В. Программные защиты дополняют, но не заменяют аппаратную защиту.

## MQTT API

Префикс — `home/hall`, client ID — `ESP8266_Smart_Hall`, DHCP-имя хоста — `Smart.Hall`, брокер — `WiFi.gatewayIP():1883`.

### Команды (контроллер подписан, без retain)

| Топик | Payload | Описание |
|---|---|---|
| `home/hall/light/light` | `ON` / `OFF` | Мастер-выключатель света (строго `ON`/`OFF`) |
| `home/hall/light/brightness` | `1`…`100` | Яркость, % |
| `home/hall/light/moveDetection` | `ON` / `OFF` | Автосвет по движению |
| `home/hall/floor/floor` | `ON` / `OFF` | Мастер-выключатель пола |
| `home/hall/floor/moveDetection` | `ON` / `OFF` | Автопол по движению |
| `home/hall/floor/targetTemp` | `25.0`…`35.0` | Команда уставки пола, °C (вне диапазона / мусор отклоняются) |

### Состояния (контроллер публикует)

| Топик | Payload | Retain | Когда публикуется |
|---|---|---|---|
| `home/hall/availability` | `online` / `offline` | да | LWT при подключении / обрыве |
| `home/hall/light/light_state` | `ON` / `OFF` | да | Мгновенно при изменении состояния и при реконнекте |
| `home/hall/light/brightness_state` | `1`…`100` | да | По завершении перехода и при реконнекте |
| `home/hall/light/moveDetection_state` | `ON` / `OFF` | да | При смене режима и при реконнекте |
| `home/hall/light/move` | `ON` / `OFF` | нет | По фронтам PIR (после антидребезга 60 мс) |
| `home/hall/floor/floor_state` | `ON` / `OFF` | да | Мастер-состояние пола |
| `home/hall/floor/floor_heat_state` | `ON` / `OFF` | да | Только при переключении реле SSR |
| `home/hall/floor/moveDetection_state` | `ON` / `OFF` | да | При смене режима |
| `home/hall/floor/targetTemp_state` | `25.0`…`35.0` | да | Актуальная уставка пола (отдельный топик — без эхо-петли) |
| `home/hall/state` | JSON | нет | Телеметрия каждые 10 секунд |
| `home/hall/diag` | JSON | нет | Диагностика каждые 60 секунд |

### Телеметрия (`home/hall/state`, 10 с)

Строгий порядок ключей сохранён для парсера Node-RED / MySQL:

```json
{"light_state":"ON","light_move_state":"ON","floor_state":"ON","floor_move_state":"ON","floor_heat_state":"OFF","floor_temp":27.4,"air_temp":22.1,"air_hum":41.5,"pir_raw":false,"since_move_s":37,"uptime":86400,"heap":31240}
```

- `since_move_s` и `uptime` — 64-битные счётчики в секундах (не сбрасываются через 24.85 / 49.71 суток).
- Ошибки датчиков (`-127`, `85`, `< 5 °C` для пола, `NaN`/`Inf`) передаются как `null`.

### Диагностика (`home/hall/diag`, 60 с)

```json
{"fw":"neon-1.0.0","reset_reason":"External System","max_loop_us":420,"wifi_rssi":-58,"mqtt_reconnects":0,"ds_err":0,"am_err":0,"tpi_duty":50,"thermal_fault":"none","uptime_s":86400,"heap":31240}
```

Значения `thermal_fault`: `none`, `overheat` (≥ 42 °C), `ssr_stuck_on` (рост температуры при выключенном реле), `heater_no_response` (нагрев 100% > 25 мин без роста на 0.2 °C).

## Home Assistant

Актуальный пакет MQTT — [`docs/hall.yaml`](docs/hall.yaml): включает `targetTemp_state`, `availability` для всех сущностей и диагностические сенсоры (`RSSI`, `max_loop_us`, `tpi_duty`, `thermal_fault`). Подключается как `homeassistant/packages/hall.yaml`.

## Сборка, тесты и прошивка

```bash
export PATH="$HOME/.platformio/penv/bin:$PATH"

pio test -e native       # unit-тесты чистой логики с ASan/UBSan
pio run                  # сборка d1_mini
pio run -t upload        # прошивка по USB (921600 бод)
pio device monitor       # Serial 115200
```

### Прошивка по воздуху (OTA)

Подробная пошаговая инструкция для VS Code и CLI — в [`docs/ota-guide.md`](docs/ota-guide.md). После первичной заливки с `OTA_PASS` по USB:

- **В VS Code:** панель PlatformIO → **`d1_mini_ota`** → **`Upload`** (IP `10.10.11.3` и `OTA_PASS` из `include/Secrets.h` подставляются автоматически через `tools/ota_auth.py`).
- **В терминале:** `~/.platformio/penv/bin/pio run -e d1_mini_ota -t upload`.

### Секреты

Локальный файл `include/Secrets.h` (в `.gitignore`) создаётся из шаблона `include/Secrets.h.example`:

```cpp
#define WIFI_SSID "your-ssid"
#define WIFI_PASS "your-password"
#define MQTT_USER "mqtt-user"
#define MQTT_PASS "mqtt-password"
#define OTA_PASS  "your-ota-password"
```

Без `include/Secrets.h` прошивка собирается с заглушками и предупреждением (используется в GitHub Actions CI).

## Документация

- [`AGENTS.md`](AGENTS.md) — правила разработки, инварианты и контекст для AI-агентов (единый источник; `CLAUDE.md` импортирует его).
- [`PRD.md`](PRD.md) — техническое задание и принятые архитектурные решения.
- [`docs/ota-guide.md`](docs/ota-guide.md) — пошаговая инструкция прошивки по Wi-Fi (OTA).
- [`docs/hall.yaml`](docs/hall.yaml) — пакет Home Assistant.
- [`graphify-out/GRAPH_REPORT.md`](graphify-out/GRAPH_REPORT.md) — архитектурный граф проекта.
- [`docs/superpowers/plans/2026-12-13-neon-refactoring.md`](docs/superpowers/plans/2026-12-13-neon-refactoring.md) — план итерации Neon.
