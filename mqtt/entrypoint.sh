#!/bin/sh
# Prepare mosquitto's dynamic-security state, then hand over to the broker.
#
# Every login lives in one JSON file on the data volume. The site bridge is its administrator: it
# adds and revokes device logins over MQTT while the broker runs (`site/realtime/broker-logins.ts`),
# which is what lets a freshly made player card connect without anyone touching this service.
#
# The bridge and the light rig are the two logins that come from the environment instead. They are
# rewritten on every start, so changing a password here only takes a restart; device logins already
# in the file are carried over untouched. Set MQTT_DYNSEC_RESET=1 to drop those too, then press
# "sync broker logins" on `manage/devices` to put them back.
set -eu

MQTT_PORT="${MQTT_PORT:-${PORT:-1883}}"

CONFIG_DIR=/mosquitto/config
DATA_DIR=/mosquitto/data
STATE_FILE="$DATA_DIR/dynamic-security.json"
WORK_DIR="$(mktemp -d)"

require() {
	# shellcheck disable=SC2016
	eval "value=\${$1:-}"
	if [ -z "$value" ]; then
		echo "mqtt: $1 is required" >&2
		exit 1
	fi
}

require MQTT_BRIDGE_USERNAME
require MQTT_BRIDGE_PASSWORD

# `dynsec init` is the only offline way to get a password hashed in the plugin's own format. It
# also writes the `admin` role, which covers `$CONTROL` and reading everything, but not publishing.
mosquitto_ctrl dynsec init "$WORK_DIR/bridge.json" "$MQTT_BRIDGE_USERNAME" "$MQTT_BRIDGE_PASSWORD" >/dev/null

# The site bridge. The only principal allowed to address a device or fire a cue: every command in
# the system is published by the server, on behalf of the control room or a server-side rule.
jq '
	.clients[0].textName = "site bridge"
	| .clients[0].roles += [{ rolename: "tp-bridge" }]
	| .roles += [{
		rolename: "tp-bridge",
		acls: ["tp/device/+/cmd", "tp/cue/light", "tp/broadcast/notify"]
			| map({ acltype: "publishClientSend", topic: ., allow: true })
	}]
' "$WORK_DIR/bridge.json" > "$WORK_DIR/base.json"

# The light rig: one subscription, nothing else. It needs to understand no part of this system
# beyond the cue payload, and the ACL is what keeps it that way.
if [ -n "${MQTT_LIGHT_USERNAME:-}" ]; then
	require MQTT_LIGHT_PASSWORD
	mosquitto_ctrl dynsec init "$WORK_DIR/light.json" "$MQTT_LIGHT_USERNAME" "$MQTT_LIGHT_PASSWORD" >/dev/null
	jq --slurpfile light "$WORK_DIR/light.json" '
		.clients += [$light[0].clients[0] | .textName = "light rig" | .roles = [{ rolename: "tp-light" }]]
		| .roles += [{
			rolename: "tp-light",
			acls: [{ acltype: "subscribeLiteral", topic: "tp/cue/light", allow: true }]
		}]
	' "$WORK_DIR/base.json" > "$WORK_DIR/with-light.json"
	mv "$WORK_DIR/with-light.json" "$WORK_DIR/base.json"
fi

# Carry over what the bridge put there: a device's role is `device:<uid>` and is its login's only
# role. Anything else in the old file came from this script and was just rebuilt.
if [ -s "$STATE_FILE" ] && [ "${MQTT_DYNSEC_RESET:-0}" != "1" ]; then
	jq --slurpfile old "$STATE_FILE" '
		def is_device: startswith("device:");
		.clients += [$old[0].clients[]? | select(any(.roles[]?; .rolename | is_device))]
		| .roles += [$old[0].roles[]? | select(.rolename | is_device)]
	' "$WORK_DIR/base.json" > "$WORK_DIR/state.json"
else
	mv "$WORK_DIR/base.json" "$WORK_DIR/state.json"
fi

cp "$WORK_DIR/state.json" "$STATE_FILE"
rm -r "$WORK_DIR"

sed "s/__MQTT_PORT__/$MQTT_PORT/" "$CONFIG_DIR/mosquitto.conf.template" > "$CONFIG_DIR/mosquitto.conf"

# The broker drops to the `mosquitto` user, and the plugin rewrites the file whenever a login
# changes, so that user has to own it.
chown -R mosquitto:mosquitto "$DATA_DIR"
chmod 600 "$STATE_FILE"

echo "mqtt: listening on $MQTT_PORT with $(jq '.clients | length' "$STATE_FILE") logins"
exec mosquitto -c "$CONFIG_DIR/mosquitto.conf"
