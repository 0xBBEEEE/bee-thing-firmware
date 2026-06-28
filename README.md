# Bee Thing Firmware

## [Documentation Utilisateur • User Documentation](https://bee-thing.uiguig.ovh/docs/firmware/utiliser).

Ce README est la documentation technique pour les contributeurs et les
intégrateurs qui construisent, testent ou modifient le firmware.

Pour la notice d'utilisation, consultez la [documentation utilisateur](https://bee-thing.uiguig.ovh/docs/firmware/utiliser).

This README is the technical documentation for contributors and integrators who
build, test, or modify the firmware.

For the user documentation, see the [User Documentation](https://bee-thing.uiguig.ovh/docs/en/firmware/use).

## Introduction

Open-source firmware for maker-friendly beehive scales.

The firmware is designed as a small bridge between two sides:

- **southbound**: sensors and local hardware inputs;
- **northbound**: transports and gateways that move measurements somewhere else.

The core firmware should stay independent from Bee Thing's HTTP JSON protocol. It
collects normalized readings and metadata, then delegates message encoding and
delivery to the configured transport. This keeps the project reusable for direct
HTTP ingestion, compact LoRa payloads, wired gateways such as CAN or RS485, and
community-contributed transports.

## Architecture

```mermaid
flowchart TB
    subgraph South["Southbound: sensors"]
        HX711["HX711 weight sensor"]
        TH["Temperature / humidity sensor"]
        BAT["Battery / power sensor"]
        CustomSensor["Community Sensor"]
    end

    subgraph Core["Firmware core"]
        Scheduler["Scheduler / deep sleep"]
        Config["Runtime config"]
        Registry["Compile-time module registry"]
        Readings["Normalized readings"]
        Calibration["Calibration and tare"]
        Diagnostics["Diagnostics and logs"]
    end

    subgraph North["Northbound: transports"]
        HttpWifi["HTTP over WiFi"]
        HttpCellular["HTTP over 4G / LTE-M"]
        TtnLora["LoRaWAN / TTN payload"]
        CustomLora["Custom LoRa gateway payload"]
        Wired["CAN / RS485 payload"]
        CustomTransport["Community Transport"]
    end

    subgraph Destinations["Destinations"]
        BeeThing["Bee Thing ingress API"]
        Gateway["Gateway / decoder"]
        Other["Other software"]
    end

    HX711 --> Readings
    TH --> Readings
    BAT --> Readings
    CustomSensor --> Readings

    Scheduler --> Config
    Config --> Registry
    Registry --> HX711
    Registry --> TH
    Registry --> BAT
    Readings --> Calibration
    Calibration --> Diagnostics
    Diagnostics --> HttpWifi
    Diagnostics --> HttpCellular
    Diagnostics --> TtnLora
    Diagnostics --> CustomLora
    Diagnostics --> Wired
    Diagnostics --> CustomTransport

    HttpWifi -->|"Bee Thing JSON v1"| BeeThing
    HttpCellular -->|"Bee Thing JSON v1"| BeeThing
    TtnLora -->|"Compact payload"| Gateway
    CustomLora -->|"Custom payload"| Gateway
    Wired -->|"Field bus payload"| Gateway
    CustomTransport --> Other
    Gateway -->|"Bee Thing JSON v1 or another protocol"| BeeThing
```

## Current Build Targets

```bash
# Run native tests for core logic, protocol payloads, and config parsing.
pio test -e native

# Build the ESP32 firmware for the WiFi + HX711 profile.
pio run -e esp32dev_wifi_hx711

# Build the ESP32-S3 Super Mini preset for the WiFi + HX711 profile.
pio run -e super_mini_esp32_s3_wifi_hx711

# Build the Waveshare ESP32-S3-A7670E-4G board using WiFi + HX711.
pio run -e waveshare_esp32_s3_a7670e_wifi_hx711

# Build the same Waveshare board using the onboard A7670E modem + HX711.
pio run -e waveshare_esp32_s3_a7670e_4g_hx711
```

The current firmware builds:

- `BeeThingCore`: sensor/transport interfaces, normalized readings, calibration,
  message IDs, and the orchestration loop;
- `BeeThingProtocol`: Bee Thing HTTP JSON v1 payload encoding;
- `Hx711Sensor`: weight readings through HX711;
- `WifiHttpTransport`: direct HTTP ingestion over WiFi;
- `CellularHttpTransport`: direct HTTP ingestion through a SIMCom A7670-style
  modem using TinyGSM;
- `esp32dev_wifi_hx711`: ESP32 Arduino firmware wiring the pieces together;
- `super_mini_esp32_s3_wifi_hx711`: ESP32-S3 Super Mini firmware with onboard
  config button and RGB status LED;
- `waveshare_esp32_s3_a7670e_wifi_hx711`: Waveshare ESP32-S3-A7670E-4G board
  using the ESP32-S3 WiFi radio;
- `waveshare_esp32_s3_a7670e_4g_hx711`: Waveshare ESP32-S3-A7670E-4G board
  using the onboard A7670E modem.

The ESP32 environment pins `platformio/espressif32@6.9.0` for stability. Newer
Arduino ESP32 3.x builds can be evaluated later, but the initial target should
prefer a predictable toolchain.

Compile-time configuration should only provide firmware defaults and board
hardware wiring. Deployment-specific values such as WiFi credentials, ingress
URL, scale token, calibration, tare, and sleep interval are stored as runtime
configuration in ESP32 NVS so makers do not have to compile secrets into the
firmware.

## Runtime Configuration

The firmware enters config mode when:

- no runtime config has been saved yet;
- the saved config is invalid;
- the config button is pressed during boot or wakes the ESP32 from deep sleep;
- the firmware is built with `-D BEE_CONFIG_ONLY`.

Config mode always exposes the serial CLI. On ESP32-S3 board presets that enable
`BEE_CONFIG_PORTAL`, a long press on the config button also starts a WiFi access
point and HTTP configuration portal. The LED switches from blue config mode to
cyan while the portal is active.

Default portal access point:

```text
SSID: BeeThing-Config
Password: beething-config
URL: http://192.168.4.1/
```

The portal shows diagnostics first, then links to the configuration form. It
uses the same runtime config keys and validation rules as the serial CLI. The
`Run measurement cycle` button stops the portal, turns WiFi off, and leaves
config mode.

The normal provisioning flow is interactive. Flash the firmware, connect to the
serial config CLI, set values, validate them, save them, then leave config mode:

```bash
pio run -e esp32dev_wifi_hx711 -t upload
cd tools/bee-config
python -m pip install -e .

# The CLI auto-detects the serial port when one likely device is connected.
# Test the connection by listing the config values
bee-config show

# Pass --port explicitly if several serial devices are connected.
bee-config show --port /dev/cu.usbserial-0001

bee-config set wifi.ssid "Workshop WiFi"
bee-config set wifi.password "secret"
bee-config set ingress.url "https://api.example.test/metrics"
bee-config set scale.token "bt_scale_token"
bee-config set hx711.scale_factor "1234.5"
bee-config set hx711.tare_offset "42"
bee-config validate
bee-config save
bee-config run
```

For a 4G build, WiFi credentials are not needed. Leave the cellular APN blank
first: on supported SIMs the modem can usually reuse the operator profile from
the SIM or network registration. Configure an APN only when the modem registers
on the network but cannot open data service.

```bash
bee-config set cellular.apn ""
bee-config set cellular.username ""
bee-config set cellular.password ""
bee-config set cellular.sim_pin ""
bee-config set ingress.url "http://bee-thing.uiguig.ovh/api/v1/metrics"
bee-config set scale.token "bt_scale_token"
bee-config validate
bee-config save
bee-config run
```

The first cellular transport supports plain HTTP only. Keep the Bee Thing ingestion URL on the HTTP `/metrics` route.

For repeated provisioning, the same values can be automated with a JSON file:

```bash
bee-config provision scale-001.json
bee-config run
```

JSON provisioning examples live in [`examples/`](examples/). Start from
[`examples/provisioning.production.example.json`](examples/provisioning.production.example.json)
for Bee Thing production ingestion.

Useful serial commands:

```text
show
get wifi.ssid
set wifi.ssid "Workshop WiFi"
set cellular.apn ""
set scale.token "bt_scale_token"
validate
save
factory-reset
run
reboot
```

Secrets are accepted at runtime and masked in `show` / `get` output.

### Message IDs

Bee Thing HTTP messages include a `message_id` used by the ingress API for
idempotent retries. The ESP32 firmware currently formats it as:

```text
<hardware-profile>-<chip-id>-<boot-count>-<sequence>
```

Example:

```text
super_mini_esp32_s3_wifi_hx711-ac276eaf7458-00000001-00000001
```

- `hardware-profile`: compile-time board/profile name.
- `chip-id`: ESP32 eFuse MAC address, rendered as 12 lowercase hexadecimal
  characters.
- `boot-count`: monotonic counter persisted in ESP32 NVS and incremented for
  each measurement boot.
- `sequence`: per-boot message counter. It is usually `00000001` today because
  the firmware sends one measurement before deep sleep.

The backend deduplicates messages by `(scale_id, message_id)`, so the same
`message_id` sent by two different scale tokens is treated as two distinct
messages.

Board-specific config-mode hardware is optional and selected through build
flags. Set any pin to `-1` to disable it:

```ini
build_flags =
    -D BEE_CONFIG_BUTTON_PIN=0
    -D BEE_CONFIG_BUTTON_ACTIVE_LOW=1
    -D BEE_STATUS_LED_RED_PIN=12
    -D BEE_STATUS_LED_GREEN_PIN=13
    -D BEE_STATUS_LED_BLUE_PIN=14
    -D BEE_STATUS_LED_ACTIVE_HIGH=1
```

For boards with a single onboard WS2812 status LED, use
`BEE_STATUS_LED_WS2812_PIN` instead of the three discrete RGB pins.

Validated PlatformIO environments are composed from separate hardware, transport,
and sensor sections. For example, the `super_mini_esp32_s3_wifi_hx711`
environment uses the `hardware_super_mini_esp32_s3`, `transport_wifi_http`, and
`sensor_hx711` sections:

```ini
[hardware_super_mini_esp32_s3]
build_flags =
    -D BEE_CONFIG_BUTTON_PIN=0
    -D BEE_CONFIG_BUTTON_ACTIVE_LOW=1
    -D BEE_STATUS_LED_WS2812_PIN=48
    -D ARDUINO_USB_MODE=1
    -D ARDUINO_USB_CDC_ON_BOOT=1
```

This preset follows the common ESP32-S3 Super Mini / ESP32-S3 Mini mapping:
BOOT button on `GPIO0`, onboard WS2812 RGB LED on `GPIO48`, native USB-C serial.
Override the build flags if your board variant uses a different wiring.

The Waveshare ESP32-S3-A7670E-4G preset keeps the board wiring in one place:

```ini
[hardware_waveshare_esp32_s3_a7670e_4g]
build_flags =
    -D BEE_CONFIG_BUTTON_PIN=0
    -D BEE_CONFIG_BUTTON_ACTIVE_LOW=1
    -D BEE_STATUS_LED_WS2812_PIN=38
    -D BEE_MODEM_UART_RX_PIN=18
    -D BEE_MODEM_UART_TX_PIN=17
    -D BEE_MODEM_POWER_PIN=33
```

The WiFi and 4G Waveshare environments reuse that same hardware section and only
swap `transport_wifi_http` for `transport_cellular_http`. This is deliberate:
cards describe physical wiring, transports describe communication, and exposed
PlatformIO environments list only combinations that have a clear validation path.

The button is abstracted behind `ConfigModeTrigger`, and the RGB LED behind
`StatusIndicator`, so tests and future boards can replace the hardware without
touching the CLI or runtime config logic.

## Contributing

Bee Thing Firmware is mainly open to community contributions for new sensors and
transports. See [CONTRIBUTING.md](CONTRIBUTING.md) for design principles and
expected contribution shape.

## License

Licensed under the Apache License, Version 2.0.

Copyright 2026 Bee Thing contributors.
