#!/bin/sh
# Builds the firmware and sends it to the garland over Wi-Fi.
#   tools/update.sh [address]     the default address is girlyanda.local
set -e
cd "$(dirname "$0")/.."
GARLAND=${1:-girlyanda.local}
PIO=$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")
"$PIO" run
FILE=.pio/build/nodemcuv2/firmware.bin
trap 'stty echo' EXIT  # also after Ctrl+C
stty -echo
printf 'Password for updates (set on the garland page): '
read -r PASSWORD
stty echo; echo
# The password goes through a pipe, not through the list of running commands.
printf 'header = "X-Password: %s"\n' "$(printf %s "$PASSWORD" | sed 's/[\\"]/\\&/g')" |
  curl --fail-with-body -K - -H "X-Size: $(wc -c < "$FILE" | tr -d ' ')" -F "firmware=@$FILE" \
    --progress-bar "http://$GARLAND/api/update" && echo "Done, the garland is restarting."
