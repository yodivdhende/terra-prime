# SD card example

What a player's card looks like. **You normally never build one by hand:** press **create player
cards** on the event page and copy a player's folder onto a card. See `docs/MQTT_SETUP.md`.

The card is the player. It works in any CYD, so when one fails, power it off and move the card.

| Path | What it is |
|---|---|
| `config.json` | WiFi, server address, and this card's identity and password. Here as `config.example.json` |
| `icons/` | The expertise icons, 24x24 `LV_COLOR_FORMAT_A8`, 588 bytes each. The two here (`1.bin`, a ring and a disc) are placeholders that only prove the format |
| `cache/` | Written by the device, so the player's sheet survives losing the network |

In `config.json`, `apiUrl` needs a trailing slash and `mqtt.username` defaults to `deviceUid`.

Do not commit a real `config.json`; it holds WiFi and MQTT credentials.
