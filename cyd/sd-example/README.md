# SD card example

Copy the contents of this folder onto the root of a FAT-formatted SD card, then:

1. Rename `config.example.json` to `config.json` and fill in your values. `apiUrl` needs a trailing slash.
   `mqtt.username` can be left out; it defaults to `deviceUid`. Issue broker credentials with
   `pnpm mqtt:credentials` in `site/`.
2. Register `deviceUid` under `manage/devices` on the site and attach the AguesGuard role.
3. Replace `icons/` with the real pack: **icon pack for AguesGuard** in `manage/expertise`.
   The two `.bin` files here (`1.bin`, a ring and a disc) are placeholders that only prove the format:
   24x24 `LV_COLOR_FORMAT_A8`, 588 bytes.
4. `cache/` is written by the device. It is only here to show where it lives.

Do not commit a real `config.json`; it holds WiFi and MQTT credentials.
