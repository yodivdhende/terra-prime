# Local server, broker and player cards

How to get the stack running on the venue's network, and how a player's SD card is made, replaced
and revoked.

The transport itself — the topic tree, the payloads, the bridge — is described in
[`CYD_DESIGN.md`](./CYD_DESIGN.md) §3.

---

## The idea

**The SD card is the player; the CYD is interchangeable.** WiFi, server address, identity,
credentials, icons and the offline cache are all on the card, and nothing is stored in the CYD.

- A CYD fails: power it off, move the card to another CYD, power that on.
- A card fails: download that player's card again and write it to a new SD card.

Everything runs on one server on the local network through `compose.yml`. No internet needed.

| Piece | Talks to |
|---|---|
| Broker (Mosquitto, `mqtt/`) | everything below |
| Site bridge, inside the `sveltekit` service | broker, over the compose network |
| Dashboard, a browser on `manage/devices` | the **site**, over SSE — never the broker |
| Props (AguesGuard, Game, light rig) | site and broker, at the server's address |

---

## Once per venue: the server

1. Give the server a **fixed address** on the venue network: a static IP or a DHCP reservation. It
   is written on every card.
2. Copy `config/venue.example.json` to `config/venue.json` and fill it in:

   ```json
   {
     "wifi": { "ssid": "...", "password": "..." },
     "server": { "host": "192.168.1.10", "httpPort": 5173, "mqttPort": 1883 },
     "cardSecret": "output of: openssl rand -hex 32"
   }
   ```

   The CYD's radio is 2.4 GHz only, so the WiFi has to be too. The file is read each time cards are
   made; editing it needs no restart.
3. Copy `.env.example` to `.env` and set the two passwords. Without it the broker runs on the
   throwaway development ones.
4. `docker compose up -d --build`
5. If props were registered before, press **sync broker logins** on `manage/devices`.

Ports 5173 and 1883 must be reachable from the WiFi: check the server's firewall, and that the access
point does not isolate its clients.

**Back up `cardSecret`.** Every card's password is derived from it, so losing or changing it means
re-making every card.

| Changed | Then |
|---|---|
| WiFi or server address | create the cards again and rewrite `config.json` on each |
| `cardSecret` | press **sync broker logins**, then create the cards again |
| A password in `.env` | `docker compose up -d` |

---

## Once per CYD: the firmware

Every CYD gets the same firmware, spares included. From `cyd/`:

```sh
pio run --target upload
```

---

## Once per event: the cards

1. Open the event under `manage/events` and press **create player cards**. Players who have not
   chosen a character are listed and skipped.
2. Unpack the zip. It has one folder per player.
3. Copy the *contents* of a player's folder to the root of a FAT-formatted SD card.
4. Put the card in any CYD and power it on.

A player keeps the same card from event to event: making cards for an event points each one at the
character version played there. A card whose WiFi and server have not changed needs no rewriting. Do
this for the event you are about to run, because the last event you made cards for is the one that counts.

### A spare or a replacement

**download card** on the player's row gives an identical copy; its zip unpacks straight onto the card.
**download SD card** in the device's **actions** menu on `manage/devices` does the same for any
AguesGuard, without an event: it keeps the character the device is already bound to.
Do not run both copies at once. They are the same client to the broker and will keep disconnecting
each other.

### A lost card

A replacement does not disable the old card. To cut it off, delete the player's device on
`manage/devices`, then download the card again: that makes a new identity.

---

## Broker logins

The site bridge administers the broker through Mosquitto's dynamic-security plugin
(`site/realtime/broker-logins.ts`). Making a card, or changing or deleting a device, updates the
login at once, with no restart. State is kept in `dynamic-security.json` on the `mqtt-data` volume.

The bridge and light rig logins come from the environment and are rewritten at every broker start by
`mqtt/entrypoint.sh`. Device logins are carried over.

| Principal | May publish | May subscribe |
|---|---|---|
| bridge | `tp/device/+/cmd`, `tp/cue/light`, `tp/broadcast/notify`, broker administration | everything |
| light rig | — | `tp/cue/light` |
| a device | `tp/device/<its uid>/status`, plus the events its roles justify | `tp/device/<its uid>/cmd`, `tp/broadcast/notify` |

A device may **not** publish a command, on its own topic or anyone else's.

| Role | Adds |
|---|---|
| `aguesguard` | publish `tp/event/port/connected`, `port/disconnected`, `printer/connected`, `print/taken` |
| `game` | publish `tp/event/game/won` |
| `light` | subscribe `tp/cue/light` |
| `port`, `printer` | nothing: these boards have no network of their own |

To start over, run `MQTT_DYNSEC_RESET=1 docker compose up -d mqtt`, then `docker compose up -d mqtt`
again without it, and press **sync broker logins**.

Traffic is plain HTTP and MQTT. The REST API identifies a card by its UID alone, which is why UIDs
are random; treat the venue WiFi as the outer wall and keep it off the guest network.

---

## Verify

1. The site log shows `[realtime] connected to broker`.
2. Power on a CYD with a card: it shows the character, and `manage/devices` shows it online.
3. Press **send virus**. The prop switches screen.
4. Pull the power. Within the keepalive window it goes offline on the dashboard.
5. Move the card to another CYD. It comes up as the same player.

---

## Troubleshooting

**"Insert player card" on the CYD.** No readable card, or an incomplete `config.json`; the line above
says which. It keeps trying, so insert a good card. Check that the files are in the card's root, not
in a folder.

**"Is this card registered?" on the CYD.** It is on the WiFi but got no character. Either its device
was deleted, or the site is not reachable at `server.host` and `httpPort`.

**"Waiting for WiFi" on the CYD.** The network is out of reach and the card has never been online, so
it has no stored character to show. A card that has been online starts anyway.

**A device connects and is immediately dropped, over and over.** Two copies of one card are running.

**A device is online for the API but not on the dashboard.** The broker refuses its login. Press
**sync broker logins**.

**Creating cards fails with a message about `venue.json`.** The message names the missing field.

**Commands or cards fail with 502.** The site cannot reach the broker, or the broker did not answer:
check that `mqtt` is running, and rebuild it if it predates the dynamic-security plugin.

**`/api/realtime` returns 503.** The site was started without the bridge: `pnpm start` instead of
`pnpm start:realtime` or `vite dev`.
