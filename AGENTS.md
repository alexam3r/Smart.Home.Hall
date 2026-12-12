# AGENTS.md

Единый источник правил для AI-агентов (Claude Code, Antigravity, Codex, Cursor и др.), работающих с этим репозиторием. `CLAUDE.md` содержит только `@AGENTS.md`.

> **Коротко:** не менять пины, порядок ключей JSON `home/hall/state` и базовые инварианты безопасности. Перед и после любых изменений — `pio test -e native` (с ASan/UBSan) и `pio run`; после — `graphify update .`, актуализация документации и коммит.

---

## 1. О проекте

«Умный коридор» — модульная прошивка контроллера на **Wemos D1 Mini (ESP8266)** (актуальная итерация: **Neon**, `neon-1.0.0`, **проект законсервирован на теге `neon-2026-12-13`**, 82 native-теста зелёные, новые правки — только по запросу):

- **LED-подсветка 24 В (122 Вт):** ШИМ 4 кГц / 10 бит, кривая CIE1931 (LUT в `PROGMEM` с линейной интерполяцией), пропорциональный плавный переход (2 с для 0→100%, мин. 150 мс), реверс с текущей точки;
- **Тёплый пол (600 Вт, SSR-40 DA):** уставка жёстко `25.0 … 35.0 °C` (дефолт `30.0 °C`), отсечка перегрева `42.0 °C`, режим TPI (медленный ШИМ 5 мин для SSR) или классический гистерезис ±0.5 °C, детектор термических аномалий (`overheat`, `ssr_stuck_on`, `heater_no_response`), авторежим по движению;
- **Датчики:** DS18B20 (пол, 1-Wire, асинхронно, кэш `DeviceAddress`, допуск 2 случайных сбоев с быстрым ретраем 2 с), AM2320 (воздух, I²C, свой неблокирующий 3-фазный драйвер без `delay()` и библиотек Adafruit), PIR (прогрев 10 с с защёлкой + антидребезг 60 мс);
- **Время 24/7:** 64-битные миллисекунды (`micros64() / 1000ULL`) — без переполнений через 24.85 / 49.71 суток;
- **Сеть, MQTT и живучесть:** разделённые `targetTemp` (команда) и `targetTemp_state` (retained), LWT `home/hall/availability`, диагностика `home/hall/diag` каждые 60 с, ресинхронизация состояний при реконнекте, `setSocketTimeout(2)`, watchdog 5 мин с сохранением настроек (`targetTemp`, `moveDetection`) в RTC User Memory (с CRC32), `ArduinoOTA` по Wi-Fi с безопасным отключением нагрузок.

## 2. Источники правды и порядок чтения

| Приоритет | Файл | Назначение |
|---|---|---|
| 1 | `README.md` | Внешний контракт: пины, MQTT-топики, JSON-схемы, сборка, OTA |
| 2 | `PRD.md` | Требования, бизнес-логика и принятые решения (Argon + Neon) |
| 3 | `AGENTS.md` | Правила работы, архитектура, инварианты, OTA-контекст (этот файл) |
| 4 | `docs/ota-guide.md` | Подробная пошаговая инструкция прошивки по Wi-Fi (OTA) |
| 5 | `docs/hall.yaml` | Рабочий MQTT-пакет Home Assistant |
| 6 | `graphify-out/GRAPH_REPORT.md` | Карта модулей и связей (читать перед вопросами об архитектуре) |
| — | `docs/main.cpp` | Исторический легаси-монолит (архив эталонного поведения, вне сборки) |

Перед началом работы всегда проверяй `git status` и `git log --oneline -5`.

## 3. Структура проекта

- `src/main.cpp` — composition root: сборка модулей, 64-битные часы, замер `max_loop_us`, телеметрия, диагностика, RTC и OTA.
- `src/NetworkManager.cpp` + `include/NetworkManager.h` — Wi-Fi/MQTT, LWT, `setSocketTimeout(2)`, backoff 25 с / 5 с, watchdog 5 мин.
- `src/core/` + `include/core/` — чистая логика C++17 без Arduino (100% тестируется в `native`):
  - `TimeUtils.h`, `SensorLimits.h`, `Cie1931` (+ `Cie1931Table.h`), `LightController`, `FloorThermostat` (TPI + гистерезис + аномалии), `SensorManager`, `Am2320Protocol`, `MqttRouter`, `StatePublisher`, `TelemetryFormatter` (`snprintf`, без `ArduinoJson`), `DiagFormatter`, `RtcState` (CRC32).
- `src/hal/` + `include/hal/` — тонкие аппаратные адаптеры: `ArduinoPwm` (с кэшем `lastDuty_`), `ArduinoRelay`, `Am2320Driver`, `ArduinoSensors` (кэш `DeviceAddress`), `EspRtcStorage`, `OtaManager`.
- `include/Config.h`, `include/MqttTopics.h` — `inline constexpr` константы.
- `include/Secrets.h.example` — шаблон секретов (`WIFI_SSID`, `WIFI_PASS`, `MQTT_USER`, `MQTT_PASS`, `OTA_PASS`). Реальный `include/Secrets.h` в `.gitignore`.
- `test/` — native-тесты (Unity + ASan/UBSan): `smoke`, `cie`, `light`, `floor`, `sensors`, `am2320`, `mqtt_router`, `telemetry`, `diag`, `rtc_state`.
- `.github/workflows/ci.yml` — CI: `pio test -e native` + `pio run -e d1_mini`.

## 4. Команды разработки и проверки

PlatformIO и graphify могут быть не в `PATH`:

```bash
export PATH="$HOME/.platformio/penv/bin:$HOME/.local/bin:$PATH"

pio test -e native       # unit-тесты чистой логики с ASan/UBSan
pio run                  # сборка d1_mini — обязательна перед каждым коммитом
pio run -t upload        # прошивка по USB (921600 бод)
pio device monitor       # Serial 115200 + декодер исключений ESP8266
graphify update .        # обновить архитектурный граф (локально, без LLM)
```

## 5. Прошивка по воздуху (OTA) — контекст для ответов владельцу

Если владелец спрашивает, как прошить плату по Wi-Fi (OTA), давай готовые шаги из `docs/ota-guide.md`:

1. **Окружение владельца:** VS Code + PlatformIO IDE, рабочая директория `/home/coe/Projects/Smart.Home.Hall`, IP платы `10.10.11.3` (MikroTik RB5009, DHCP Active Host Name: `Smart.Hall`), mDNS-имя OTA: `hall-esp8266`. Бинарник PlatformIO: `~/.platformio/penv/bin/pio` (в системном `PATH` не прописан).
2. **Первичная настройка (1 раз по USB):** добавить `#define OTA_PASS "..."` в локальный `include/Secrets.h` и залить прошивку по USB (`d1_mini → Upload and Monitor` в VS Code). Без `OTA_PASS` OTA безопасно отключён.
3. **Повседневная прошивка по Wi-Fi (в VS Code):** в `platformio.ini` есть готовое окружение `d1_mini_ota` (`upload_port = 10.10.11.3`, скрипт `tools/ota_auth.py` сам подставляет `OTA_PASS` из `include/Secrets.h`):
   - В интерфейсе VS Code: **PlatformIO → PROJECT TASKS → `d1_mini_ota` → `Upload`**.
   - Или в терминале: `~/.platformio/penv/bin/pio run -e d1_mini_ota -t upload`.
4. **При блокировке файрволом Linux:** добавить `upload_flags = --host_port=3232` в `[env:d1_mini_ota]` и разрешить входящий TCP `3232` с `10.10.11.3`.
5. **Безопасность:** `OtaManager` в `onStart` принудительно выключает SSR пола (`D8 = LOW`) и LED-ленту (`D7 = 0`).

## 6. Железо и пины (не менять)

| Компонент | Пин Wemos | GPIO | Примечание |
|---|---|---|---|
| LED-лента 24 В, 122 Вт | D7 | 13 | PWM 4 кГц / 10 бит → TC4420 → IRFZ48N; 0 = выкл, 1023 = макс. |
| Тёплый пол, SSR-40 DA 600 Вт | D8 | 15 | Через BS170; активный HIGH. |
| DS18B20 (пол) | D5 | 14 | 1-Wire, трёхпроводное питание. |
| AM2320 (воздух) | D1 / D2 | 5 / 4 | I²C: SCL / SDA (100 кГц). |
| PIR (движение) | D6 | 12 | Цифровой вход. |

Питание: 24 В → XL4015 → 5 В (Wemos); 24 В → L7812 → 12 В (драйвер MOSFET).

## 7. MQTT-контракт и инварианты

База — `home/hall`, client ID — `ESP8266_Smart_Hall`, брокер — `WiFi.gatewayIP():1883`. Полная таблица — в `README.md`.

Ключевые инварианты:

- **Разделённая уставка пола:** команда `home/hall/floor/targetTemp` (без retain), состояние `home/hall/floor/targetTemp_state` (retain=true). Диапазон `25.0 … 35.0 °C`; мусор (`nan`, `inf`, вне диапазона) отклоняется без сброса таймера.
- **LWT доступность:** `home/hall/availability` (`"online"` / `"offline"`, retain=true).
- **Публикации только из `loop()`:** `StatePublisher` накапливает грязные флаги и отправляет их вне MQTT-callback; при старте и каждом реконнекте состояния публикуются **до** `subscribeAll()`.
- **Порядок ключей JSON `home/hall/state` (каждые 10 с, без retain) критичен для Node-RED/MySQL:**
  ```text
  light_state, light_move_state, floor_state, floor_move_state, floor_heat_state,
  floor_temp, air_temp, air_hum, pir_raw, since_move_s, uptime, heap
  ```
  Ошибки датчиков (`-127`, `85`, `< 5 °C` для пола, `NaN`/`Inf`) → строго `null`.
- **Диагностика `home/hall/diag` (каждые 60 с, без retain):** `fw`, `reset_reason`, `max_loop_us`, `wifi_rssi`, `mqtt_reconnects`, `ds_err`, `am_err`, `tpi_duty`, `thermal_fault`, `uptime_s`, `heap`.
- **Безопасный старт:** при подаче питания всё `OFF`, уставка `30.0 °C`, PIR игнорируется первые 10 с (защёлка). При 5-минутном сетевом watchdog-ребуте `targetTemp` и режимы `moveDetection` восстанавливаются из RTC-памяти (с CRC32), а физические выходы (`light_state`, `floor_state`, `floor_heat_state`) всегда стартуют в `OFF`.
- **Ловушка Home Assistant:** `userBrightness_` сбрасывается в `100` **только при `OFF`**; `ON` использует текущее значение.
- **Раздельные таймеры:** PIR сбрасывает оба; валидные команды света — только свет; валидные команды пола — только пол.
- **Fail-safe пола:** отсечка перегрева `>= 42.0 °C`; 3 подряд невалидных чтения DS18B20 или отсутствие свежих данных > 90 с выключают нагрев, сохраняя мастер-режим.
- **Неблокирующий `loop()`:** никаких `delay()` в основном цикле; бюджет итерации — единицы миллисекунд.

## 8. Соглашения по коду, безопасности и Git

- C++17 (`-std=gnu++17`), `-Wall -Wextra -Werror=return-type`, отступ 4 пробела, UTF-8, LF; без RTTI/исключений и без `String`/аллокаций в `loop()`.
- Комментарии и Serial-логи — по-русски; строковые литералы логов — через `F()` / `PSTR()`; константы в заголовках — `inline constexpr`.
- Секреты (`WIFI_SSID`, `WIFI_PASS`, `MQTT_USER`, `MQTT_PASS`, `OTA_PASS`) — только в `include/Secrets.h` (в `.gitignore`). Никогда не логировать пароли и не коммитить их.
- Коммиты — осмысленный императив с областью (`feat(neon): ...`, `fix(floor): ...`, `docs: ...`). Не переписывать историю (`rebase`, `push --force`) без разрешения.
- Рабочий процесс для крупных изменений: планирование (скиллы `brainstorming` / `writing-plans`), поэтапная реализация, после каждого блока — `pio test -e native`, `pio run`, `graphify update .`, коммит и честный отчёт (отдельно указывать, что проверено сборкой/тестами, а что — на железе).
