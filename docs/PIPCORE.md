# PipCore v0.2 development — experimental Heltec V3 companion

PipCore is an unofficial retro-inspired OLED interface for MeshCore, based on upstream companion-v1.19.0 (MIT licence). It preserves stock radio, BLE, Wi-Fi, channels, contacts and app protocol. The single PRG button cycles STAT, MESH, MSG, NET and SYS; double press goes back. After the boot rescue window, long press SYS to access stock UI and long press stock home to return. Incoming messages use stock preview behaviour. The original Pip portrait is monochrome, 28×38 pixels.

## Build and install

From the repo root, run `python3 -m venv .venv`, activate it, install PlatformIO (`python -m pip install -U platformio`), then run `python -m platformio run -e Heltec_v3_field_terminal_ble`. Only upload after a successful compile. Use a supported Heltec WiFi LoRa 32 V3 with antenna attached, an existing configured MeshCore companion and a full device-specific flash backup. Do not erase or upload the filesystem. Verify your radio preset is correct for your jurisdiction; the stock fallback is not universal. Use `python -m platformio run -e Heltec_v3_field_terminal_ble -t upload --upload-port YOUR_PORT` with your actual USB port. A different firmware version or partition layout may lose data; retain the backup privately.

Wi-Fi can be set through the MeshCore companion app over BLE, using the normal settings. No credentials are needed in code.

## Validation

Run `c++ -std=c++11 -Wno-unused-parameter -I src -I src/helpers/ui/companion-new tests/pipcore_render_test.cpp -o /tmp/pipcore-render-test && /tmp/pipcore-render-test` for host renderer bounds and formatting. The original target was compiled successfully by the project owner; the newer portrait passed host checks only. RF, persistence and device-level tests are still required. This is not a verified emergency communication system.

Upstream: https://github.com/meshcore-dev/MeshCore/tree/companion-v1.19.0. Licence: [MIT](../license.txt).

## v0.2 development — phone-free quick messages

Use the same `Heltec_v3_field_terminal_ble` target. The NET tab shows configured Wi-Fi state, IPv4 address and RSSI (no passwords). Configure Wi-Fi via the MeshCore app; the firmware keeps the upstream LoRa and BLE behavior. Do not expose the stock LAN companion port to the public internet. Wi-Fi failure does not intentionally disable LoRa.

### One-time quick-message setup

1. Pair the device using the standard MeshCore companion app. Create or import a **private** group channel in that app. Share its QR/key privately with intended members; all participating devices need the same secret and compatible radio settings. Public and hashtag channels are not appropriate for private quick messages. The skin never generates a universal key, logs a key, or falls back to Public.
2. On PipCore's MSG tab, hold PRG to open setup. Tap to cycle through eligible channels and the Back item; double tap to go backwards. Hold PRG to save the shown channel. The UI shows the slot and channel name. Names longer than the OLED width are shortened with `~`.
3. The selection is stored as a SHA-256 binding to the selected name and secret in the ESP32's local NVS `pipcore` namespace; it is not a new encryption key. If the channel is renamed, removed or its secret changed, quick send stops until you select a valid channel again. Public, hashtag, slot zero, empty and known public/derived keys are excluded. A user must still ensure their private channel uses a randomly generated secret. A reset or erase may remove this binding.

### Sending messages

Hold on MSG to open Quick Send. Tap to advance; double tap to go back. The seven defaults are: Roger that; Negative; All OK; On my way; I'm safe; Need pickup; Help!. Change channel and Back follow the message list. Hold to select a message, check the destination, then hold to confirm (Help! requires an additional hold). Tap/double tap to cancel a confirmation. Confirmations expire after 12 seconds; waking a sleeping screen cannot send. Incoming messages cancel the quick-send dialog. After a successful submission a five-second cooldown prevents rapid repeat submissions; there is no automatic retransmission. A long press within the first eight seconds of boot retains stock rescue behavior. The received message preview on MSG is shortened to make room for the quick-send hint; automatic full preview behavior remains unchanged.

`Message queued` means the stock MeshCore API accepted the packet locally, **not** that another device received it. Group messages have no end-to-end delivery confirmation. Do not use this experimental build as a substitute for dependable emergency communication.

### v0.2 test checklist before release

- Host tests: from the root, run the renderer command above and `c++ -std=c++11 -I src/helpers/ui/companion-new tests/pipcore_quick_test.cpp -o /tmp/pipcore-quick && /tmp/pipcore-quick`.
- Build the ESP32 target. Verify normal boot, app pairing and send/receive as for v0.1.
- With no private channel, MSG must not transmit. Create/import a private channel with the app; bind and reboot to confirm persistence. Ensure Public or hashtag channels do not appear in the selector.
- From a spare board, send each canned message with the phone disconnected. Confirm receipt on a standard MeshCore peer sharing the private key; verify other peers cannot decode. Check if app conversation history displays on-device sends; the protocol send path queues radio packets directly, so local app conversation history is not guaranteed.
- Cancel, let confirmation expire, sleep/wake mid-confirm, and receive a message during confirmation; no unexpected transmission. Help! must need extra confirmation. Change/reorder/delete the selected channel in the app; a changed name/key must not silently send elsewhere.
- Connect to 2.4 GHz Wi-Fi, compare NET IP and signal with the router/app, then disconnect and verify normal LoRa/BT operation. Check stock UI is still accessible via long press on SYS.

### First-time Bluetooth pairing

After the splash, a device with Bluetooth enabled, a valid pairing PIN and no stored Bluetooth bonds displays the actual six-digit MeshCore PIN in large type. Open the standard MeshCore app, connect and enter that PIN. The confirmation is shown for two seconds after Bluetooth authentication, then STAT is shown. Wi-Fi/USB connections do not count as Bluetooth authentication. No PIN is generated or persisted by PipCore; it uses the active MeshCore PIN and the ESP32 Bluetooth stack's bond storage.

Tap PRG to skip to STAT for this boot. Setup stays active until successful authentication or skip, but the OLED resumes its configured sleep timeout after a two-minute initial display window to limit burn-in and battery drain. Tap to wake it; the setup page remains available. Normal incoming message previews retain priority. On a subsequent boot an existing Bluetooth bond suppresses setup; Bluetooth disconnection does not bring it back. An ordinary firmware upload may preserve old bonds. If the phone forgets the device, or a different phone needs to pair, the active PIN remains available on SYS while BLE is enabled and disconnected, even if a Wi-Fi client is connected. Clearing existing bonds makes setup appear on the next boot. The boot rescue long press is unchanged.

Hardware validation: test clean unbonded boot, correct/incorrect PIN, successful authentication, disconnect, power cycle with a stored bond, skip and re-enter after reboot, Wi-Fi-only connection, incoming message preview during setup, and OLED sleep/wake. Host tests cover layout and state transitions, not actual ESP32 Bluetooth bonding.

### On-device incoming message notification

The onboard white GPIO35 LED is shared with the stock LoRa TX indicator. PipCore double-flashes it (two 100 ms pulses every three seconds) while an incoming text preview remains unread on the device. Each new arrival restarts the pulse. LoRa transmission retains priority (solid on); the notification resumes after transmission. No other components are required. The LED logic runs without blocking delays, even with the OLED asleep.

Direct and channel text messages (including Public if enabled) wake the OLED and open the existing incoming preview, including when the phone is connected. Tap PRG to acknowledge the current preview and advance to the next older unread preview; hold to acknowledge all locally. The first tap on a sleeping screen only wakes the screen. The LED stops when the local unread previews are acknowledged. Phone/app sync no longer dismisses the on-device preview or clears its indicator. These are local, RAM-only notifications (up to 32 unread previews), not delivery receipts or persistent message storage. Acknowledging locally does not delete the phone app's messages or alter MeshCore's offline queue. Reboot clears the local previews. Boot rescue remains unchanged.

Hardware test: with BLE connected and disconnected, send a direct and a private-channel message from another node; verify immediate OLED preview and repeated double-flash, including after OLED sleep. Test multiple messages, tap/hold acknowledgement, app sync before local acknowledgement, and simultaneous LoRa transmission. Check actual LED visibility and runtime on battery.
