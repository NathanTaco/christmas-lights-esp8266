#!/bin/sh
# Builds the firmware and sends it to the garland over Wi-Fi.
#   tools/update.sh [address]     the default address is girlyanda.local
set -e
cd "$(dirname "$0")/.."
GARLAND=${1:-girlyanda.local}
PIO=$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")
# The garland says itself which board it runs on, whatever default_envs is set to.
STATE=$(curl -sf --max-time 10 "http://$GARLAND/api/state") || { echo "No answer from http://$GARLAND"; exit 1; }
BOARD=$(printf %s "$STATE" | sed -n 's/.*"board": *"\([a-z0-9]*\)".*/\1/p')
BOARD=${BOARD:-esp8266}  # versions before 2.4 knew no other board
echo "Building for $BOARD"
"$PIO" run -e "$BOARD"
FILE=.pio/build/$BOARD/firmware.bin
trap 'stty echo' EXIT  # also after Ctrl+C
stty -echo
printf 'Password for updates (set on the garland page): '
read -r PASSWORD
stty echo; echo
# The password goes through a pipe, not through the list of running commands.
printf 'header = "X-Password: %s"\n' "$(printf %s "$PASSWORD" | sed 's/[\\"]/\\&/g')" |
  curl --fail-with-body -K - -H "X-Size: $(wc -c < "$FILE" | tr -d ' ')" -F "firmware=@$FILE" \
    --progress-bar "http://$GARLAND/api/update" && echo "Done, the garland is restarting."
