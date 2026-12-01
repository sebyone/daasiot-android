<!-- daas © 2019–2026 Sebyone Srl -->
<!-- Contributors: Lorenzo Grillo -->

# tc-ble — BLE driver between two nodes

Two nodes with the BLE driver of the drivers_kit: two Android devices with `examples/simple_node` (or an app on the
AAR), or a device and an ESP32-C6 with daasiot-esp32 / a Mac with daasiot-macos. The app has the runtime permissions
`BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT`, `BLUETOOTH_ADVERTISE`, granted before `DaasNode.create()`; Bluetooth is on.
The emulator has no BLE: use real devices.

| Case | Steps | Expected |
|---|---|---|
| TC-BLE-01 | node A `Config.driver(Link.BLE, "00000001")`, node B `"00000002"`, each maps the other | `availableDrivers()` lists `BLE`; logcat (tag `libdaas`, `redirectLogsToLogcat()`) shows the driver started |
| TC-BLE-02 | A pushes a text DDO to B, then B to A | both received (`onDdoReceived`, `pull`), in order |
| TC-BLE-03 | discovery on `Link.BLE` from A | B discovered with its SID |
| TC-BLE-04 | B stops (`close()`), then restarts | A reports the link lost, then the exchange resumes |
| TC-BLE-05 | A restarts the app: the node is restored from `filesDir/daas` | the BLE driver gets the local SID again, TC-BLE-02 passes |
| TC-BLE-06 | the permissions denied, then granted | no crash; BLE works only after the grant |
| TC-BLE-07 | an armeabi-v7a device (or the AAR forced to it) | as TC-BLE-02 |
