# Contributing

Bee Thing Firmware is primarily open to community contributions that add support
for new sensors and transports. The goal is to let makers adapt the firmware to
their own hardware without rewriting the core measurement loop.

## Design Principles

- Sensors and transports expose small common interfaces.
- The core owns scheduling, configuration, calibration, and normalized readings.
- Transports own encoding and delivery.
- Bee Thing JSON belongs to HTTP-oriented transports and gateways, not to the core.
- Build variants select sensors and transports at compile time.
- Runtime configuration stores deployment-specific values such as tokens,
  endpoints, calibration factors, intervals, and network credentials.
- The project should support native tests for protocol, calibration, config, and
  pure logic without requiring hardware.

## Sensor Contributions

A sensor contribution should include:

- one implementation of the common sensor interface;
- one PlatformIO build flag or environment example;
- documentation for wiring and runtime configuration;
- native tests for pure logic where possible;
- hardware notes when behavior cannot be tested natively.

## Transport Contributions

A transport contribution should include:

- one implementation of the common transport interface;
- documentation for destination setup and runtime configuration;
- native tests for payload encoding or retry logic where possible;
- hardware or network notes when behavior cannot be tested natively.

## Quality Checks

Run the firmware checks before opening a contribution:

```bash
# Run native tests for core logic, protocol payloads, and config parsing.
pio test -e native

# Build the ESP32 firmware for the WiFi + HX711 profile.
pio run -e esp32dev_wifi_hx711

# Build the ESP32-S3 Super Mini preset for the WiFi + HX711 profile.
pio run -e super_mini_esp32_s3_wifi_hx711
```

Run the host CLI checks when changing `tools/bee-config`:

```bash
cd tools/bee-config
uv run --python 3.12 --extra dev ruff check .
uv run --python 3.12 --extra dev ruff format --check .
uv run --python 3.12 --extra dev mypy
```
