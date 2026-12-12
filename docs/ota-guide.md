# Прошивка по воздуху (OTA) — пошаговая шпаргалка

Контроллер «Умный коридор» (Wemos D1 Mini, ESP8266) начиная с итерации **Neon** поддерживает обновление прошивки по Wi-Fi через `ArduinoOTA`. Разбирать корпус и подключать USB-кабель каждый раз не нужно.

---

## 1. Первичная настройка (делается один раз по USB)

Чтобы на плате заработал OTA, нужно один раз прошить её по кабелю с заданным паролем OTA:

1. Откройте локальный файл `include/Secrets.h` (он в `.gitignore`, в git не попадает) и добавьте строку с паролем OTA (шаблон есть в `include/Secrets.h.example`):

   ```cpp
   #define WIFI_SSID "ваш-wifi"
   #define WIFI_PASS "ваш-пароль-wifi"
   #define MQTT_USER "mqtt-user"
   #define MQTT_PASS "mqtt-pass"
   #define OTA_PASS  "придумайте-надёжный-пароль-ota"
   ```

   > Если `OTA_PASS` не указан или пустой, прошивка соберётся и будет работать штатно, но OTA для безопасности **не включится** (в Serial выведется `[OTA] disabled: OTA_PASS not set in Secrets.h`).

2. Подключите Wemos D1 Mini по USB и прошейте один раз:

   ```bash
   export PATH="$HOME/.platformio/penv/bin:$PATH"
   pio run -t upload -t monitor
   ```

3. Убедитесь, что в мониторе порта появились строки:

   ```text
   [NET] WiFi connected IP=192.168.X.Y GW=192.168.X.1 RSSI=-58
   [OTA] ready host=hall-esp8266
   ```

   Запомните IP-адрес платы `192.168.X.Y` (удобно закрепить его статически в DHCP роутера по MAC-адресу ESP8266).

---

## 2. Как прошивать по Wi-Fi (повседневная команда)

Компьютер должен находиться в той же локальной сети Wi-Fi/LAN, что и контроллер.

### Вариант А — по IP-адресу (самый надёжный способ)

```bash
export PATH="$HOME/.platformio/penv/bin:$PATH"
pio run -e d1_mini -t upload \
  --upload-port 192.168.X.Y \
  --upload-flags="--auth=ваш-пароль-ota"
```

### Вариант Б — по mDNS-имени (если в сети работает mDNS/Avahi)

```bash
export PATH="$HOME/.platformio/penv/bin:$PATH"
pio run -e d1_mini -t upload \
  --upload-port hall-esp8266.local \
  --upload-flags="--auth=ваш-пароль-ota"
```

### Как узнать IP-адрес платы, если забыли

- В веб-интерфейсе роутера (например, MikroTik → **IP → DHCP Server → Leases**, графа **Active Host Name**: `Smart.Hall`).
- В Linux/macOS: `avahi-browse -r _arduino._tcp` или `ping hall-esp8266.local`.
- По логу MQTT/Serial при перезагрузке.

---

## 3. Безопасность во время прошивки

- В момент старта OTA (`ArduinoOTA.onStart`) прошивка **принудительно выключает реле тёплого пола (`D8 = LOW`, 600 Вт)** и **гасит LED-ленту (`D7 = 0`)**.
- Во время заливки (5–15 секунд) автоматика движения и термостат на паузе.
- После окончания заливки ESP8266 автоматически перезагрузится в безопасном режиме (`всё OFF`) и переподключится к Wi-Fi и MQTT.

---

## 4. Частые проблемы и решения

| Проблема | Причина и решение |
|---|---|
| `No response from device` / зависание на `Sending invitation` | Брандмауэр на ПК (UFW/firewalld) блокирует обратное TCP-подключение от ESP8266 к `espota.py`. Откройте порт или укажите фиксированный локальный порт: `--upload-flags="--auth=ПАРОЛЬ --host_port=3232"` и разрешите входящий TCP 3232 в локальной сети. |
| `Authentication Failed` | Неверный `OTA_PASS`. Сверьте с `include/Secrets.h`, с которым собиралась прошивка на плате. |
| `hall-esp8266.local` не находится | Используйте прямой IP-адрес платы (`--upload-port 192.168.X.Y`). |
| Пропало питание посреди прошивки / плата не выходит на связь | Прошейте по USB обычной командой `pio run -t upload` — загрузчик ESP8266 аппаратный, «окирпичить» плату по OTA невозможно. |
