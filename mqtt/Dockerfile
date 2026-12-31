# The MQTT broker, one service of the local stack in `compose.yml`.
#
# Mosquitto with its dynamic-security plugin: the site bridge administers the logins over MQTT, so
# a new player card works at once and nothing in this image needs to call back into the site to
# decide who may publish what.
FROM eclipse-mosquitto:2

# `jq` merges the environment's logins into the plugin's state file in `entrypoint.sh`.
RUN apk add --no-cache jq

COPY mosquitto.conf /mosquitto/config/mosquitto.conf.template
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

# Root, because the entrypoint writes into /mosquitto/config and takes ownership of the data volume
# before starting; mosquitto drops to its own user by itself.
USER root

EXPOSE 1883
ENTRYPOINT ["/entrypoint.sh"]
