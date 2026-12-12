# Graph Report - Smart.Home.Hall  (2026-12-13)

## Corpus Check
- 64 files · ~28,200 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 3 file(s) not represented in the graph (top: (none) 1, .gbr 1, .ini 1)

## Summary
- 881 nodes · 1449 edges · 64 communities (56 shown, 8 thin omitted)
- Extraction: 82% EXTRACTED · 18% INFERRED · 0% AMBIGUOUS · INFERRED: 262 edges (avg confidence: 0.89)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `f72a2451`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- main.cpp
- Smart Home Hall — умный коридор на ESP8266
- test_sensors.cpp
- LightController
- FloorThermostat.cpp
- NetworkManager
- CommandSink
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
- LightController.h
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
- Am2320Driver
- FloorThermostat
- test_mqtt_router.cpp
- light
- Packet
- binary_sensor
- test_floor.cpp
- 3. Структура проекта
- sensor
- switch
- with
- AirReadStatus
- ArduinoSensors.h
- Блок 2. Датчики и неблокирующий опрос
- src/main.cpp
- State
- formatDiag
- AirState
- FloorState
- formatTelemetry
- Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`)
- ThermalFault
- NetworkManager.cpp
- test_am2320.cpp
- payload_available
- NetworkEvents
- NetworkManager::update
- INetworkEvents
- MqttRouter
- Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации
- Am2320Protocol.h
- gen_cie_lut.py

## God Nodes (most connected - your core abstractions)
1. `FloorThermostat` - 75 edges
2. `LightController` - 60 edges
3. `NetworkManager` - 47 edges
4. `StatePublisher` - 47 edges
5. `SensorManager` - 47 edges
6. `ArduinoSensors` - 31 edges
7. `climate` - 24 edges
8. `FloorConfig` - 21 edges
9. `FakeCommandSink` - 21 edges
10. `SensorSnapshot` - 18 edges

## Surprising Connections (you probably didn't know these)
- `6. Целевое решение (эскиз, не финальный план)` --references--> `FloorThermostat`  [INFERRED]
  docs/freeze-analysis.md → include/core/FloorThermostat.h
- `3. Функциональные требования и инварианты` --references--> `StatePublisher`  [INFERRED]
  PRD.md → include/core/StatePublisher.h
- `4. Принятые решения (Argon + Neon)` --references--> `ArduinoPwm`  [INFERRED]
  PRD.md → include/hal/ArduinoPwm.h
- `Task 2.1: `SensorManager` — чистый автомат` --references--> `SensorManager`  [INFERRED]
  docs/superpowers/plans/2026-10-20-argon-refactoring.md → include/core/SensorManager.h
- `Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20` --references--> `ArduinoSensors`  [INFERRED]
  docs/superpowers/plans/2026-12-13-neon-refactoring.md → include/hal/ArduinoSensors.h

## Import Cycles
- None detected.

## Communities (64 total, 8 thin omitted)

### Community 1 - "main.cpp"
Cohesion: 0.08
Nodes (22): 1. Краткий вывод, 2. Что именно блокирует `loop()`, 3. Как это выглядит во времени, 4. Почему «иногда» и почему во время розжига, 5. Проверка гипотез из PRD, 6. Целевое решение (эскиз, не финальный план), 7. Как подтвердить на железе, 8. Вопросы, влияющие на реализацию (+14 more)

### Community 2 - "Smart Home Hall — умный коридор на ESP8266"
Cohesion: 0.06
Nodes (27): 1. Первичная настройка (делается один раз по USB), 2. Как прошивать по Wi-Fi (повседневная команда), 3. Безопасность во время прошивки, 4. Частые проблемы и решения, Вариант А — по IP-адресу (самый надёжный способ), Вариант Б — по mDNS-имени (если в сети работает mDNS/Avahi), Как узнать IP-адрес платы, если забыли, Прошивка по воздуху (OTA) — пошаговая шпаргалка (+19 more)

### Community 3 - "test_sensors.cpp"
Cohesion: 0.18
Nodes (12): test_async_air_pending_then_ready_and_error_counter(), test_first_update_requests_floor_and_reads_air(), test_floor_reads_after_conversion_time(), test_floor_retries_soon_after_invalid_read(), test_floor_waits_for_conversion_ready_with_throttling(), test_invalid_floor_values_are_rejected(), test_pir_debounce_filters_short_glitches(), test_pir_high_at_boot_does_not_trigger_after_warmup() (+4 more)

### Community 4 - "LightController"
Cohesion: 0.11
Nodes (15): Task 3.2: `LightController`, LightController, activeFadeMs_, config_, current_, fadeStartMs_, fading_, lastActivityMs_ (+7 more)

### Community 5 - "FloorThermostat.cpp"
Cohesion: 0.12
Nodes (15): IFloorObserver, IRelayOutput, FloorThermostat::FloorThermostat(), FloorThermostat::onMotion(), FloorThermostat::onSample(), FloorThermostat::onSensorInvalid(), FloorThermostat::recomputeHeat(), FloorThermostat::setMaster() (+7 more)

### Community 6 - "NetworkManager"
Cohesion: 0.09
Nodes (17): NetworkManager, attempted_, client_, clientId_, everConnected_, instance_, lastAttemptMs_, lastWifiAttemptMs_ (+9 more)

### Community 7 - "CommandSink"
Cohesion: 0.27
Nodes (4): CommandSink, floor_, light_, nowMs()

### Community 8 - "LightConfig"
Cohesion: 0.05
Nodes (39): Block 1 gate — STOP, Block 4 gate — STOP, Block 5 gate — STOP, Task 1.1: Native-тесты и Config, Task 1.2: Секреты и скелет прошивки, Task 4.2: Реле и интеграция пола, Task 5.1: Формирование JSON, Task 5.2: `NetworkManager` и MQTT (+31 more)

### Community 9 - "device"
Cohesion: 0.56
Nodes (10): device, device, identifiers, manufacturer, model, name, suggested_area, device (+2 more)

### Community 10 - "FakeBus"
Cohesion: 0.13
Nodes (10): FakeBus, airHum, airStarts, airStatus, airTemp, floorReady, floorRequests, floorTemp (+2 more)

### Community 11 - "cmath"
Cohesion: 0.16
Nodes (7): cie1931(), cie1931Interpolated(), LightController::dutyFor(), test_endpoints(), test_interpolated_clamping_and_midpoints(), test_known_values(), test_monotonic()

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
Cohesion: 0.10
Nodes (11): StatePublisher, ALL_RETAINED_MASK, brightness_, dirtyMask_, floorHeat_, floorMaster_, floorMotion_, floorTargetC_ (+3 more)

### Community 16 - "SensorManager"
Cohesion: 0.11
Nodes (18): SensorManager, airInitialized_, bootMs_, candidatePir_, config_, floorInvalidStreak_, floorRequested_, floorRetry_ (+10 more)

### Community 17 - "ArduinoSensors"
Cohesion: 0.11
Nodes (12): ArduinoSensors, am2320_, floorAddr_, floorSensors_, hasFloorAddr_, oneWire_, ArduinoSensors::begin(), ArduinoSensors::isFloorConversionReady() (+4 more)

### Community 18 - "test_light.cpp"
Cohesion: 0.17
Nodes (14): Task 5.3: Сквозная проверка и документация, test_any_light_command_resets_timer(), test_brightness_change_fades_proportionally_with_interpolation(), test_ha_brightness_then_on_and_reset_only_on_off(), test_initial_state_is_off_at_zero(), test_late_update_catches_up_without_overshoot(), test_long_uptime_over_50_days_does_not_wrap_activity(), test_motion_mode_timeout() (+6 more)

### Community 19 - "LightController.h"
Cohesion: 0.17
Nodes (8): File Structure, Global Constraints, Review Focus, План реализации рефакторинга Argon, IPwmOutput, FakePwm, duty, writes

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
Cohesion: 0.15
Nodes (13): SensorSnapshot, airErrorCount, airHumPct, airTempC, airValid, floorErrorCount, floorLastReadC, floorSampleMs (+5 more)

### Community 24 - "SensorConfig"
Cohesion: 0.17
Nodes (11): SensorConfig, airIntervalMs, floorConversionMs, floorIntervalMs, floorMaxInvalidStreak, floorReadyPollMs, pirDebounceMs, pirWarmupMs (+3 more)

### Community 25 - "LightController.cpp"
Cohesion: 0.18
Nodes (9): ILightObserver, LightController::applyAutoOff(), LightController::LightController(), LightController::secondsSinceActivity(), LightController::setBrightness(), LightController::setMotionMode(), LightController::setPower(), LightController::startFade() (+1 more)

### Community 26 - "DirtyBit"
Cohesion: 0.22
Nodes (9): DirtyBit, BIT_FLOOR_HEAT_STATE, BIT_FLOOR_MOTION_STATE, BIT_FLOOR_STATE, BIT_FLOOR_TARGET_STATE, BIT_LIGHT_BRIGHTNESS_STATE, BIT_LIGHT_MOTION_STATE, BIT_LIGHT_MOVE (+1 more)

### Community 27 - "IMqttPublisher"
Cohesion: 0.29
Nodes (5): Самопроверка плана (Self-Review), IMqttPublisher, onOffPayload(), StatePublisher::flush(), StatePublisher::publishIfDirty()

### Community 29 - "Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`"
Cohesion: 0.40
Nodes (4): Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq`, Task 2.2: Улучшение `SensorManager` (ретраи DS18B20, троттлинг `isFloorConversionReady`, защёлка PIR + антидребезг 60 мс), Task 2.3: Неблокирующий драйвер AM2320 (`core/Am2320Protocol` + `hal/Am2320Driver`) и кэш `DeviceAddress` DS18B20, Этап 2. Датчики, детерминированный `loop()` (< 2 мс) и 64-битное время (H2, H3, H4, M1, M3)

### Community 30 - "Am2320Driver"
Cohesion: 0.25
Nodes (5): Am2320Driver, stepAtMs_, Am2320Driver::poll(), Am2320Driver::start(), ArduinoSensors::startAirRead()

### Community 31 - "FloorThermostat"
Cohesion: 0.10
Nodes (15): Task 4.1: `FloorThermostat`, FloorThermostat, config_, floorTempC_, fullHeatStartMs_, fullHeatStartTempC_, fullHeatTracking_, hasHeatOffRef_ (+7 more)

### Community 32 - "test_mqtt_router.cpp"
Cohesion: 0.05
Nodes (30): dispatchStr(), FakeCommandSink, floorMotionCalls, floorMotionValue, floorPowerCalls, floorPowerValue, floorTargetCalls, floorTargetValue (+22 more)

### Community 33 - "light"
Cohesion: 0.20
Nodes (10): brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, name, payload_off, payload_on, state_topic (+2 more)

### Community 34 - "Packet"
Cohesion: 0.12
Nodes (17): Packet, crc32, flags, magic, reserved, targetTempTenths, Settings, floorMotionMode (+9 more)

### Community 35 - "binary_sensor"
Cohesion: 0.22
Nodes (8): device_class, name, payload_off, payload_on, state_topic, unique_id, mqtt, binary_sensor

### Community 36 - "test_floor.cpp"
Cohesion: 0.22
Nodes (16): test_floor_command_resets_timer(), test_hard_max_temp_turns_heat_off_unconditionally(), test_hysteresis_holds_between_bounds(), test_initial_state_is_off(), test_invalid_samples_are_ignored(), test_long_uptime_over_50_days_respects_timeouts(), test_master_off_turns_heat_off(), test_master_on_uses_cached_sample() (+8 more)

### Community 37 - "3. Структура проекта"
Cohesion: 0.06
Nodes (19): 1. О проекте, 2. Источники правды и порядок чтения, 3. Структура проекта, 4. Команды разработки и проверки, 5. Прошивка по воздуху (OTA) — контекст для ответов владельцу, 6. Железо и пины (не менять), 8. Соглашения по коду, безопасности и Git, Block 3 gate — STOP (+11 more)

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

### Community 42 - "ArduinoSensors.h"
Cohesion: 0.22
Nodes (5): Am2320Status, Error, Idle, Pending, Ready

### Community 43 - "Блок 2. Датчики и неблокирующий опрос"
Cohesion: 0.50
Nodes (4): Block 2 gate — STOP, Task 2.1: `SensorManager` — чистый автомат, Task 2.2: Аппаратный адаптер датчиков и интеграция, Блок 2. Датчики и неблокирующий опрос

### Community 44 - "src/main.cpp"
Cohesion: 0.18
Nodes (4): loop(), publishDiag(), publishTelemetry(), SerialLightObserver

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

### Community 51 - "Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`)"
Cohesion: 0.22
Nodes (6): Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`), Task 4.1: TPI-регулирование пола (медленный ШИМ для SSR-40 DA) и детектор термических аномалий, SerialFloorObserver, test_motion_mode_notifies_observer(), test_target_quantizes_to_tenths_and_notifies_observer(), test_target_rejects_nan_inf_and_out_of_range()

### Community 52 - "ThermalFault"
Cohesion: 0.27
Nodes (9): ThermalFault, HeaterNoResponse, None, Overheat, SsrStuckOn, thermalFaultName(), test_fault_heater_no_response_after_timeout_and_clears_on_rise(), test_fault_overheat_sets_and_clears() (+1 more)

### Community 54 - "NetworkManager.cpp"
Cohesion: 0.25
Nodes (7): NetworkManager::begin(), NetworkManager::callbackTrampoline(), NetworkManager::connected(), NetworkManager::handleMessage(), NetworkManager::publish(), NetworkManager::subscribeAll(), NetworkManager::wifiConnected()

### Community 55 - "test_am2320.cpp"
Cohesion: 0.36
Nodes (6): fillCrc(), makeFrame(), test_bad_crc_returns_false(), test_invalid_preamble_returns_false(), test_out_of_range_values_return_false(), test_valid_negative_temperature()

### Community 56 - "payload_available"
Cohesion: 0.54
Nodes (8): payload_available, payload_not_available, topic, availability, availability, availability, availability, availability

### Community 57 - "NetworkEvents"
Cohesion: 0.25
Nodes (5): NetworkEvents, network_, restoreSettingsAfterWatchdog(), safeShutdownOutputs(), setup()

### Community 59 - "INetworkEvents"
Cohesion: 0.40
Nodes (3): INetworkEvents, NetworkManager::NetworkManager(), NetworkManager::triggerWatchdogReboot()

### Community 61 - "Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации"
Cohesion: 0.50
Nodes (4): Task 4.2: RTC User Memory (`core/RtcState` + `hal/EspRtcStorage`), Task 4.3: LWT (`availability`), диагностика (`core/DiagFormatter` → `home/hall/diag`), `hal/OtaManager`, интеграция в `main.cpp` и `docs/hall.yaml`, Task 4.4: GitHub Actions CI, чистка и объединение документации, подробный гайд по OTA, обновление `graphify`, Этап 4. Новации (TPI, детектор аномалий, RTC, LWT, диагностика, OTA), CI и полная актуализация документации

## Knowledge Gaps
- **196 isolated node(s):** `router_`, `ssid_`, `wifiPassword_`, `mqttUser_`, `mqttPassword_` (+191 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 437 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **8 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `3. Структура проекта` connect `3. Структура проекта` to `Packet`, `LightController`, `StatePublisher`, `SensorManager`, `ArduinoSensors`, `MqttRouter`, `Am2320Driver`, `FloorThermostat`?**
  _High betweenness centrality (0.190) - this node is a cross-community bridge._
- **Are the 32 inferred relationships involving `FloorThermostat` (e.g. with `3. Структура проекта` and `6. Целевое решение (эскиз, не финальный план)`) actually correct?**
  _`FloorThermostat` has 32 INFERRED edges - model-reasoned connections that need verification._
- **What connects `router_`, `ssid_`, `wifiPassword_` to the rest of the system?**
  _196 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.07954545454545454 - nodes in this community are weakly interconnected._
- **Why does `FloorThermostat` connect `FloorThermostat` to `main.cpp`, `test_floor.cpp`, `3. Структура проекта`, `FloorThermostat.cpp`, `CommandSink`, `LightConfig`, `Task 1.2: Защита `FloorThermostat` (границы `25..35 °C`, `NaN`/`Inf`, отсечка `42 °C`, расширенный `IFloorObserver`)`, `ThermalFault`, `Task 2.1: 64-битное время (`uint64_t`) во всём `core/` и `floorSampleSeq``?**
  _High betweenness centrality (0.178) - this node is a cross-community bridge._
- **Are the 19 inferred relationships involving `LightController` (e.g. with `3. Структура проекта` and `Task 3.2: `LightController``) actually correct?**
  _`LightController` has 19 INFERRED edges - model-reasoned connections that need verification._
- **Should `Smart Home Hall — умный коридор на ESP8266` be split into smaller, more focused modules?**
  _Cohesion score 0.06451612903225806 - nodes in this community are weakly interconnected._