# План реализации итерации Neon

> **For agentic workers:** REQUIRED SUB-SKILL: Use `superpowers:subagent-driven-development` (рекомендовано, с привлечением субагентов на младших моделях для изолированных задач) или `superpowers:executing-plans` для пошагового выполнения. Шаги отмечаются чекбоксами (`- [ ]`).

**Goal:** Закрыть все критические и средние баги аудита прошивки «Умный коридор» (безопасность 600 Вт обогревателя, MQTT-осцилляция, 15-с таймаут `PubSubClient`, 112–300 мс блокировки `AM2320`, rollover 24.85/49.71 суток), внедрить все утверждённые новации (OTA, LWT, RTC-память, диагностика, TPI, детектор аномалий, CI) и привести документацию и граф `graphify` в актуальное состояние.

**Architecture:** Вся новая логика (парсинг/маршрутизация MQTT-команд, CRC16/декодирование AM2320, 64-битное время, TPI-регулятор и детектор термических аномалий, структура RTC с CRC32, форматирование телеметрии и диагностики) живёт в чистом C++ в `src/core/` без зависимостей от Arduino и тестируется на хосте через `pio test -e native` (с ASan/UBSan). Аппаратные адаптеры в `src/hal/` (`ArduinoPwm`, `ArduinoRelay`, `ArduinoSensors`, `Am2320Driver`, `EspRtcStorage`, `OtaManager`) реализуют тонкий слой поверх ESP8266. `NetworkManager` не вызывает `publish()` из MQTT-callback — все исходящие статусы отправляются из `loop()` через грязные флаги (`StatePublisher`), что заодно даёт автоматическую ресинхронизацию после реконнекта.

**Tech Stack:** C++17 (`-std=gnu++17`), PlatformIO (`d1_mini` + `native`), ESP8266 Arduino core 3.3.0 (`micros64()`, `ArduinoOTA`, `ESP.rtcUserMemory*`), `PubSubClient` 2.8, `OneWire` 2.3.8, `DallasTemperature` 3.11, Unity. Библиотеки `Adafruit AM2320`, `Adafruit Unified Sensor`, `Adafruit BusIO` и `ArduinoJson` удаляются.

**Spec:** Отчёт аудита и решения владельца (2026-12-13), `PRD.md`, `AGENTS.md`, `README.md`, `docs/hall.yaml`.

> **Статус:** все 4 этапа выполнены и проверены (`82/82` native-тестов с ASan/UBSan, `d1_mini` + `d1_mini_ota` без предупреждений, OTA и прошивка подтверждены на железе). Проект законсервирован на теге `neon-2026-12-13`.

## Global Constraints

- **Железо и пины (не менять):** Wemos D1 Mini (ESP8266); D7/GPIO13 — ШИМ ленты (4 кГц, 0…1023, прямая логика), D8/GPIO15 — SSR пола (активный HIGH), D5/GPIO14 — DS18B20, D6/GPIO12 — PIR, D1/GPIO5 — SCL, D2/GPIO4 — SDA.
- **Тайминги:** PIR-прогрев 10 с, антидребезг PIR 60 мс; свет 60 с / 3600 с, переход CIE1931 пропорционально дельте (2 с для 0→100%, мин. 150 мс), шаг 20 мс; пол 3600 с / 43200 с, fail-safe 90 с; AM2320 15 с (неблокирующий); DS18B20 30 с + 850 мс; телеметрия 10 с; диагностика 60 с; MQTT retry 5 с, Wi-Fi reconnect 25 с, watchdog ребут 5 мин.
- **Уставка пола (унифицирована с HA):** жёсткий диапазон **`25.0 … 35.0 °C`**, дефолт **`30.0 °C`**, абсолютная программная отсечка перегрева **`42.0 °C`**.
- **MQTT-контракт Neon:** база `home/hall`, client ID `ESP8266_Smart_Hall`.
  - Разделённая уставка: команда `home/hall/floor/targetTemp` (без retain), состояние `home/hall/floor/targetTemp_state` (retain=true).
  - Доступность (LWT): `home/hall/availability` (`"online"` / `"offline"`, retain=true).
  - Диагностика: `home/hall/diag` (JSON каждые 60 с, retain=false).
  - **Священный JSON телеметрии `home/hall/state` (порядок ключей для Node-RED/MySQL НЕ МЕНЯТЬ):** `light_state, light_move_state, floor_state, floor_move_state, floor_heat_state, floor_temp, air_temp, air_hum, pir_raw, since_move_s, uptime, heap`. Поля `since_move_s` и `uptime` — 64-битные целые (`uint64_t`), не сбрасываются через 24.85 / 49.71 суток.
- **Безопасность:** секреты (`WIFI_SSID`, `WIFI_PASS`, `MQTT_USER`, `MQTT_PASS`, `OTA_PASS`) только в локальном `include/Secrets.h` (в `.gitignore`). Если `OTA_PASS` не задан в старом `Secrets.h`, сборка проходит с предупреждением, OTA безопасно не запускается.
- **Неблокирующий `loop()`:** никаких `delay()` в основном цикле, максимальная итерация `< 2 мс` в штатном режиме (кроме редкого TCP connect с жёстким таймаутом 2 с).
- **Стиль кода:** C++17, отступ 4 пробела, UTF-8, LF, комментарии и Serial-логи на русском, `-Wall -Wextra -Werror=return-type`.
- **Ворота каждого этапа:** `pio test -e native`, `pio run`, `graphify update .`, осмысленный коммит (+ пуш), отчёт и **пауза** до команды владельца.

## Review Focus

1. **Токсичные MQTT-пейлоады на 600 Вт обогревателе.** `"nan"`, `"inf"`, `"-inf"`, `""`, `"300"`, `"24.9"`, `"35.1"`, `"abc"` в `floor/targetTemp` и мусор (`"on"`, `"1"`, `""`) в `light/light`, `floor/floor`, `brightness` должны отклоняться без изменения состояния, без сброса таймеров и без MQTT-петли (тесты в Task 1.2 и Task 1.3).
2. **Порядок подключения и реконнект MQTT.** При старте с чужим retained-значением и при обрыве связи с последующим реконнектом не должно быть эхо-осцилляции, а все актуальные состояния контроллеров обязаны перепубликоваться в HA (тесты в Task 1.3 и Task 1.4).
3. **Аптайм > 50 суток и помехи датчиков.** При `nowMs > 2^32` (49.71 суток) и простое > 24.85 суток `uptime` и `since_move_s` растут монотонно, PIR не уходит повторно в прогрев, одиночный сбой DS18B20 (`-127`/`85`/`0`) не хлопает реле (ретрай 2 с), а 3 подряд сбоя или 90 с устаревания гарантированно гасят нагрев (тесты в Task 2.1 и Task 2.2).
4. **Невалидный `float` в телеметрии и CRC AM2320.** Битый CRC16, обрезанный кадр или температура вне `[-40, 80] °C` от AM2320 должны возвращать ошибку; случайный `NaN`/`Inf` при `valid=true` в `TelemetryFormatter` обязан сериализоваться как `null`, никогда как `"nan"` (тесты в Task 2.3 и Task 3.2).
5. **Аварийные сценарии пола и холодный/горячий рестарт.** Пробой SSR (температура растёт при `heat=OFF`), обрыв ТЭНа (нагрев ON > 25 мин без роста на `0.2 °C`), перегрев ≥ `42 °C`, битый CRC в RTC-памяти (холодный старт → всё в `OFF`/`30.0`) vs валидный watchdog-флаг в RTC (восстанавливает `targetTemp` и режимы `moveDetection`, но физические выходы строго `OFF`) (тесты в Task 4.1 и Task 4.2).

---

## File Structure

```text
.github/workflows/ci.yml           CI: pio test -e native (ASan/UBSan) + pio run
platformio.ini                     d1_mini + native, -Wall -Wextra, без Adafruit/ArduinoJson
AGENTS.md                          единый источник правил (включая бывший CLAUDE.md + OTA-контекст)
CLAUDE.md                          минимальная обёртка: только @AGENTS.md
PRD.md                             актуализированные требования (Neon)
README.md                          актуальный контракт Neon + раздел OTA
docs/
  hall.yaml                        HA-пакет: targetTemp_state, availability, diag-сенсоры
  ota-guide.md                     подробная пошаговая инструкция прошивки по Wi-Fi (OTA)
  superpowers/plans/
    2026-12-13-neon-refactoring.md этот план
include/
  Config.h                         inline constexpr константы, границы 25..35/42 °C, TPI, OTA, диагностика
  MqttTopics.h                     inline constexpr топики (+ targetTemp_state, availability, diag)
  Secrets.h.example                + OTA_PASS
  NetworkManager.h                 Wi-Fi/MQTT, LWT, backoff, resync, счётчик реконнектов
  core/
    TimeUtils.h                    elapsedMs(uint64_t now, uint64_t since)
    MqttRouter.h                   IMqttCommandSink + чистый парсер/валидатор команд
    StatePublisher.h               отложенная публикация состояний из loop() + markAllDirty()
    Am2320Protocol.h               CRC16 + декодирование 8-байтного кадра AM2320 + валидация
    Cie1931.h / Cie1931Table.h     самодостаточная LUT + cie1931Interpolated(float)
    LightController.h              uint64_t время, пропорциональный фейд, onMotionModeChanged
    FloorThermostat.h              uint64_t, [25..35], отсечка 42 °C, TPI, детектор аномалий
    SensorLimits.h                 границы DS18B20 и AM2320
    SensorManager.h                uint64_t, floorSampleSeq, ретраи, троттлинг, PIR debounce/latch
    TelemetryFormatter.h           snprintf JSON без ArduinoJson, isfinite(), uint64_t
    DiagFormatter.h                JSON для home/hall/diag
    RtcState.h                     структура настроек с magic + CRC32 (тестируется на хосте)
  hal/
    ArduinoPwm.h                   кэш lastDuty_
    ArduinoRelay.h                 безопасный SSR
    Am2320Driver.h                 3-фазный неблокирующий FSM поверх Wire
    ArduinoSensors.h               кэш DeviceAddress DS18B20 + Am2320Driver + PIR
    EspRtcStorage.h                обёртка ESP.rtcUserMemoryRead/Write
    OtaManager.h                   ArduinoOTA + безопасное отключение реле/ШИМ в onStart
src/
  main.cpp                         composition root, micros64()/1000, max_loop_us, OTA, RTC
  NetworkManager.cpp
  core/                            реализации всех core-модулей
  hal/                             реализации всех hal-модулей
test/
  test_smoke/                      константы и топики
  test_mqtt_router/                парсинг, мусор, NaN/Inf, границы, StatePublisher
  test_am2320/                     CRC16, положительные/отрицательные T, ошибки кадра
  test_cie/                        endpoints, монотонность, линейная интерполяция
  test_light/                      пропорциональный фейд, реверс, >50 суток аптайм
  test_floor/                      [25..35], 42 °C cutoff, TPI, детектор аномалий, >50 суток
  test_sensors/                    ретраи 3×, троттлинг, PIR debounce + latch, floorSampleSeq
  test_telemetry/                  порядок ключей, isfinite(), uint64_t uptime > 2^32
  test_diag/                       формат home/hall/diag
  test_rtc_state/                  CRC32, cold-boot vs watchdog-restore
```

---

# Этап 1. Критическая безопасность и MQTT (C1, C2, H1, H5, M4-часть)

> **Цель этапа:** устранить риск зависания 600 Вт обогревателя на `NaN`/невалидной уставке, полностью исключить MQTT ping-pong разделением `targetTemp` и `targetTemp_state`, ограничить таймаут `PubSubClient` до 2 с, вынести разбор команд и очередь публикаций в тестируемое ядро, починить `WiFi.reconnect()` и вернуть логи сети.

## Task 1.1: Константы Neon, `inline constexpr` топики и шаблон `Secrets.h.example`

**Files:**
- Modify: `include/Config.h`
- Modify: `include/MqttTopics.h`
- Modify: `include/Secrets.h.example`
- Modify: `test/test_smoke/test_smoke.cpp`

**Interfaces:**
- Produces:
  - В `namespace cfg`: `inline constexpr char MQTT_CLIENT_ID[]`, `inline constexpr char FW_VERSION[] = "neon-1.0.0"`, `inline constexpr char OTA_HOSTNAME[] = "hall-esp8266"`, `FLOOR_MIN_TARGET_C = 25.0f`, `FLOOR_MAX_TARGET_C = 35.0f`, `FLOOR_HARD_MAX_TEMP_C = 42.0f`, `MQTT_PORT = 1883`, `MQTT_SOCKET_TIMEOUT_S = 2`, `WIFI_RECONNECT_MS = 25000`, `PIR_DEBOUNCE_MS = 60`, `FLOOR_READY_POLL_MS = 25`, `FLOOR_MAX_INVALID_STREAK = 3`, `SENSOR_LOG_INTERVAL_MS = 5000`, `DIAG_INTERVAL_MS = 60000`, `LIGHT_MIN_FADE_MS = 150`.
  - В `namespace mqtt`: все строки — `inline constexpr char ...[]`; вместо `FLOOR_TARGET` — `FLOOR_TARGET_CMD[] = "home/hall/floor/targetTemp"` и `FLOOR_TARGET_STATE[] = "home/hall/floor/targetTemp_state"`; добавлены `AVAILABILITY[] = "home/hall/availability"` и `DIAG_STATE[] = "home/hall/diag"`.

- [ ] **Step 1: Обновить `test_smoke.cpp` проверками новых констант и разделённых топиков**
  Проверить `cfg::FLOOR_MIN_TARGET_C == 25.0f`, `cfg::FLOOR_MAX_TARGET_C == 35.0f`, `cfg::FLOOR_HARD_MAX_TEMP_C == 42.0f`, `cfg::MQTT_SOCKET_TIMEOUT_S == 2`, `mqtt::FLOOR_TARGET_CMD`, `mqtt::FLOOR_TARGET_STATE`, `mqtt::AVAILABILITY`, `mqtt::DIAG_STATE`.
- [ ] **Step 2: Запустить `pio test -e native -f test_smoke` и убедиться, что падает на компиляции**
- [ ] **Step 3: Обновить `include/Config.h`, `include/MqttTopics.h`, `include/Secrets.h.example`**
  В `Secrets.h.example` добавить `#define OTA_PASS "your-ota-password"`.
- [ ] **Step 4: Обновить ссылку `mqtt::FLOOR_TARGET` → `mqtt::FLOOR_TARGET_CMD` в `NetworkManager.cpp` (временно для зелёной сборки) и прогнать `pio test -e native -f test_smoke`**
  Expected: PASS.

## Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`)

**Files:**
- Modify: `include/core/FloorThermostat.h`
- Modify: `src/core/FloorThermostat.cpp`
- Modify: `test/test_floor/test_floor.cpp`
- Modify: `src/main.cpp` (обновить `kFloorConfig` и `SerialFloorObserver`)

**Interfaces:**
- Produces:
  - `IFloorObserver`: добавить `virtual void onMotionModeChanged(bool on) = 0;` и `virtual void onTargetChanged(float targetC) = 0;`.
  - `FloorConfig`: добавить `float minTargetC; float maxTargetC; float hardMaxTempC;`.
  - `bool FloorThermostat::setTarget(float targetC, uint32_t now);` (возвращает `false` при `NaN`/`Inf`/выходе за `[minTargetC, maxTargetC]`, не меняет `target_` и не сбрасывает `lastActivityMs_`).

- [ ] **Step 1: Написать падающие тесты в `test/test_floor/test_floor.cpp`**
  - `test_target_rejects_nan_inf_and_out_of_range`: при `heat == true` передача `NAN`, `INFINITY`, `-INFINITY`, `24.9f`, `35.1f`, `300.0f` возвращает `false`, `target()` остаётся прежним, `lastActivityMs_` не сбрасывается (таймаут всё ещё срабатывает в срок).
  - `test_target_quantizes_to_tenths_and_notifies_observer`: `28.54f` → `28.5f`, `observer.targetChanges == 1`; повтор `28.5f` не шлёт лишний `onTargetChanged`, но сбрасывает таймер.
  - `test_hard_max_temp_turns_heat_off_unconditionally`: при `target == 35.0f`, `floorTemp == 42.0f` нагрев мгновенно `false` даже если `heat_` был `true`.
  - `test_motion_mode_notifies_observer`: `setMotionMode(true)` вызывает `onMotionModeChanged(true)`.
- [ ] **Step 2: Прогнать `pio test -e native -f test_floor` — убедиться, что падает**
- [ ] **Step 3: Реализовать изменения в `FloorThermostat.h/.cpp` и обновить `kFloorConfig` / `SerialFloorObserver` в `src/main.cpp`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_floor`**
  Expected: все тесты `test_floor` PASS.

## Task 1.3: Чистые `core/MqttRouter` и `core/StatePublisher` + native-тесты

**Files:**
- Create: `include/core/MqttRouter.h`
- Create: `src/core/MqttRouter.cpp`
- Create: `include/core/StatePublisher.h`
- Create: `src/core/StatePublisher.cpp`
- Create: `test/test_mqtt_router/test_mqtt_router.cpp`

**Interfaces:**
- Produces:
  - `class IMqttCommandSink` (переносится сюда из `NetworkManager.h`; методы `onLightPower`, `onLightBrightness`, `onLightMotionMode`, `onFloorPower`, `onFloorMotionMode`, `onFloorTargetTemp`).
  - `class MqttRouter`: `explicit MqttRouter(IMqttCommandSink& sink); bool dispatch(const char* topic, const uint8_t* payload, size_t length);`
    - Топики булевых команд принимают строго `"ON"` или `"OFF"`; любой другой payload возвращает `false` без вызова `sink_`.
    - `LIGHT_BRIGHTNESS_CMD`: `strtol` с проверкой `endptr` (разрешены хвостовые пробелы, запрещены буквы/пустая строка), clamp `[1, 100]`.
    - `FLOOR_TARGET_CMD`: `strtof` с проверкой `endptr` и `std::isfinite` и диапазона `[cfg::FLOOR_MIN_TARGET_C, cfg::FLOOR_MAX_TARGET_C]`; любой мусор (`""`, `"nan"`, `"inf"`, `"300"`, `"20"`) возвращает `false`.
  - `class IMqttPublisher { public: virtual ~IMqttPublisher() = default; virtual bool publish(const char* topic, const char* payload, bool retained) = 0; };`
  - `class StatePublisher`: хранит битовую маску грязных топиков (`LightState`, `Brightness`, `LightMotion`, `FloorState`, `FloorHeat`, `FloorMotion`, `FloorTarget`, `PirMove`) + актуальные значения; методы `mark*()`, `markAllDirty()`, `flush(IMqttPublisher& pub)` (вызывается из `loop()`, НЕ из callback; при ошибке `publish()` оставляет флаг грязным для повтора).

- [ ] **Step 1: Написать падающие тесты `test/test_mqtt_router/test_mqtt_router.cpp`**
  - Валидные команды всех 6 топиков (`ON`, `OFF`, яркость `1`/`50`/`100`/`150→100`/`0→1`, уставка `25.0`/`30.5`/`35.0`).
  - Отклонение мусора: `""`, `"on"`, `"1"`, `"abc"` для булевых; `""`, `"abc"`, `"50x"` для яркости; `""`, `"nan"`, `"inf"`, `"-inf"`, `"24.9"`, `"35.1"`, `"300"`, `"28.5abc"` для `targetTemp`.
  - Тесты `StatePublisher`: `flush()` публикует только грязные топики (`FLOOR_TARGET_STATE`, не `FLOOR_TARGET_CMD`!), форматирует `targetTemp_state` как `"%.1f"`, `markAllDirty()` публикует полный снимок состояния (ресинхронизация после реконнекта), при возврате `false` от `publish()` флаг остаётся грязным.
- [ ] **Step 2: Прогнать `pio test -e native -f test_mqtt_router` — убедиться, что падает**
- [ ] **Step 3: Реализовать `MqttRouter` и `StatePublisher`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_mqtt_router`**
  Expected: PASS.

## Task 1.4: Рефакторинг `NetworkManager` + интеграция в `main.cpp` + обновление `docs/hall.yaml`

**Files:**
- Modify: `include/NetworkManager.h`
- Modify: `src/NetworkManager.cpp`
- Modify: `include/core/LightController.h` (добавить `onMotionModeChanged` в `ILightObserver` для симметрии)
- Modify: `src/core/LightController.cpp`
- Modify: `test/test_light/test_light.cpp`
- Modify: `src/main.cpp`
- Modify: `docs/hall.yaml`

**Interfaces:**
- Consumes: `MqttRouter`, `StatePublisher`, `IMqttPublisher`.
- Produces:
  - `NetworkManager` реализует `IMqttPublisher`, принимает `INetworkEvents*` (опционально: `onMqttConnected(bool firstConnect)`, `onWatchdogReboot()`), имеет `uint32_t reconnectCount() const`.

- [ ] **Step 1: Обновить `ILightObserver` (`onMotionModeChanged`) и тесты `test_light`**
- [ ] **Step 2: Переписать `NetworkManager.h/.cpp`:**
  - `begin()`: `WiFi.persistent(false)`, `WiFi.mode(WIFI_STA)`, `WiFi.setAutoReconnect(true)`, `WiFi.begin(...)`, `client_.setSocketTimeout(cfg::MQTT_SOCKET_TIMEOUT_S)`, `client_.setBufferSize(cfg::TELEMETRY_BUFFER_SIZE)` с проверкой и логом, `wifiClient_.setTimeout(2000)`.
  - `update()`:
    - При `!wifiUp`: watchdog 5 мин → вызвать `onWatchdogReboot()`, `delay(50)`, `ESP.restart()`. Ручной `WiFi.reconnect()` не чаще `cfg::WIFI_RECONNECT_MS` (25 с) и не раньше 25 с от старта.
    - Перед `client_.connect()`: проверить `IPAddress gw = WiFi.gatewayIP(); if (gw == IPAddress(0, 0, 0, 0)) return;`.
    - При успешном `connect()`: **сначала** вызвать `onMqttConnected(firstConnect)` (в `main.cpp` делает `statePublisher.markAllDirty(); statePublisher.flush(network);`, чтобы все актуальные состояния, включая `targetTemp_state = 30.0`, ушли ДО подписки!), и **только потом** `subscribeAll()`.
    - Инкрементировать `reconnectCount_` при каждом повторном подключении (после первого).
    - `handleMessage()`: делегирует в `MqttRouter::dispatch()` — никакого `publish()` внутри callback!
    - Лаконичные Serial-логи (`[NET]`, `[MQTT]`).
- [ ] **Step 3: Обновить `src/main.cpp`:**
  - Наблюдатели `LightObserver` и `FloorObserver` только обновляют `StatePublisher` (не вызывают `network.publish()` напрямую).
  - В `loop()` после `light.update()` и `floorThermostat.update()` вызывать `statePublisher.flush(network)`.
  - В `onWatchdogReboot()`: принудительно `relay.writeRelay(false); pwm.writeDuty(0); Serial.println(F("[NET] Watchdog 5m reboot"));`.
- [ ] **Step 4: Обновить `docs/hall.yaml`:**
  - `temperature_command_topic: "home/hall/floor/targetTemp"`
  - `temperature_state_topic: "home/hall/floor/targetTemp_state"`
- [ ] **Step 5: Block 1 Gate — проверка, граф, коммит и ПАУЗА**
  ```bash
  export PATH="$HOME/.platformio/penv/bin:$HOME/.local/bin:$PATH"
  pio test -e native && pio run && graphify update .
  ```
  Сделать коммит `feat(neon): этап 1 — безопасность уставки, разделение targetTemp_state, MqttRouter и надёжный NetworkManager`, отправить отчёт владельцу и **дождаться команды** перед Этапом 2.

---

# Этап 2. Датчики, детерминированный `loop()` (< 2 мс) и 64-битное время (H2, H3, H4, M1, M3)

> **Цель этапа:** убрать 112–300 мс блокировки `Adafruit_AM2320` (заменить на свой 3-фазный неблокирующий драйвер), кэшировать адрес DS18B20 и троттлить опрос готовности, починить работу `FLOOR_STALE_TIMEOUT_MS` через допуск 3 быстрых ретраев, добавить антидребезг PIR и перевести всю логику времени на `uint64_t` (`micros64() / 1000ULL`), навсегда убрав проблемы 24.85 / 49.71 суток.

## Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`

**Files:**
- Create: `include/core/TimeUtils.h`
- Modify: `include/core/LightController.h`, `src/core/LightController.cpp`
- Modify: `include/core/FloorThermostat.h`, `src/core/FloorThermostat.cpp`
- Modify: `include/core/SensorManager.h`, `src/core/SensorManager.cpp`
- Modify: `include/core/TelemetryFormatter.h`, `src/core/TelemetryFormatter.cpp`
- Modify: `src/main.cpp`
- Modify: `test/test_light/test_light.cpp`, `test/test_floor/test_floor.cpp`, `test/test_sensors/test_sensors.cpp`, `test/test_telemetry/test_telemetry.cpp`

**Interfaces:**
- Produces:
  - `inline uint64_t argon::elapsedMs(uint64_t now, uint64_t since) { return now >= since ? (now - since) : 0ULL; }`
  - Все методы `update(uint64_t now)`, `setPower(..., uint64_t now)` и т.д. в `LightController`, `FloorThermostat`, `SensorManager` принимают `uint64_t`.
  - В `SensorSnapshot`: `uint64_t floorSampleMs = 0`, `uint64_t lastMotionMs = 0`, `uint32_t floorSampleSeq = 0`, `uint32_t floorErrorCount = 0`, `uint32_t airErrorCount = 0`.
  - В `TelemetryData`: `uint64_t sinceMoveS`, `uint64_t uptimeS`.
  - В `main.cpp`: helper `uint64_t nowMs() { return micros64() / 1000ULL; }`; отслеживание сэмплов пола по `snapshot.floorSampleSeq != lastFloorSampleSeq`.

- [ ] **Step 1: Добавить тесты на `now > 0xFFFFFFFFULL` (50+ суток) и простой > 25 суток в `test_light`, `test_floor`, `test_sensors`, `test_telemetry`**
  Проверить: при старте/простое на `t = 5000000000ULL` (>57 суток) `secondsSinceActivity()` возвращает точное число секунд (не 0), PIR не возвращается в warmup, `uptime` сериализуется в JSON без обрезания (например `5000000`).
- [ ] **Step 2: Реализовать `TimeUtils.h` и перевести модули `core/` и `main.cpp` на `uint64_t`**
- [ ] **Step 3: Прогнать `pio test -e native` и `pio run`**
  Expected: PASS.

## Task 2.2: Улучшение `SensorManager` (ретраи DS18B20, троттлинг `isFloorConversionReady`, защёлка PIR + антидребезг 60 мс)

**Files:**
- Modify: `include/core/SensorManager.h`
- Modify: `src/core/SensorManager.cpp`
- Modify: `src/main.cpp`
- Modify: `test/test_sensors/test_sensors.cpp`

**Interfaces:**
- Produces:
  - `SensorConfig`: добавить `uint32_t floorReadyPollMs; uint8_t floorMaxInvalidStreak; uint32_t pirDebounceMs;`.
  - `ISensorBus`: для неблокирующего AM2320 заменить синхронный `readAir` на:
    `enum class AirReadStatus { Pending, Ready, Error };`
    `virtual void startAirRead(uint64_t now) = 0;`
    `virtual AirReadStatus pollAirRead(uint64_t now, float& tempC, float& humPct) = 0;`

- [ ] **Step 1: Написать падающие тесты в `test/test_sensors/test_sensors.cpp`**
  - `test_single_floor_glitch_keeps_valid_and_retries`: после валидного `27.0 °C` единичный сбой (`85.0`) увеличивает `floorErrorCount`, включает быстрый ретрай (2 с), но **оставляет `floorValid == true`**; только на 3-й подряд неудаче `floorValid` становится `false`.
  - `test_floor_ready_polling_is_throttled`: пока `floorReady == false` в интервале `[850 .. 1350]`, при вызовах `update()` каждую 1 мс `isFloorConversionReady()` вызывается не чаще раза в `floorReadyPollMs` (25 мс).
  - `test_pir_debounce_filters_short_glitches`: импульс `HIGH` длительностью 30 мс (< 60 мс) не порождает `motionStarted`; удержание `>= 60 мс` порождает ровно один фронт `motionStarted`.
  - `test_pir_warmup_latched_after_rollover`: после прогрева на `10000` защёлка держится навсегда.
  - `test_async_air_read_pending_then_ready`: `pollAirRead` возвращает `Pending` → потом `Ready` (обновляет `airTempC`/`airHumPct`), при `Error` инкрементирует `airErrorCount`.
- [ ] **Step 2: Прогнать `pio test -e native -f test_sensors` — убедиться, что падает**
- [ ] **Step 3: Реализовать изменения в `SensorManager.h/.cpp` и обновлять `floorThermostat.onSensorInvalid()` в `main.cpp` только при переходе `floorValid: true → false`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_sensors`**
  Expected: PASS.

## Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20

**Files:**
- Create: `include/core/Am2320Protocol.h`
- Create: `src/core/Am2320Protocol.cpp`
- Create: `test/test_am2320/test_am2320.cpp`
- Create: `include/hal/Am2320Driver.h`
- Create: `src/hal/Am2320Driver.cpp`
- Modify: `include/core/SensorLimits.h` (добавить `isValidAirTemp`, `isValidAirHum`)
- Modify: `include/hal/ArduinoSensors.h`
- Modify: `src/hal/ArduinoSensors.cpp`
- Modify: `platformio.ini` (удалить 3 библиотеки Adafruit)

**Interfaces:**
- Produces:
  - `uint16_t am2320::crc16(const uint8_t* data, size_t length);`
  - `bool am2320::parseFrame(const uint8_t frame[8], float& tempC, float& humPct);` (проверяет `frame[0] == 0x03`, `frame[1] == 0x04`, CRC16, знаковый бит температуры, диапазоны `tempC ∈ [-40, 80]`, `humPct ∈ [0, 100]`).
  - `class Am2320Driver`: 3-фазный FSM (`Idle` → `Waking` 2 мс → `WaitingData` 2 мс → чтение 8 байт и `am2320::parseFrame`), макс. время одного вызова `< 0.5 мс`, без `delay()`.
  - `ArduinoSensors`: кэширует `DeviceAddress floorAddr_` в `begin()`, читает через `getTempC(floorAddr_)`, при `-127.0f` сбрасывает кэш и пересканирует при следующем запросе; реализует `startAirRead`/`pollAirRead` через `Am2320Driver`.

- [ ] **Step 1: Написать падающие тесты `test/test_am2320/test_am2320.cpp`**
  - Валидный кадр (положительная температура `22.5 °C`, влажность `45.2%`).
  - Валидный кадр с отрицательной температурой (`-5.3 °C`, старший бит `0x8000`).
  - Битый CRC16 → `false`.
  - Неверный заголовок (`frame[0] != 0x03` или `frame[1] != 0x04`) → `false`.
  - Выход за физический диапазон (`hum = 120%`, `temp = 95 °C`) → `false`.
- [ ] **Step 2: Прогнать `pio test -e native -f test_am2320` — убедиться, что падает**
- [ ] **Step 3: Реализовать `Am2320Protocol`, `Am2320Driver`, обновить `ArduinoSensors` и удалить 3 библиотеки Adafruit из `platformio.ini`**
- [ ] **Step 4: Block 2 Gate — проверка, граф, коммит и ПАУЗА**
  ```bash
  export PATH="$HOME/.platformio/penv/bin:$HOME/.local/bin:$PATH"
  pio test -e native && pio run && graphify update .
  ```
  Сделать коммит `feat(neon): этап 2 — 64-битное время, неблокирующий AM2320, кэш DS18B20 и антидребезг PIR`, отправить отчёт владельцу и **дождаться команды** перед Этапом 3.

---

# Этап 3. Плавность света, оптимизация памяти/стека и C++ гигиена (M2, M4, M5)

> **Цель этапа:** обеспечить настоящую 10-битную плавность CIE1931 с интерполяцией и пропорциональным временем фейда, избавиться от зависимости `ArduinoJson` (сэкономив ~10 КБ Flash и >512 Б стека), перевести логи на `PROGMEM`/`F()`, включить строгие предупреждения компилятора и ASan/UBSan в тестах.

## Task 3.1: Самодостаточная `Cie1931Table.h`, линейная интерполяция, пропорциональный фейд и кэш `ArduinoPwm`

**Files:**
- Modify: `tools/gen_cie_lut.py`
- Modify: `include/core/Cie1931Table.h`
- Modify: `include/core/Cie1931.h`, `src/core/Cie1931.cpp`
- Modify: `include/core/LightController.h`, `src/core/LightController.cpp`
- Modify: `include/hal/ArduinoPwm.h`, `src/hal/ArduinoPwm.cpp`
- Modify: `test/test_cie/test_cie.cpp`, `test/test_light/test_light.cpp`

**Interfaces:**
- Produces:
  - `uint16_t cie1931Interpolated(float percent);` (защита от `<= 0.0f` и `>= 100.0f`, линейная интерполяция между `kCieLut[idx]` и `kCieLut[idx+1]`).
  - `LightConfig`: добавить `uint32_t minFadeMs;` (150 мс).
  - Пропорциональное время: `activeFadeMs_ = max(config_.minFadeMs, lround(config_.fadeMs * fabsf(target - start) / 100.0f))` (при `fadeMs == 0` → `0`).
  - `ArduinoPwm`: хранит `uint16_t lastDuty_ = 0xFFFF`, пропускает `analogWrite()` если `clamped == lastDuty_`.

- [ ] **Step 1: Написать падающие тесты в `test_cie.cpp` и `test_light.cpp`**
  - `test_cie`: `cie1931Interpolated(-5.0f) == 0`, `cie1931Interpolated(105.0f) == 1023`, `cie1931Interpolated(50.5f)` лежит строго между `cie1931(50)` (188) и `cie1931(51)` (197), то есть `192` или `193`.
  - `test_light`: переход `0→100%` занимает `2000 мс`; реверс `50%→0%` занимает `1000 мс` (пропорциональная скорость); переход `50%→40%` даёт плавные промежуточные значения ШИМ (без ступенек 5 Гц); малый шаг `50%→51%` укладывается в `minFadeMs` (150 мс).
- [ ] **Step 2: Прогнать `pio test -e native -f test_cie -f test_light` — убедиться, что падают**
- [ ] **Step 3: Реализовать изменения в `gen_cie_lut.py`, `Cie1931*`, `LightController*`, `ArduinoPwm*`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_cie -f test_light`**
  Expected: PASS.

## Task 3.2: `TelemetryFormatter` на `snprintf` (без `ArduinoJson`), строгие флаги сборки и чистка `main.cpp`

**Files:**
- Modify: `src/core/TelemetryFormatter.cpp`
- Modify: `test/test_telemetry/test_telemetry.cpp`
- Modify: `src/main.cpp`
- Modify: `platformio.ini`

**Interfaces:**
- Produces:
  - `formatTelemetry(const TelemetryData&, char*, size_t)` — побайтово идентичный JSON без `StaticJsonDocument` и без `ArduinoJson`; любая не-конечная (`NaN`/`Inf`) температура/влажность всегда выводится как `null`.

- [ ] **Step 1: Добавить в `test_telemetry.cpp` тесты на `NaN`/`Inf` при `valid == true`, отрицательную `airTempC` (`-3.4f`) и 64-битный `uptimeS = 5000000ULL`**
- [ ] **Step 2: Заменить реализацию `TelemetryFormatter.cpp` на прямой `snprintf` (с проверкой `std::isfinite` и `PRIu64`) и удалить `bblanchon/ArduinoJson` из `platformio.ini`**
- [ ] **Step 3: В `src/main.cpp`:**
  - Перенести `relay.begin()` и `pwm.begin()` в самые первые строки `setup()` (до `Serial.begin(115200)`).
  - Перевести строковые литералы `Serial` на `F()` / `Serial.printf_P(PSTR(...))`.
  - Заменить магическое `5000` на `cfg::SENSOR_LOG_INTERVAL_MS`.
- [ ] **Step 4: В `platformio.ini` включить строгие флаги:**
  - В `[env:d1_mini]`: `build_flags = -Wall -Wextra -Werror=return-type`.
  - В `[env:native]`: добавить `-Wall -Wextra -Werror=return-type -fsanitize=address,undefined` (и `build_unflags`/линковку `-fsanitize=address,undefined` для host-бинарников).
- [ ] **Step 5: Block 3 Gate — проверка, граф, коммит и ПАУЗА**
  ```bash
  export PATH="$HOME/.platformio/penv/bin:$HOME/.local/bin:$PATH"
  pio test -e native && pio run && graphify update .
  ```
  Зафиксировать в отчёте снижение RAM и Flash после удаления `Adafruit` и `ArduinoJson`. Сделать коммит `perf(neon): этап 3 — интерполяция CIE1931, пропорциональный фейд, snprintf-телеметрия и строгие флаги`, отправить отчёт и **дождаться команды** перед Этапом 4.

---

# Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации

> **Цель этапа:** внедрить все одобренные новаторские функции, добавить GitHub Actions CI, объединить `CLAUDE.md` → `AGENTS.md`, написать подробную инструкцию по OTA-прошивке и вычистить всю документацию под актуальную версию Neon.

## Task 4.1: TPI-регулирование пола (медленный ШИМ для SSR-40 DA) и детектор термических аномалий

**Files:**
- Modify: `include/Config.h`
- Modify: `include/core/FloorThermostat.h`
- Modify: `src/core/FloorThermostat.cpp`
- Modify: `test/test_floor/test_floor.cpp`

**Interfaces:**
- Produces:
  - `enum class ThermalFault : uint8_t { None = 0, Overheat = 1, SsrStuckOn = 2, HeaterNoResponse = 3 };`
  - `const char* thermalFaultName(ThermalFault fault);` (`"none"`, `"overheat"`, `"ssr_stuck_on"`, `"heater_no_response"`).
  - `FloorConfig`: добавить `bool useTpi; uint32_t tpiWindowMs; uint32_t tpiMinSwitchMs; float tpiPropBandC; float runawayMarginC; uint32_t noHeatTimeoutMs; float noHeatMinRiseC;`.
  - В `FloorThermostat`:
    - `uint8_t tpiDutyPct() const;` (0…100%: при `useTpi == true` линейно в полосе `tpiPropBandC` вокруг `target_` с шагом окна `tpiWindowMs = 300000` (5 мин) и минимальным импульсом `15 с`; при `useTpi == false` классический гистерезис ±0.5 °C).
    - `ThermalFault thermalFault() const;`
    - **Overheat:** `floorTempC_ >= hardMaxTempC` (42 °C) → `heat = false`, `fault = Overheat`.
    - **SsrStuckOn:** при `!heat_` температура превышает `target_ + hysteresisC + runawayMarginC` и растёт по сравнению с моментом выключения → `fault = SsrStuckOn`.
    - **HeaterNoResponse:** при непрерывной полной мощности (`heat_ == true` и `duty == 100%`) дольше `noHeatTimeoutMs` (25 мин) рост температуры `< noHeatMinRiseC` (`0.2 °C`) → `fault = HeaterNoResponse`.

- [ ] **Step 1: Написать падающие тесты в `test/test_floor/test_floor.cpp`**
  - TPI: ниже `target - pb/2` → duty 100% (постоянно ON); ровно на `target` → duty 50% (первую половину окна ON, вторую OFF); выше `target + pb/2` → duty 0% (OFF); соблюдение `tpiMinSwitchMs`; сохранение всех существующих тестов классического гистерезиса при `useTpi == false`.
  - Аномалии: `Overheat` при `42.0 °C`; `SsrStuckOn` при росте температуры с выключенным реле; `HeaterNoResponse` через 25 мин нагрева без роста температуры; сброс `HeaterNoResponse` при нормальном прогреве на `+0.3 °C`.
- [ ] **Step 2: Прогнать `pio test -e native -f test_floor` — убедиться, что падают**
- [ ] **Step 3: Реализовать TPI и детектор аномалий в `FloorThermostat.h/.cpp`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_floor`**
  Expected: PASS.

## Task 4.2: RTC User Memory (`core/RtcState` + `hal/EspRtcStorage`)

**Files:**
- Create: `include/core/RtcState.h`
- Create: `src/core/RtcState.cpp`
- Create: `test/test_rtc_state/test_rtc_state.cpp`
- Create: `include/hal/EspRtcStorage.h`
- Create: `src/hal/EspRtcStorage.cpp`

**Interfaces:**
- Produces:
  - `struct RtcSettings { int16_t targetTempTenths; bool lightMotionMode; bool floorMotionMode; };`
  - `struct RtcPacket { uint32_t magic; int16_t targetTempTenths; uint8_t flags; uint8_t reserved; uint32_t crc32; };` (размер кратен 4 байтам — требование ESP8266 RTC API).
  - `RtcPacket rtcState::pack(const RtcSettings& s, bool watchdogReboot);`
  - `bool rtcState::unpack(const RtcPacket& pkt, RtcSettings& out, bool& watchdogReboot);` (проверяет `magic`, `crc32` и диапазон `targetTempTenths ∈ [250, 350]`).
  - `class EspRtcStorage`: `bool load(RtcSettings& out, bool& watchdogReboot)`, `bool save(const RtcSettings& s, bool watchdogReboot)`, `void clear()`.

- [ ] **Step 1: Написать падающие тесты `test/test_rtc_state/test_rtc_state.cpp`**
  - Round-trip `pack`/`unpack` с `watchdogReboot = true` и `false`.
  - Битый `magic` или 1 перевёрнутый бит (битый `crc32`) → `false`.
  - Невалидная температура в пакете (`targetTempTenths = 500`) → `false`.
- [ ] **Step 2: Прогнать `pio test -e native -f test_rtc_state` — убедиться, что падает**
- [ ] **Step 3: Реализовать `RtcState` и `EspRtcStorage`**
- [ ] **Step 4: Прогнать `pio test -e native -f test_rtc_state`**
  Expected: PASS.

## Task 4.3: LWT (`availability`), диагностика (`core/DiagFormatter` → `home/hall/diag`), `hal/OtaManager`, интеграция в `main.cpp` и `docs/hall.yaml`

**Files:**
- Create: `include/core/DiagFormatter.h`
- Create: `src/core/DiagFormatter.cpp`
- Create: `test/test_diag/test_diag.cpp`
- Create: `include/hal/OtaManager.h`
- Create: `src/hal/OtaManager.cpp`
- Modify: `src/NetworkManager.cpp` (LWT `mqtt::AVAILABILITY` `"offline"`/`"online"`)
- Modify: `src/main.cpp` (замер `max_loop_us`, `home/hall/diag` каждые 60 с, RTC restore/save при watchdog, `OtaManager` с безопасным отключением реле/ШИМ)
- Modify: `docs/hall.yaml` (`availability_topic`, диагностические сенсоры `RSSI`, `max_loop_us`, `thermal_fault`)

**Interfaces:**
- Produces:
  - `struct DiagData { const char* fwVersion; const char* resetReason; uint32_t maxLoopUs; int32_t wifiRssi; uint32_t mqttReconnects; uint32_t dsErrors; uint32_t amErrors; uint8_t tpiDutyPct; const char* thermalFault; uint64_t uptimeS; uint32_t heapBytes; };`
  - `size_t formatDiag(const DiagData& data, char* out, size_t outSize);`
  - `class OtaManager`: `void begin(const char* hostname, const char* password, void (*onSafeShutdown)()); void handle(); bool enabled() const;`
    - Если `password == nullptr || password[0] == '\0'` (например, в старом локальном `Secrets.h` нет `OTA_PASS`) — OTA не стартует, пишет в Serial подсказку добавить `OTA_PASS`.
    - В `ArduinoOTA.onStart(...)` вызывает `onSafeShutdown()` → `relay.writeRelay(false); pwm.writeDuty(0);`.

- [ ] **Step 1: Написать падающие тесты `test/test_diag/test_diag.cpp`**
  Проверить формат и порядок ключей JSON диагностики, экранирование/заглушку при `nullptr` в строковых полях.
- [ ] **Step 2: Реализовать `DiagFormatter` и `OtaManager`**
- [ ] **Step 3: Подключить LWT в `NetworkManager.cpp` (`connect(..., mqtt::AVAILABILITY, 0, true, "offline")` + публикация `"online"` при успешном коннекте)**
- [ ] **Step 4: Интегрировать в `src/main.cpp`:**
  - В `setup()`: если `ESP.getResetInfoPtr()->reason == REASON_SOFT_RESTART` и `rtcStorage.load(...)` вернул `watchdogReboot == true`, восстановить `targetTemp`, `lightMotionMode`, `floorMotionMode` (физические выходы остаются `OFF`!) и очистить флаг в RTC.
  - В `onWatchdogReboot()`: сохранить актуальные настройки в RTC (`watchdogReboot = true`), выключить реле и ШИМ.
  - В `loop()`: замер `uint32_t iterUs = micros() - iterStartUs` → `maxLoopUs = max(maxLoopUs, iterUs)`; раз в 60 с публиковать `home/hall/diag` и сбрасывать `maxLoopUs = 0`; вызывать `ota.handle()`.
- [ ] **Step 5: Обновить `docs/hall.yaml`** (добавить `availability_topic: "home/hall/availability"` для всех сущностей и диагностические сенсоры из `home/hall/diag`)
- [ ] **Step 6: Прогнать `pio test -e native` и `pio run`**
  Expected: PASS.

## Task 4.4: GitHub Actions CI, чистка и объединение документации, подробный гайд по OTA, обновление `graphify`

**Files:**
- Create: `.github/workflows/ci.yml`
- Create: `docs/ota-guide.md`
- Modify: `AGENTS.md` (влить всё полезное из `CLAUDE.md`, обновить на итерацию **Neon**, убрать мусор Argon, добавить раздел OTA-контекста для агентов)
- Modify: `CLAUDE.md` (оставить только `# CLAUDE.md` и `@AGENTS.md`)
- Modify: `README.md` (актуальный MQTT-контракт Neon, архитектура без Adafruit/ArduinoJson, раздел OTA со ссылкой на `docs/ota-guide.md`)
- Modify: `PRD.md` (актуализировать под Neon — §7 принятые решения Neon, вычистить противоречия)

- [ ] **Step 1: Создать `.github/workflows/ci.yml`**
  Два шага на `ubuntu-latest`: `pio test -e native` и `pio run` (сборка с fallback `Secrets.h.example` проверяет компиляцию на каждый push/PR).
- [ ] **Step 2: Создать `docs/ota-guide.md` — подробную памятку для владельца**
  - Как добавить `#define OTA_PASS "..."` в `include/Secrets.h` и первый раз прошить по USB (чтобы OTA появился на ESP8266).
  - Как узнать IP-адрес платы (из лога роутера / mDNS `hall-esp8266.local` / Serial-лога `[NET]`).
  - Готовая команда прошивки по Wi-Fi (через отдельное окружение `[env:d1_mini_ota]` или флаги `pio run -t upload --upload-port ... --upload-flags="--auth=..."`).
  - Что происходит с 600 Вт обогревателем и светом во время OTA (автоматическое отключение), и как восстановиться по USB при обрыве питания во время заливки.
  - Типовые ошибки (файрвол Linux UDP 8266 / Python / mDNS) и их решение.
- [ ] **Step 3: Объединить `CLAUDE.md` → `AGENTS.md`, в `CLAUDE.md` оставить только `@AGENTS.md`**
- [ ] **Step 4: Актуализировать `README.md` и `PRD.md`, вычистить устаревшие упоминания Argon / `ArduinoJson` / `Adafruit_AM2320` / единого `targetTemp`**
- [ ] **Step 5: Block 4 Gate (финальный) — полная проверка, граф, коммит и отчёт**
  ```bash
  export PATH="$HOME/.platformio/penv/bin:$HOME/.local/bin:$PATH"
  pio test -e native && pio run && graphify update .
  ```
  Сделать коммит `feat(neon): этап 4 — TPI, детектор аномалий, RTC, LWT, диагностика, OTA, CI и актуальная документация`, приложить итоговую таблицу замеров (тесты, RAM, Flash, чек-лист ручной проверки на железе).

---

## Самопроверка плана (Self-Review)

- **Покрытие требований:** C1 (Task 1.2–1.3), C2 разделение топиков (Task 1.1, 1.3, 1.4), H1 `setSocketTimeout(2)` (Task 1.4), H2 неблокирующий AM2320 (Task 2.2–2.3), H3 3 ретрая + `FLOOR_STALE_TIMEOUT_MS` (Task 2.2), H4 `uint64_t` / `micros64()` + `floorSampleSeq` (Task 2.1), H5 `WiFi.reconnect` + resync + логи (Task 1.4), M1 кэш DS18B20 + троттлинг (Task 2.2–2.3), M2 интерполяция + пропорциональный фейд + кэш PWM (Task 3.1), M3 антидребезг PIR (Task 2.2), M4 `StatePublisher` + `snprintf` без `ArduinoJson` (Task 1.3, 3.2), M5 `inline constexpr`, `F()`, `setup()` порядок, `-Wall -Wextra` (Task 1.1, 3.2), все 7 новаций (Task 4.1–4.4), чистка доков + `CLAUDE.md → AGENTS.md` + подробная инструкция OTA (Task 4.4).
- **Консистентность интерфейсов:** `mqtt::FLOOR_TARGET_CMD` / `FLOOR_TARGET_STATE`, `mqtt::AVAILABILITY`, `mqtt::DIAG_STATE`, `IMqttCommandSink`, `IMqttPublisher`, `StatePublisher`, `ISensorBus::AirReadStatus`, `uint64_t now`, `FloorThermostat::ThermalFault`, `RtcSettings` согласованы между всеми задачами.
- **Проверка окружения:** `micros64()` подтверждён в установленном ESP8266 core; `-fsanitize=address,undefined` подтверждён на хостовом `g++`.
