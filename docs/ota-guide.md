# Прошивка по воздуху (OTA) — пошаговая шпаргалка

Контроллер «Умный коридор» (Wemos D1 Mini, ESP8266) начиная с итерации **Neon** поддерживает обновление прошивки по Wi-Fi через `ArduinoOTA`.

- **Рабочая директория проекта:** `/home/coe/Projects/Smart.Home.Hall`
- **IP-адрес контроллера (MikroTik RB5009):** `10.10.11.3` (DHCP Active Host Name: `Smart.Hall`)
- **Имя mDNS для OTA:** `hall-esp8266` (`hall-esp8266.local`)
- **Путь к PlatformIO CLI:** `~/.platformio/penv/bin/pio` (`which pio` в обычном терминале пустой, потому что PlatformIO ставится в свою виртуальную среду `~/.platformio/penv/bin/`)

---

## 1. Первичная настройка (делается один раз по USB)

Чтобы на плате заработал OTA, нужно **один раз** прошить её по кабелю с заданным паролем OTA:

1. Откройте локальный файл `include/Secrets.h` (он в `.gitignore`, в git не попадает) и добавьте строку с паролем OTA (шаблон в `include/Secrets.h.example`):

   ```cpp
   #define WIFI_SSID "ваш-wifi"
   #define WIFI_PASS "ваш-пароль-wifi"
   #define MQTT_USER "mqtt-user"
   #define MQTT_PASS "mqtt-pass"
   #define OTA_PASS  "придумайте-надёжный-пароль-ota"
   ```

   > Если `OTA_PASS` не указан или пустой, прошивка соберётся и будет работать штатно, но OTA ради безопасности **не включится** (в Serial выведется `[OTA] disabled: OTA_PASS not set in Secrets.h`).

2. Подключите Wemos D1 Mini по USB и в VS Code выполните обычную прошивку:
   - В левой панели нажмите иконку **PlatformIO** (голова муравья) → **PROJECT TASKS** → **`d1_mini`** → **`General`** → **`Upload and Monitor`** (или кнопка `→` в нижней синей полосе VS Code).
3. Убедитесь, что в мониторе порта появились строки:

   ```text
   [NET] WiFi connected IP=10.10.11.3 GW=10.10.11.1 RSSI=-58 host=Smart.Hall
   [OTA] ready host=hall-esp8266
   ```

   После этого USB-кабель можно отключить — все дальнейшие прошивки идут по Wi-Fi.

---

## 2. Как прошивать по Wi-Fi в VS Code (повседневный способ)

Компьютер должен находиться в той же сети, с доступом к `10.10.11.3`.

### Способ 1 — одной кнопкой в интерфейсе VS Code (рекомендуемый)

В `platformio.ini` уже настроено окружение **`d1_mini_ota`** (`upload_port = 10.10.11.3`), а скрипт `tools/ota_auth.py` сам подставляет `OTA_PASS` из вашего `include/Secrets.h`:

1. Откройте проект `/home/coe/Projects/Smart.Home.Hall` в VS Code.
2. Нажмите иконку **PlatformIO** (муравей) на левой панели.
3. В разделе **PROJECT TASKS** раскройте **`d1_mini_ota`** → **`General`** → нажмите **`Upload`**.

> Также можно переключить активное окружение в нижней синей полосе VS Code (`env:d1_mini` → `env:d1_mini_ota`) и нажимать привычную стрелку `→` (Upload). Чтобы снова шить по USB — верните `env:d1_mini`.

### Способ 2 — из терминала VS Code (одна команда)

Поскольку `pio` не в системном `PATH`, используйте полный путь к бинарнику:

```bash
cd /home/coe/Projects/Smart.Home.Hall
~/.platformio/penv/bin/pio run -e d1_mini_ota -t upload
```

> Или откройте встроенный терминал PlatformIO (**PlatformIO → Miscellaneous → PlatformIO Core CLI**), где команда `pio` уже доступна напрямую: `pio run -e d1_mini_ota -t upload`.

### Способ 3 — вручную с другим IP или паролем

Если IP-адрес платы изменился (и вы не меняли `upload_port` в `platformio.ini`):

```bash
~/.platformio/penv/bin/pio run -e d1_mini -t upload \
  --upload-port 10.10.11.3 \
  --upload-flags="--auth=ВАШ_OTA_PASS"
```

### Как узнать IP-адрес платы, если он изменился

- На MikroTik RB5009: **IP → DHCP Server → Leases**, графа **Active Host Name**: `Smart.Hall`.
- В Linux: `avahi-browse -r _arduino._tcp` или `ping hall-esp8266.local`.

---

## 3. Безопасность во время прошивки

- В момент старта OTA (`ArduinoOTA.onStart`) прошивка **принудительно выключает реле тёплого пола (`D8 = LOW`, 600 Вт)** и **гасит LED-ленту (`D7 = 0`)**.
- Во время заливки (5–15 секунд) автоматика движения и термостат на паузе.
- После окончания заливки ESP8266 автоматически перезагрузится в безопасном режиме (`всё OFF`) и переподключится к Wi-Fi и MQTT.

---

## 4. Частые проблемы и решения

| Проблема | Причина и решение |
|---|---|
| `which pio` ничего не выводит / `pio: command not found` | PlatformIO не добавлен в системный `PATH`. Используйте `~/.platformio/penv/bin/pio` или кнопку **`d1_mini_ota → Upload`** в панели PlatformIO в VS Code. |
| `No response from device` / зависание на `Sending invitation` | Файрвол Linux (UFW/firewalld) блокирует обратное TCP-подключение от `10.10.11.3` к скрипту `espota.py`. Добавьте в `platformio.ini` в секцию `[env:d1_mini_ota]` строку `upload_flags = --host_port=3232` и разрешите входящий TCP порт `3232` с `10.10.11.3` (например, `sudo ufw allow from 10.10.11.3 to any port 3232 proto tcp`). |
| `Authentication Failed` | Неверный `OTA_PASS`. Сверьте `OTA_PASS` в `include/Secrets.h` с тем, с которым прошивка заливалась на плату. |
| Пропало питание посреди прошивки / плата не отвечает | Прошейте по USB через **`d1_mini → Upload`** — загрузчик ESP8266 аппаратный, «окирпичить» плату по OTA невозможно. |
