# PipCore v0.1 — experimental Heltec V3 companion

PipCore is an unofficial retro-inspired OLED interface for MeshCore, based on upstream companion-v1.19.0 (MIT licence). It preserves stock radio, BLE, Wi-Fi, channels, contacts and app protocol. The single PRG button cycles STAT, MESH, MSG and SYS; double press goes back. After the boot rescue window, long press SYS to access stock UI and long press stock home to return. Incoming messages use stock preview behaviour. The original Pip portrait is monochrome, 28×38 pixels.

## Build and install

From the repo root, run `python3 -m venv .venv`, activate it, install PlatformIO (`python -m pip install -U platformio`), then run `python -m platformio run -e Heltec_v3_field_terminal_ble`. Only upload after a successful compile. Use a supported Heltec WiFi LoRa 32 V3 with antenna attached, an existing configured MeshCore companion and a full device-specific flash backup. Do not erase or upload the filesystem. Verify your radio preset is correct for your jurisdiction; the stock fallback is not universal. Use `python -m platformio run -e Heltec_v3_field_terminal_ble -t upload --upload-port YOUR_PORT` with your actual USB port. A different firmware version or partition layout may lose data; retain the backup privately.

Wi-Fi can be set through the MeshCore companion app over BLE, using the normal settings. No credentials are needed in code.

## Validation

Run `c++ -std=c++11 -Wno-unused-parameter -I src -I src/helpers/ui/companion-new tests/pipcore_render_test.cpp -o /tmp/pipcore-render-test && /tmp/pipcore-render-test` for host renderer bounds and formatting. The original target was compiled successfully by the project owner; the newer portrait passed host checks only. RF, persistence and device-level tests are still required. This is not a verified emergency communication system.

Upstream: https://github.com/meshcore-dev/MeshCore/tree/companion-v1.19.0. Licence: [MIT](../license.txt).
