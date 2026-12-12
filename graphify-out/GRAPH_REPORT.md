# Graph Report - Smart.Home.Hall  (2026-12-13)

## Corpus Check
- 65 files · ~28,580 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 3 file(s) not represented in the graph (top: (none) 1, .gbr 1, .ini 1)

## Summary
- 887 nodes · 1455 edges · 67 communities (57 shown, 10 thin omitted)
- Extraction: 82% EXTRACTED · 18% INFERRED · 0% AMBIGUOUS · INFERRED: 262 edges (avg confidence: 0.89)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `5468113f`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- main.cpp
- Smart Home Hall — умный коридор на ESP8266
- test_sensors.cpp
- LightController
- FloorThermostat
- NetworkManager
- Packet
- LightConfig
- device
- FakeBus
- cmath
- IMqttCommandSink
- ILightObserver
- climate
- StatePublisher
- SensorManager
- ArduinoSensors
- test_light.cpp
- LightConfig
- FakeObserver
- StatePublisher.cpp
- 3. Структура проекта
- src/main.cpp
- SensorConfig
- LightController.cpp
- DirtyBit
- IMqttPublisher
- ISensorBus
- 2026-12-13-neon-refactoring.md
- Am2320Driver
- README.md
- test_mqtt_router.cpp
- light
- Packet
- binary_sensor
- ArduinoPwm
- OtaManager
- sensor
- switch
- with
- AirReadStatus
- Блок 2. Датчики и неблокирующий опрос
- 2. Как прошивать по Wi-Fi в VS Code (повседневный способ)
- State
- formatDiag
- AirState
- FloorState
- formatTelemetry
- AGENTS.md
- NetworkManager.cpp
- test_am2320.cpp
- payload_available
- NetworkManager::update
- INetworkEvents
- MqttRouter
- Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации
- ota_auth.py
- gen_cie_lut.py
- Блок 3. Свет и CIE1931
- План реализации рефакторинга Argon
- FakePwm

## God Nodes (most connected - your core abstractions)
1. `FloorThermostat` - 75 edges
2. `LightController` - 60 edges
3. `StatePublisher` - 47 edges
4. `SensorManager` - 47 edges
5. `NetworkManager` - 47 edges
6. `ArduinoSensors` - 31 edges
7. `climate` - 24 edges
8. `FloorConfig` - 21 edges
9. `FakeCommandSink` - 21 edges
10. `SensorSnapshot` - 18 edges

## Surprising Connections (you probably didn't know these)
- `3. Функциональные требования и инварианты` --references--> `StatePublisher`  [INFERRED]
  PRD.md → include/core/StatePublisher.h
- `Task 2.1: `SensorManager` — чистый автомат` --references--> `SensorManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/core/SensorManager.h
- `Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20` --references--> `ArduinoSensors`  [INFERRED]
  docs/superpowers/plans/2026-12-13-neon-refactoring.md → include/hal/ArduinoSensors.h
- `6. Целевое решение (эскиз, не финальный план)` --references--> `FloorThermostat`  [INFERRED]
  docs/freeze-analysis.md → include/core/FloorThermostat.h
- `4. Принятые решения (Argon + Neon)` --references--> `ArduinoPwm`  [INFERRED]
  PRD.md → include/hal/ArduinoPwm.h

## Import Cycles
- None detected.

## Communities (67 total, 10 thin omitted)

### Community 1 - "main.cpp"
Cohesion: 0.09
Nodes (22): 1. Краткий вывод, 2. Что именно блокирует `loop()`, 3. Как это выглядит во времени, 4. Почему «иногда» и почему во время розжига, 5. Проверка гипотез из PRD, 6. Целевое решение (эскиз, не финальный план), 7. Как подтвердить на железе, 8. Вопросы, влияющие на реализацию (+14 more)

### Community 2 - "Smart Home Hall — умный коридор на ESP8266"
Cohesion: 0.14
Nodes (14): Home Assistant, MQTT API, Smart Home Hall — умный коридор на ESP8266, Архитектура, Возможности, Диагностика (`home/hall/diag`, 60 с), Документация, Железо (+6 more)

### Community 3 - "test_sensors.cpp"
Cohesion: 0.18
Nodes (12): test_async_air_pending_then_ready_and_error_counter(), test_first_update_requests_floor_and_reads_air(), test_floor_reads_after_conversion_time(), test_floor_retries_soon_after_invalid_read(), test_floor_waits_for_conversion_ready_with_throttling(), test_invalid_floor_values_are_rejected(), test_pir_debounce_filters_short_glitches(), test_pir_high_at_boot_does_not_trigger_after_warmup() (+4 more)

### Community 4 - "LightController"
Cohesion: 0.11
Nodes (15): Task 3.2: `LightController`, Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`, LightController, activeFadeMs_, config_, current_, fadeStartMs_, fading_ (+7 more)

### Community 5 - "FloorThermostat"
Cohesion: 0.05
Nodes (59): Task 4.1: `FloorThermostat`, Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`), FloorThermostat, config_, floorTempC_, fullHeatStartMs_, fullHeatStartTempC_, fullHeatTracking_ (+51 more)

### Community 6 - "NetworkManager"
Cohesion: 0.09
Nodes (17): NetworkManager, attempted_, client_, clientId_, everConnected_, instance_, lastAttemptMs_, lastWifiAttemptMs_ (+9 more)

### Community 7 - "Packet"
Cohesion: 0.27
Nodes (9): Packet, crc32, flags, magic, reserved, targetTempTenths, computeCrc32(), pack() (+1 more)

### Community 8 - "LightConfig"
Cohesion: 0.06
Nodes (29): Block 1 gate — STOP, Block 4 gate — STOP, Block 5 gate — STOP, Task 1.1: Native-тесты и Config, Task 1.2: Секреты и скелет прошивки, Task 4.2: Реле и интеграция пола, Task 5.1: Формирование JSON, Task 5.2: `NetworkManager` и MQTT (+21 more)

### Community 9 - "device"
Cohesion: 0.56
Nodes (10): device, device, identifiers, manufacturer, model, name, suggested_area, device (+2 more)

### Community 10 - "FakeBus"
Cohesion: 0.13
Nodes (10): FakeBus, airHum, airStarts, airStatus, airTemp, floorReady, floorRequests, floorTemp (+2 more)

### Community 11 - "cmath"
Cohesion: 0.14
Nodes (8): crc16(), parseFrame(), cie1931(), cie1931Interpolated(), test_endpoints(), test_interpolated_clamping_and_midpoints(), test_known_values(), test_monotonic()

### Community 12 - "IMqttCommandSink"
Cohesion: 0.21
Nodes (5): IMqttCommandSink, isTrailingWhitespaceOnly(), MqttRouter::dispatch(), MqttRouter::MqttRouter(), parseOnOff()

### Community 13 - "ILightObserver"
Cohesion: 0.20
Nodes (7): FakeObserver, motionChanges, motionMode, on, settledCount, settledPercent, stateChanges

### Community 14 - "climate"
Cohesion: 0.09
Nodes (22): action_template, action_topic, current_temperature_template, current_temperature_topic, initial, max_temp, min_temp, mode_command_template (+14 more)

### Community 15 - "StatePublisher"
Cohesion: 0.09
Nodes (12): Task 1.3: Чистые `core/MqttRouter` и `core/StatePublisher` + native-тесты, StatePublisher, ALL_RETAINED_MASK, brightness_, dirtyMask_, floorHeat_, floorMaster_, floorMotion_ (+4 more)

### Community 16 - "SensorManager"
Cohesion: 0.11
Nodes (18): SensorManager, airInitialized_, bootMs_, candidatePir_, config_, floorInvalidStreak_, floorRequested_, floorRetry_ (+10 more)

### Community 17 - "ArduinoSensors"
Cohesion: 0.11
Nodes (12): ArduinoSensors, am2320_, floorAddr_, floorSensors_, hasFloorAddr_, oneWire_, ArduinoSensors::begin(), ArduinoSensors::isFloorConversionReady() (+4 more)

### Community 18 - "test_light.cpp"
Cohesion: 0.18
Nodes (13): test_any_light_command_resets_timer(), test_brightness_change_fades_proportionally_with_interpolation(), test_ha_brightness_then_on_and_reset_only_on_off(), test_initial_state_is_off_at_zero(), test_late_update_catches_up_without_overshoot(), test_long_uptime_over_50_days_does_not_wrap_activity(), test_motion_mode_timeout(), test_motion_turns_light_on_only_in_motion_mode() (+5 more)

### Community 19 - "LightConfig"
Cohesion: 0.12
Nodes (12): ILightObserver, IPwmOutput, LightConfig, defaultBrightness, fadeMs, minFadeMs, motionTimeoutMs, pwmMax (+4 more)

### Community 20 - "FakeObserver"
Cohesion: 0.15
Nodes (9): FakeObserver, heat, heatChanges, lastTarget, master, masterChanges, motionChanges, motionMode (+1 more)

### Community 21 - "StatePublisher.cpp"
Cohesion: 0.18
Nodes (10): StatePublisher::hasPending(), StatePublisher::markAllDirty(), StatePublisher::setBrightness(), StatePublisher::setFloorHeat(), StatePublisher::setFloorMaster(), StatePublisher::setFloorMotion(), StatePublisher::setFloorTarget(), StatePublisher::setLightMotion() (+2 more)

### Community 22 - "3. Структура проекта"
Cohesion: 0.25
Nodes (6): 3. Структура проекта, File Structure, Global Constraints, Review Focus, План реализации итерации Neon, ArduinoRelay

### Community 23 - "src/main.cpp"
Cohesion: 0.06
Nodes (27): SensorSnapshot, airErrorCount, airHumPct, airTempC, airValid, floorErrorCount, floorLastReadC, floorSampleMs (+19 more)

### Community 24 - "SensorConfig"
Cohesion: 0.25
Nodes (8): SensorConfig, airIntervalMs, floorConversionMs, floorIntervalMs, floorMaxInvalidStreak, floorReadyPollMs, pirDebounceMs, pirWarmupMs

### Community 25 - "LightController.cpp"
Cohesion: 0.21
Nodes (8): LightController::applyAutoOff(), LightController::dutyFor(), LightController::secondsSinceActivity(), LightController::setBrightness(), LightController::setMotionMode(), LightController::setPower(), LightController::startFade(), LightController::timeoutMs()

### Community 26 - "DirtyBit"
Cohesion: 0.22
Nodes (9): DirtyBit, BIT_FLOOR_HEAT_STATE, BIT_FLOOR_MOTION_STATE, BIT_FLOOR_STATE, BIT_FLOOR_TARGET_STATE, BIT_LIGHT_BRIGHTNESS_STATE, BIT_LIGHT_MOTION_STATE, BIT_LIGHT_MOVE (+1 more)

### Community 27 - "IMqttPublisher"
Cohesion: 0.29
Nodes (5): Самопроверка плана (Self-Review), IMqttPublisher, onOffPayload(), StatePublisher::flush(), StatePublisher::publishIfDirty()

### Community 28 - "ISensorBus"
Cohesion: 0.23
Nodes (5): ISensorBus, SensorManager::SensorManager(), SensorManager::takeMotionStarted(), SensorManager::takeMotionStopped(), SensorManager::update()

### Community 29 - "2026-12-13-neon-refactoring.md"
Cohesion: 0.22
Nodes (8): Task 1.1: Константы Neon, `inline constexpr` топики и шаблон `Secrets.h.example`, Task 2.2: Улучшение `SensorManager` (ретраи DS18B20, троттлинг `isFloorConversionReady`, защёлка PIR + антидребезг 60 мс), Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20, Task 3.1: Самодостаточная `Cie1931Table.h`, линейная интерполяция, пропорциональный фейд и кэш `ArduinoPwm`, Task 3.2: `TelemetryFormatter` на `snprintf` (без `ArduinoJson`), строгие флаги сборки и чистка `main.cpp`, Этап 1. Критическая безопасность и MQTT (C1, C2, H1, H5, M4-часть), Этап 2. Датчики, детерминированный `loop()` (< 2 мс) и 64-битное время (H2, H3, H4, M1, M3), Этап 3. Плавность света, оптимизация памяти/стека и C++ гигиена (M2, M4, M5)

### Community 30 - "Am2320Driver"
Cohesion: 0.14
Nodes (10): Am2320Driver, stepAtMs_, Am2320Status, Error, Idle, Pending, Ready, Am2320Driver::poll() (+2 more)

### Community 31 - "README.md"
Cohesion: 0.22
Nodes (5): 1. Контекст и цель, 2. Аппаратная платформа (неизменна), 3. Функциональные требования и инварианты, 4. Принятые решения (Argon + Neon), Project: Smart Corridor — Техническое задание (Neon)

### Community 32 - "test_mqtt_router.cpp"
Cohesion: 0.05
Nodes (30): dispatchStr(), FakeCommandSink, floorMotionCalls, floorMotionValue, floorPowerCalls, floorPowerValue, floorTargetCalls, floorTargetValue (+22 more)

### Community 33 - "light"
Cohesion: 0.20
Nodes (10): brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, name, payload_off, payload_on, state_topic (+2 more)

### Community 34 - "Packet"
Cohesion: 0.21
Nodes (8): Settings, floorMotionMode, lightMotionMode, targetTempTenths, EspRtcStorage, EspRtcStorage::clear(), EspRtcStorage::load(), EspRtcStorage::save()

### Community 35 - "binary_sensor"
Cohesion: 0.22
Nodes (8): device_class, name, payload_off, payload_on, state_topic, unique_id, mqtt, binary_sensor

### Community 36 - "ArduinoPwm"
Cohesion: 0.28
Nodes (4): ArduinoPwm, lastDuty_, ArduinoPwm::begin(), ArduinoPwm::writeDuty()

### Community 37 - "OtaManager"
Cohesion: 0.22
Nodes (4): 5. Прошивка по воздуху (OTA) — контекст для ответов владельцу, OtaManager, OtaManager::begin(), OtaManager::handle()

### Community 38 - "sensor"
Cohesion: 0.20
Nodes (10): sensor, device_class, entity_category, icon, name, state_class, state_topic, unique_id (+2 more)

### Community 39 - "switch"
Cohesion: 0.25
Nodes (8): switch, command_topic, icon, name, payload_off, payload_on, state_topic, unique_id

### Community 40 - "with"
Cohesion: 0.11
Nodes (18): jobs, test-and-build, name, on, pull_request, push, branches, branches (+10 more)

### Community 41 - "AirReadStatus"
Cohesion: 0.33
Nodes (5): AirReadStatus, Error, Pending, Ready, ArduinoSensors::pollAirRead()

### Community 43 - "Блок 2. Датчики и неблокирующий опрос"
Cohesion: 0.50
Nodes (4): Block 2 gate — STOP, Task 2.1: `SensorManager` — чистый автомат, Task 2.2: Аппаратный адаптер датчиков и интеграция, Блок 2. Датчики и неблокирующий опрос

### Community 44 - "2. Как прошивать по Wi-Fi в VS Code (повседневный способ)"
Cohesion: 0.22
Nodes (9): 1. Первичная настройка (делается один раз по USB), 2. Как прошивать по Wi-Fi в VS Code (повседневный способ), 3. Безопасность во время прошивки, 4. Частые проблемы и решения, Как узнать IP-адрес платы, если он изменился, Прошивка по воздуху (OTA) — пошаговая шпаргалка, Способ 1 — одной кнопкой в интерфейсе VS Code (рекомендуемый), Способ 2 — из терминала VS Code (одна команда) (+1 more)

### Community 45 - "State"
Cohesion: 0.50
Nodes (4): State, Idle, WaitingData, Waking

### Community 46 - "formatDiag"
Cohesion: 0.22
Nodes (7): formatDiag(), formatU64(), sanitizeJsonString(), test_full_diag_json_formatting(), test_invalid_output_buffer_is_safe(), test_nullptr_strings_fallback_cleanly(), test_reset_reason_sanitizes_quotes_backslashes_and_control_chars()

### Community 47 - "AirState"
Cohesion: 0.67
Nodes (3): AirState, Idle, Reading

### Community 48 - "FloorState"
Cohesion: 0.67
Nodes (3): FloorState, Idle, Waiting

### Community 49 - "formatTelemetry"
Cohesion: 0.24
Nodes (9): formatTelemetry(), formatTenthsOrNull(), formatU64(), onOff(), test_64bit_uptime_and_since_move_over_50_days(), test_full_json_has_fixed_key_order(), test_invalid_sensors_are_null(), test_negative_air_temp_and_minus_zero() (+1 more)

### Community 52 - "AGENTS.md"
Cohesion: 0.33
Nodes (5): 1. О проекте, 2. Источники правды и порядок чтения, 4. Команды разработки и проверки, 6. Железо и пины (не менять), 8. Соглашения по коду, безопасности и Git

### Community 54 - "NetworkManager.cpp"
Cohesion: 0.22
Nodes (7): NetworkManager::begin(), NetworkManager::callbackTrampoline(), NetworkManager::connected(), NetworkManager::handleMessage(), NetworkManager::publish(), NetworkManager::subscribeAll(), NetworkManager::wifiConnected()

### Community 55 - "test_am2320.cpp"
Cohesion: 0.36
Nodes (6): fillCrc(), makeFrame(), test_bad_crc_returns_false(), test_invalid_preamble_returns_false(), test_out_of_range_values_return_false(), test_valid_negative_temperature()

### Community 56 - "payload_available"
Cohesion: 0.54
Nodes (8): payload_available, payload_not_available, topic, availability, availability, availability, availability, availability

### Community 59 - "INetworkEvents"
Cohesion: 0.40
Nodes (3): INetworkEvents, NetworkManager::NetworkManager(), NetworkManager::triggerWatchdogReboot()

### Community 61 - "Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации"
Cohesion: 0.40
Nodes (5): Task 4.1: TPI-регулирование пола (медленный ШИМ для SSR-40 DA) и детектор термических аномалий, Task 4.2: RTC User Memory (`core/RtcState` + `hal/EspRtcStorage`), Task 4.3: LWT (`availability`), диагностика (`core/DiagFormatter` → `home/hall/diag`), `hal/OtaManager`, интеграция в `main.cpp` и `docs/hall.yaml`, Task 4.4: GitHub Actions CI, чистка и объединение документации, подробный гайд по OTA, обновление `graphify`, Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации

### Community 64 - "Блок 3. Свет и CIE1931"
Cohesion: 0.50
Nodes (4): Block 3 gate — STOP, Task 3.1: Таблица CIE1931, Task 3.3: PWM-адаптер и интеграция света, Блок 3. Свет и CIE1931

### Community 65 - "План реализации рефакторинга Argon"
Cohesion: 0.50
Nodes (4): File Structure, Global Constraints, Review Focus, План реализации рефакторинга Argon

### Community 66 - "FakePwm"
Cohesion: 0.50
Nodes (3): FakePwm, duty, writes

## Knowledge Gaps
- **196 isolated node(s):** `airHum`, `airStarts`, `airStatus`, `airTemp`, `floorReady` (+191 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 440 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **10 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `3. Структура проекта` connect `3. Структура проекта` to `Packet`, `LightController`, `FloorThermostat`, `ArduinoPwm`, `OtaManager`, `StatePublisher`, `SensorManager`, `ArduinoSensors`, `AGENTS.md`, `MqttRouter`, `Am2320Driver`?**
  _High betweenness centrality (0.188) - this node is a cross-community bridge._
- **Are the 32 inferred relationships involving `FloorThermostat` (e.g. with `3. Структура проекта` and `6. Целевое решение (эскиз, не финальный план)`) actually correct?**
  _`FloorThermostat` has 32 INFERRED edges - model-reasoned connections that need verification._
- **What connects `airHum`, `airStarts`, `airStatus` to the rest of the system?**
  _196 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.08602150537634409 - nodes in this community are weakly interconnected._
- **Why does `FloorThermostat` connect `FloorThermostat` to `main.cpp`, `LightController`, `LightConfig`, `3. Структура проекта`, `src/main.cpp`, `Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации`?**
  _High betweenness centrality (0.176) - this node is a cross-community bridge._
- **Are the 19 inferred relationships involving `LightController` (e.g. with `3. Структура проекта` and `Task 3.2: `LightController``) actually correct?**
  _`LightController` has 19 INFERRED edges - model-reasoned connections that need verification._
- **Should `Smart Home Hall — умный коридор на ESP8266` be split into smaller, more focused modules?**
  _Cohesion score 0.14285714285714285 - nodes in this community are weakly interconnected._