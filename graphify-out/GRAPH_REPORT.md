# Graph Report - Smart.Home.Hall  (2026-12-13)

## Corpus Check
- 52 files · ~26,504 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 3 file(s) not represented in the graph (top: (none) 1, .gbr 1, .ini 1)

## Summary
- 765 nodes · 1251 edges · 49 communities (47 shown, 2 thin omitted)
- Extraction: 81% EXTRACTED · 19% INFERRED · 0% AMBIGUOUS · INFERRED: 238 edges (avg confidence: 0.89)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `3249177d`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AGENTS.md
- main.cpp
- Smart Home Hall — умный коридор на ESP8266
- test_sensors.cpp
- LightController
- FloorThermostat
- NetworkManager
- CommandSink
- LightConfig
- device
- FakeBus
- src/main.cpp
- FakeCommandSink
- ILightObserver
- climate
- StatePublisher
- SensorManager
- ArduinoSensors
- test_light.cpp
- ILightObserver
- FakeObserver
- test_am2320.cpp
- План реализации итерации Neon
- SensorSnapshot
- SensorConfig
- LightController.cpp
- DirtyBit
- IMqttPublisher
- ISensorBus
- Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`
- Am2320Driver
- FakePwm
- test_mqtt_router.cpp
- light
- FakeMqttPublisher
- binary_sensor
- 2026-10-20-argon-refactoring.md
- 3. Текущее состояние
- sensor
- switch
- Task 5.2: `NetworkManager` и MQTT
- AirReadStatus
- Блок 2. Датчики и неблокирующий опрос
- План реализации рефакторинга Argon
- State
- gen_cie_lut.py
- AirState
- FloorState

## God Nodes (most connected - your core abstractions)
1. `FloorThermostat` - 65 edges
2. `LightController` - 62 edges
3. `SensorManager` - 50 edges
4. `NetworkManager` - 48 edges
5. `StatePublisher` - 44 edges
6. `ArduinoSensors` - 31 edges
7. `climate` - 23 edges
8. `FakeCommandSink` - 21 edges
9. `FakeBus` - 18 edges
10. `SensorSnapshot` - 17 edges

## Surprising Connections (you probably didn't know these)
- `6. Целевое решение (эскиз, не финальный план)` --references--> `FloorThermostat`  [INFERRED]
  docs/freeze-analysis.md → include/core/FloorThermostat.h
- `Task 2.1: `SensorManager` — чистый автомат` --references--> `SensorManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/core/SensorManager.h
- `Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20` --references--> `ArduinoSensors`  [INFERRED]
  docs/superpowers/plans/2026-12-13-neon-refactoring.md → include/hal/ArduinoSensors.h
- `5. Архитектура` --references--> `NetworkManager`  [INFERRED]
  AGENTS.md → include/NetworkManager.h
- `Task 5.2: `NetworkManager` и MQTT` --references--> `NetworkManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/NetworkManager.h

## Import Cycles
- None detected.

## Communities (49 total, 2 thin omitted)

### Community 0 - "AGENTS.md"
Cohesion: 0.05
Nodes (31): 10. Соглашения по коду, 11. Безопасность, 12. Проверка и Definition of Done, 13. Git, 14. Запрещено, 15. Принятые решения, 1. Что за проект, 2. Источники правды (+23 more)

### Community 1 - "main.cpp"
Cohesion: 0.10
Nodes (19): 1. Краткий вывод, 2. Что именно блокирует `loop()`, 3. Как это выглядит во времени, 4. Почему «иногда» и почему во время розжига, 5. Проверка гипотез из PRD, 6. Целевое решение (эскиз, не финальный план), 7. Как подтвердить на железе, 8. Вопросы, влияющие на реализацию (+11 more)

### Community 2 - "Smart Home Hall — умный коридор на ESP8266"
Cohesion: 0.12
Nodes (17): Home Assistant, MQTT API, Smart Home Hall — умный коридор на ESP8266, Архитектура, Возможности, Для AI-агентов, Документация, Железо (+9 more)

### Community 3 - "test_sensors.cpp"
Cohesion: 0.18
Nodes (12): test_async_air_pending_then_ready_and_error_counter(), test_first_update_requests_floor_and_reads_air(), test_floor_reads_after_conversion_time(), test_floor_retries_soon_after_invalid_read(), test_floor_waits_for_conversion_ready_with_throttling(), test_invalid_floor_values_are_rejected(), test_pir_debounce_filters_short_glitches(), test_pir_high_at_boot_does_not_trigger_after_warmup() (+4 more)

### Community 4 - "LightController"
Cohesion: 0.12
Nodes (13): Task 3.2: `LightController`, LightController, config_, current_, fadeStartMs_, fading_, lastActivityMs_, lastStepMs_ (+5 more)

### Community 5 - "FloorThermostat"
Cohesion: 0.05
Nodes (53): Task 4.1: `FloorThermostat`, Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`), Task 4.1: TPI-регулирование пола (медленный ШИМ для SSR-40 DA) и детектор термических аномалий, FloorConfig, defaultTargetC, hardMaxTempC, hysteresisC, maxTargetC (+45 more)

### Community 6 - "NetworkManager"
Cohesion: 0.06
Nodes (32): Task 1.4: Рефакторинг `NetworkManager` + интеграция в `main.cpp` + обновление `docs/hall.yaml`, MqttRouter, INetworkEvents, NetworkManager, attempted_, client_, clientId_, everConnected_ (+24 more)

### Community 7 - "CommandSink"
Cohesion: 0.27
Nodes (4): CommandSink, floor_, light_, nowMs()

### Community 8 - "LightConfig"
Cohesion: 0.20
Nodes (10): Task 3.1: Самодостаточная `Cie1931Table.h`, линейная интерполяция, пропорциональный фейд и кэш `ArduinoPwm`, Task 3.2: `TelemetryFormatter` на `snprintf` (без `ArduinoJson`), строгие флаги сборки и чистка `main.cpp`, Этап 3. Плавность света, оптимизация памяти/стека и C++ гигиена (M2, M4, M5), LightConfig, defaultBrightness, fadeMs, motionTimeoutMs, pwmMax (+2 more)

### Community 9 - "device"
Cohesion: 0.56
Nodes (10): device, device, identifiers, manufacturer, model, name, suggested_area, device (+2 more)

### Community 10 - "FakeBus"
Cohesion: 0.13
Nodes (10): FakeBus, airHum, airStarts, airStatus, airTemp, floorReady, floorRequests, floorTemp (+2 more)

### Community 11 - "src/main.cpp"
Cohesion: 0.05
Nodes (9): ArduinoRelay, formatTelemetry(), truncToTenths(), loop(), publishTelemetry(), SerialLightObserver, test_64bit_uptime_and_since_move_over_50_days(), test_full_json_has_fixed_key_order() (+1 more)

### Community 12 - "FakeCommandSink"
Cohesion: 0.07
Nodes (18): IMqttCommandSink, isTrailingWhitespaceOnly(), MqttRouter::dispatch(), MqttRouter::MqttRouter(), parseOnOff(), FakeCommandSink, floorMotionCalls, floorMotionValue (+10 more)

### Community 13 - "ILightObserver"
Cohesion: 0.20
Nodes (7): FakeObserver, motionChanges, motionMode, on, settledCount, settledPercent, stateChanges

### Community 14 - "climate"
Cohesion: 0.09
Nodes (22): action_template, action_topic, current_temperature_template, current_temperature_topic, initial, max_temp, min_temp, mode_command_template (+14 more)

### Community 15 - "StatePublisher"
Cohesion: 0.08
Nodes (23): StatePublisher, ALL_RETAINED_MASK, brightness_, dirtyMask_, floorHeat_, floorMaster_, floorMotion_, floorTargetC_ (+15 more)

### Community 16 - "SensorManager"
Cohesion: 0.11
Nodes (18): SensorManager, airInitialized_, bootMs_, candidatePir_, config_, floorInvalidStreak_, floorRequested_, floorRetry_ (+10 more)

### Community 17 - "ArduinoSensors"
Cohesion: 0.11
Nodes (12): ArduinoSensors, am2320_, floorAddr_, floorSensors_, hasFloorAddr_, oneWire_, ArduinoSensors::begin(), ArduinoSensors::isFloorConversionReady() (+4 more)

### Community 18 - "test_light.cpp"
Cohesion: 0.20
Nodes (12): test_any_light_command_resets_timer(), test_brightness_change_fades_from_current_level(), test_ha_brightness_then_on_and_reset_only_on_off(), test_initial_state_is_off_at_zero(), test_late_update_catches_up_without_overshoot(), test_long_uptime_over_50_days_does_not_wrap_activity(), test_motion_mode_timeout(), test_motion_turns_light_on_only_in_motion_mode() (+4 more)

### Community 19 - "ILightObserver"
Cohesion: 0.17
Nodes (5): ILightObserver, IPwmOutput, LightController::LightController(), LightController::setMotionMode(), LightController::update()

### Community 20 - "FakeObserver"
Cohesion: 0.15
Nodes (9): FakeObserver, heat, heatChanges, lastTarget, master, masterChanges, motionChanges, motionMode (+1 more)

### Community 21 - "test_am2320.cpp"
Cohesion: 0.15
Nodes (8): crc16(), parseFrame(), fillCrc(), makeFrame(), test_bad_crc_returns_false(), test_invalid_preamble_returns_false(), test_out_of_range_values_return_false(), test_valid_negative_temperature()

### Community 22 - "План реализации итерации Neon"
Cohesion: 0.20
Nodes (7): File Structure, Global Constraints, Review Focus, Task 1.1: Константы Neon, `inline constexpr` топики и шаблон `Secrets.h.example`, Task 1.3: Чистые `core/MqttRouter` и `core/StatePublisher` + native-тесты, План реализации итерации Neon, Этап 1. Критическая безопасность и MQTT (C1, C2, H1, H5, M4-часть)

### Community 23 - "SensorSnapshot"
Cohesion: 0.15
Nodes (13): SensorSnapshot, airErrorCount, airHumPct, airTempC, airValid, floorErrorCount, floorLastReadC, floorSampleMs (+5 more)

### Community 24 - "SensorConfig"
Cohesion: 0.25
Nodes (8): SensorConfig, airIntervalMs, floorConversionMs, floorIntervalMs, floorMaxInvalidStreak, floorReadyPollMs, pirDebounceMs, pirWarmupMs

### Community 25 - "LightController.cpp"
Cohesion: 0.31
Nodes (6): LightController::applyAutoOff(), LightController::secondsSinceActivity(), LightController::setBrightness(), LightController::setPower(), LightController::startFade(), LightController::timeoutMs()

### Community 26 - "DirtyBit"
Cohesion: 0.22
Nodes (9): DirtyBit, BIT_FLOOR_HEAT_STATE, BIT_FLOOR_MOTION_STATE, BIT_FLOOR_STATE, BIT_FLOOR_TARGET_STATE, BIT_LIGHT_BRIGHTNESS_STATE, BIT_LIGHT_MOTION_STATE, BIT_LIGHT_MOVE (+1 more)

### Community 27 - "IMqttPublisher"
Cohesion: 0.25
Nodes (7): Task 4.2: RTC User Memory (`core/RtcState` + `hal/EspRtcStorage`), Task 4.3: LWT (`availability`), диагностика (`core/DiagFormatter` → `home/hall/diag`), `hal/OtaManager`, интеграция в `main.cpp` и `docs/hall.yaml`, Task 4.4: GitHub Actions CI, чистка и объединение документации, подробный гайд по OTA, обновление `graphify`, Самопроверка плана (Self-Review), Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации, IMqttPublisher, StatePublisher::publishIfDirty()

### Community 28 - "ISensorBus"
Cohesion: 0.23
Nodes (5): ISensorBus, SensorManager::SensorManager(), SensorManager::takeMotionStarted(), SensorManager::takeMotionStopped(), SensorManager::update()

### Community 29 - "Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`"
Cohesion: 0.40
Nodes (4): Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`, Task 2.2: Улучшение `SensorManager` (ретраи DS18B20, троттлинг `isFloorConversionReady`, защёлка PIR + антидребезг 60 мс), Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20, Этап 2. Датчики, детерминированный `loop()` (< 2 мс) и 64-битное время (H2, H3, H4, M1, M3)

### Community 30 - "Am2320Driver"
Cohesion: 0.18
Nodes (10): Am2320Driver, stepAtMs_, Am2320Status, Error, Idle, Pending, Ready, Am2320Driver::poll() (+2 more)

### Community 31 - "FakePwm"
Cohesion: 0.50
Nodes (3): FakePwm, duty, writes

### Community 32 - "test_mqtt_router.cpp"
Cohesion: 0.23
Nodes (9): dispatchStr(), test_router_brightness_valid_and_clamp(), test_router_floor_target_valid(), test_router_rejects_garbage_and_invalid_inputs(), test_router_valid_on_off_commands(), test_state_publisher_keeps_dirty_bit_on_publish_failure(), test_state_publisher_mark_all_dirty_and_retained_flags(), test_state_publisher_only_dirty_topics_flushed() (+1 more)

### Community 33 - "light"
Cohesion: 0.20
Nodes (10): brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, name, payload_off, payload_on, state_topic (+2 more)

### Community 34 - "FakeMqttPublisher"
Cohesion: 0.20
Nodes (8): FakeMqttPublisher, failAfter, messages, nextResult, PublishedMsg, payload, retained, topic

### Community 35 - "binary_sensor"
Cohesion: 0.22
Nodes (8): device_class, name, payload_off, payload_on, state_topic, unique_id, mqtt, binary_sensor

### Community 36 - "2026-10-20-argon-refactoring.md"
Cohesion: 0.22
Nodes (7): Block 1 gate — STOP, Block 4 gate — STOP, Task 1.1: Native-тесты и Config, Task 1.2: Секреты и скелет прошивки, Task 4.2: Реле и интеграция пола, Блок 1. Инфраструктура, Блок 4. Тёплый пол

### Community 37 - "3. Текущее состояние"
Cohesion: 0.25
Nodes (6): 3. Текущее состояние, Block 3 gate — STOP, Task 3.1: Таблица CIE1931, Task 3.3: PWM-адаптер и интеграция света, Блок 3. Свет и CIE1931, ArduinoPwm

### Community 38 - "sensor"
Cohesion: 0.25
Nodes (8): sensor, device_class, name, state_class, state_topic, unique_id, unit_of_measurement, value_template

### Community 39 - "switch"
Cohesion: 0.25
Nodes (8): switch, command_topic, icon, name, payload_off, payload_on, state_topic, unique_id

### Community 40 - "Task 5.2: `NetworkManager` и MQTT"
Cohesion: 0.29
Nodes (6): Block 5 gate — STOP, Task 5.1: Формирование JSON, Task 5.2: `NetworkManager` и MQTT, Task 5.3: Сквозная проверка и документация, Блок 5. Сеть, MQTT и телеметрия, Примечания по реализации

### Community 41 - "AirReadStatus"
Cohesion: 0.33
Nodes (5): AirReadStatus, Error, Pending, Ready, ArduinoSensors::pollAirRead()

### Community 43 - "Блок 2. Датчики и неблокирующий опрос"
Cohesion: 0.50
Nodes (4): Block 2 gate — STOP, Task 2.1: `SensorManager` — чистый автомат, Task 2.2: Аппаратный адаптер датчиков и интеграция, Блок 2. Датчики и неблокирующий опрос

### Community 44 - "План реализации рефакторинга Argon"
Cohesion: 0.50
Nodes (4): File Structure, Global Constraints, Review Focus, План реализации рефакторинга Argon

### Community 45 - "State"
Cohesion: 0.50
Nodes (4): State, Idle, WaitingData, Waking

### Community 47 - "AirState"
Cohesion: 0.67
Nodes (3): AirState, Idle, Reading

### Community 48 - "FloorState"
Cohesion: 0.67
Nodes (3): FloorState, Idle, Waiting

## Knowledge Gaps
- **167 isolated node(s):** `router_`, `ssid_`, `wifiPassword_`, `mqttUser_`, `mqttPassword_` (+162 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 388 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `FloorThermostat` connect `FloorThermostat` to `AGENTS.md`, `main.cpp`, `Smart Home Hall — умный коридор на ESP8266`, `2026-10-20-argon-refactoring.md`, `3. Текущее состояние`, `CommandSink`, `Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq``?**
  _High betweenness centrality (0.163) - this node is a cross-community bridge._
- **Are the 32 inferred relationships involving `FloorThermostat` (e.g. with `3. Текущее состояние` and `5. Архитектура`) actually correct?**
  _`FloorThermostat` has 32 INFERRED edges - model-reasoned connections that need verification._
- **What connects `router_`, `ssid_`, `wifiPassword_` to the rest of the system?**
  _167 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AGENTS.md` be split into smaller, more focused modules?**
  _Cohesion score 0.05384615384615385 - nodes in this community are weakly interconnected._
- **Why does `NetworkManager` connect `NetworkManager` to `AGENTS.md`, `main.cpp`, `Smart Home Hall — умный коридор на ESP8266`, `Task 5.2: `NetworkManager` и MQTT`, `План реализации рефакторинга Argon`, `План реализации итерации Neon`, `IMqttPublisher`?**
  _High betweenness centrality (0.150) - this node is a cross-community bridge._
- **Are the 22 inferred relationships involving `LightController` (e.g. with `3. Текущее состояние` and `5. Архитектура`) actually correct?**
  _`LightController` has 22 INFERRED edges - model-reasoned connections that need verification._
- **Should `main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.10256410256410256 - nodes in this community are weakly interconnected._