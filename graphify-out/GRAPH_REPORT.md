# Graph Report - Smart.Home.Hall  (2026-12-13)

## Corpus Check
- 46 files · ~24,969 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 3 file(s) not represented in the graph (top: (none) 1, .gbr 1, .ini 1)

## Summary
- 697 nodes · 1126 edges · 33 communities (32 shown, 1 thin omitted)
- Extraction: 80% EXTRACTED · 20% INFERRED · 0% AMBIGUOUS · INFERRED: 227 edges (avg confidence: 0.89)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `d89a88b6`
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
- light
- FakeBus
- src/main.cpp
- FakeCommandSink
- ILightObserver
- climate
- StatePublisher
- SensorManager
- IMqttCommandSink
- test_light.cpp
- ILightObserver
- FakeObserver
- StatePublisher.cpp
- План реализации итерации Neon
- SensorSnapshot
- SensorConfig
- LightController.cpp
- DirtyBit
- IMqttPublisher
- ISensorBus
- Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`
- Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации
- FakePwm
- FloorState

## God Nodes (most connected - your core abstractions)
1. `FloorThermostat` - 64 edges
2. `LightController` - 61 edges
3. `NetworkManager` - 48 edges
4. `StatePublisher` - 44 edges
5. `SensorManager` - 29 edges
6. `climate` - 23 edges
7. `FakeCommandSink` - 21 edges
8. `ArduinoSensors` - 18 edges
9. `FakeBus` - 15 edges
10. `FloorConfig` - 14 edges

## Surprising Connections (you probably didn't know these)
- `6. Целевое решение (эскиз, не финальный план)` --references--> `FloorThermostat`  [INFERRED]
  docs/freeze-analysis.md → include/core/FloorThermostat.h
- `Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20` --references--> `ArduinoSensors`  [INFERRED]
  docs/superpowers/plans/2026-12-13-neon-refactoring.md → include/hal/ArduinoSensors.h
- `5. Архитектура` --references--> `NetworkManager`  [INFERRED]
  AGENTS.md → include/NetworkManager.h
- `Task 5.2: `NetworkManager` и MQTT` --references--> `NetworkManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/NetworkManager.h
- `План реализации рефакторинга Argon` --references--> `NetworkManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/NetworkManager.h

## Import Cycles
- None detected.

## Communities (33 total, 1 thin omitted)

### Community 0 - "AGENTS.md"
Cohesion: 0.05
Nodes (31): 10. Соглашения по коду, 11. Безопасность, 12. Проверка и Definition of Done, 13. Git, 14. Запрещено, 15. Принятые решения, 1. Что за проект, 2. Источники правды (+23 more)

### Community 1 - "main.cpp"
Cohesion: 0.06
Nodes (23): 1. Краткий вывод, 2. Что именно блокирует `loop()`, 3. Как это выглядит во времени, 4. Почему «иногда» и почему во время розжига, 5. Проверка гипотез из PRD, 6. Целевое решение (эскиз, не финальный план), 7. Как подтвердить на железе, 8. Вопросы, влияющие на реализацию (+15 more)

### Community 2 - "Smart Home Hall — умный коридор на ESP8266"
Cohesion: 0.12
Nodes (17): Home Assistant, MQTT API, Smart Home Hall — умный коридор на ESP8266, Архитектура, Возможности, Для AI-агентов, Документация, Железо (+9 more)

### Community 3 - "test_sensors.cpp"
Cohesion: 0.21
Nodes (13): Task 4.2: Реле и интеграция пола, Task 5.2: `NetworkManager` и MQTT, snapshot_, test_air_failure_invalidates_and_recovers(), test_first_update_requests_floor_and_reads_air(), test_floor_reads_after_conversion_time(), test_floor_retries_soon_after_invalid_read(), test_floor_waits_for_conversion_ready() (+5 more)

### Community 4 - "LightController"
Cohesion: 0.12
Nodes (13): Task 3.2: `LightController`, LightController, config_, current_, fadeStartMs_, fading_, lastActivityMs_, lastStepMs_ (+5 more)

### Community 5 - "FloorThermostat"
Cohesion: 0.05
Nodes (52): Task 4.1: `FloorThermostat`, Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`), Task 4.1: TPI-регулирование пола (медленный ШИМ для SSR-40 DA) и детектор термических аномалий, FloorConfig, defaultTargetC, hardMaxTempC, hysteresisC, maxTargetC (+44 more)

### Community 6 - "NetworkManager"
Cohesion: 0.06
Nodes (32): Task 1.4: Рефакторинг `NetworkManager` + интеграция в `main.cpp` + обновление `docs/hall.yaml`, MqttRouter, INetworkEvents, NetworkManager, attempted_, client_, clientId_, everConnected_ (+24 more)

### Community 7 - "CommandSink"
Cohesion: 0.20
Nodes (3): CommandSink, floor_, light_

### Community 8 - "LightConfig"
Cohesion: 0.06
Nodes (33): 3. Текущее состояние, Block 1 gate — STOP, Block 3 gate — STOP, Block 4 gate — STOP, Block 5 gate — STOP, File Structure, Global Constraints, Review Focus (+25 more)

### Community 9 - "light"
Cohesion: 0.06
Nodes (44): device, device_class, name, payload_off, payload_on, state_topic, unique_id, device (+36 more)

### Community 10 - "FakeBus"
Cohesion: 0.14
Nodes (9): FakeBus, airHum, airOk, airReads, airTemp, floorReady, floorRequests, floorTemp (+1 more)

### Community 11 - "src/main.cpp"
Cohesion: 0.05
Nodes (8): ArduinoRelay, formatTelemetry(), truncToTenths(), loop(), publishTelemetry(), SerialLightObserver, test_full_json_has_fixed_key_order(), test_invalid_sensors_are_null()

### Community 12 - "FakeCommandSink"
Cohesion: 0.05
Nodes (30): dispatchStr(), FakeCommandSink, floorMotionCalls, floorMotionValue, floorPowerCalls, floorPowerValue, floorTargetCalls, floorTargetValue (+22 more)

### Community 13 - "ILightObserver"
Cohesion: 0.20
Nodes (7): FakeObserver, motionChanges, motionMode, on, settledCount, settledPercent, stateChanges

### Community 14 - "climate"
Cohesion: 0.09
Nodes (22): action_template, action_topic, current_temperature_template, current_temperature_topic, initial, max_temp, min_temp, mode_command_template (+14 more)

### Community 15 - "StatePublisher"
Cohesion: 0.10
Nodes (11): StatePublisher, ALL_RETAINED_MASK, brightness_, dirtyMask_, floorHeat_, floorMaster_, floorMotion_, floorTargetC_ (+3 more)

### Community 16 - "SensorManager"
Cohesion: 0.12
Nodes (17): Block 2 gate — STOP, Task 2.1: `SensorManager` — чистый автомат, Task 2.2: Аппаратный адаптер датчиков и интеграция, Блок 2. Датчики и неблокирующий опрос, SensorManager, airInitialized_, bootMs_, config_ (+9 more)

### Community 17 - "IMqttCommandSink"
Cohesion: 0.21
Nodes (5): IMqttCommandSink, isTrailingWhitespaceOnly(), MqttRouter::dispatch(), MqttRouter::MqttRouter(), parseOnOff()

### Community 18 - "test_light.cpp"
Cohesion: 0.22
Nodes (11): test_any_light_command_resets_timer(), test_brightness_change_fades_from_current_level(), test_ha_brightness_then_on_and_reset_only_on_off(), test_initial_state_is_off_at_zero(), test_late_update_catches_up_without_overshoot(), test_motion_mode_timeout(), test_motion_turns_light_on_only_in_motion_mode(), test_power_on_fades_to_full_in_two_seconds() (+3 more)

### Community 19 - "ILightObserver"
Cohesion: 0.17
Nodes (5): ILightObserver, IPwmOutput, LightController::LightController(), LightController::setMotionMode(), LightController::update()

### Community 20 - "FakeObserver"
Cohesion: 0.15
Nodes (9): FakeObserver, heat, heatChanges, lastTarget, master, masterChanges, motionChanges, motionMode (+1 more)

### Community 21 - "StatePublisher.cpp"
Cohesion: 0.18
Nodes (10): StatePublisher::hasPending(), StatePublisher::markAllDirty(), StatePublisher::setBrightness(), StatePublisher::setFloorHeat(), StatePublisher::setFloorMaster(), StatePublisher::setFloorMotion(), StatePublisher::setFloorTarget(), StatePublisher::setLightMotion() (+2 more)

### Community 22 - "План реализации итерации Neon"
Cohesion: 0.20
Nodes (7): File Structure, Global Constraints, Review Focus, Task 1.1: Константы Neon, `inline constexpr` топики и шаблон `Secrets.h.example`, Task 1.3: Чистые `core/MqttRouter` и `core/StatePublisher` + native-тесты, План реализации итерации Neon, Этап 1. Критическая безопасность и MQTT (C1, C2, H1, H5, M4-часть)

### Community 23 - "SensorSnapshot"
Cohesion: 0.20
Nodes (10): SensorSnapshot, airHumPct, airTempC, airValid, floorLastReadC, floorSampleMs, floorTempC, floorValid (+2 more)

### Community 24 - "SensorConfig"
Cohesion: 0.20
Nodes (6): SensorConfig, airIntervalMs, floorConversionMs, floorIntervalMs, pirWarmupMs, SensorManager::SensorManager()

### Community 25 - "LightController.cpp"
Cohesion: 0.31
Nodes (6): LightController::applyAutoOff(), LightController::secondsSinceActivity(), LightController::setBrightness(), LightController::setPower(), LightController::startFade(), LightController::timeoutMs()

### Community 26 - "DirtyBit"
Cohesion: 0.22
Nodes (9): DirtyBit, BIT_FLOOR_HEAT_STATE, BIT_FLOOR_MOTION_STATE, BIT_FLOOR_STATE, BIT_FLOOR_TARGET_STATE, BIT_LIGHT_BRIGHTNESS_STATE, BIT_LIGHT_MOTION_STATE, BIT_LIGHT_MOVE (+1 more)

### Community 27 - "IMqttPublisher"
Cohesion: 0.29
Nodes (5): Самопроверка плана (Self-Review), IMqttPublisher, onOffPayload(), StatePublisher::flush(), StatePublisher::publishIfDirty()

### Community 29 - "Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`"
Cohesion: 0.40
Nodes (4): Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`, Task 2.2: Улучшение `SensorManager` (ретраи DS18B20, троттлинг `isFloorConversionReady`, защёлка PIR + антидребезг 60 мс), Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20, Этап 2. Датчики, детерминированный `loop()` (< 2 мс) и 64-битное время (H2, H3, H4, M1, M3)

### Community 30 - "Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации"
Cohesion: 0.50
Nodes (4): Task 4.2: RTC User Memory (`core/RtcState` + `hal/EspRtcStorage`), Task 4.3: LWT (`availability`), диагностика (`core/DiagFormatter` → `home/hall/diag`), `hal/OtaManager`, интеграция в `main.cpp` и `docs/hall.yaml`, Task 4.4: GitHub Actions CI, чистка и объединение документации, подробный гайд по OTA, обновление `graphify`, Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации

### Community 31 - "FakePwm"
Cohesion: 0.50
Nodes (3): FakePwm, duty, writes

### Community 32 - "FloorState"
Cohesion: 0.67
Nodes (3): FloorState, Idle, Waiting

## Knowledge Gaps
- **140 isolated node(s):** `router_`, `ssid_`, `wifiPassword_`, `mqttUser_`, `mqttPassword_` (+135 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 364 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `FloorThermostat` connect `FloorThermostat` to `AGENTS.md`, `main.cpp`, `Smart Home Hall — умный коридор на ESP8266`, `test_sensors.cpp`, `CommandSink`, `LightConfig`, `Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq``?**
  _High betweenness centrality (0.171) - this node is a cross-community bridge._
- **Are the 31 inferred relationships involving `FloorThermostat` (e.g. with `3. Текущее состояние` and `5. Архитектура`) actually correct?**
  _`FloorThermostat` has 31 INFERRED edges - model-reasoned connections that need verification._
- **What connects `router_`, `ssid_`, `wifiPassword_` to the rest of the system?**
  _140 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AGENTS.md` be split into smaller, more focused modules?**
  _Cohesion score 0.05384615384615385 - nodes in this community are weakly interconnected._
- **Why does `NetworkManager` connect `NetworkManager` to `AGENTS.md`, `main.cpp`, `Smart Home Hall — умный коридор на ESP8266`, `test_sensors.cpp`, `LightConfig`, `src/main.cpp`, `План реализации итерации Neon`, `IMqttPublisher`?**
  _High betweenness centrality (0.162) - this node is a cross-community bridge._
- **Are the 21 inferred relationships involving `LightController` (e.g. with `3. Текущее состояние` and `5. Архитектура`) actually correct?**
  _`LightController` has 21 INFERRED edges - model-reasoned connections that need verification._
- **Should `main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.05735430157261795 - nodes in this community are weakly interconnected._