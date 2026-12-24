#!/bin/sh
# Builds the firmware and sends it to the garland over Wi-Fi.
#   tools/update.sh [address]     the default address is girlyanda.local
# On a Mac the password is asked for once and then kept in the Keychain as "garland-update".
# To forget it: security delete-generic-password -s garland-update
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

# The password goes through pipes, never through the list of running commands.
kept() { security find-generic-password -a "$BOARD" -s garland-update -w 2>/dev/null; }
keep() {
  command -v security >/dev/null || return 0
  printf 'add-generic-password -U -a %s -s garland-update -X %s\n' "$BOARD" "$(printf %s "$PASSWORD" | xxd -p | tr -d '\n')" |
    security -i >/dev/null 2>&1 && echo "The password is in the Keychain now, next time nobody will ask."
}
ask() {
  [ -t 0 ] || { echo "No password in the Keychain yet: run this once in a terminal."; exit 1; }
  trap 'stty echo' EXIT  # also after Ctrl+C
  stty -echo
  printf 'Password for updates (set on the garland page): '
  read -r PASSWORD
  stty echo; echo
}
upload() {
  ANSWER=$(printf 'header = "X-Password: %s"\n' "$(printf %s "$PASSWORD" | sed 's/[\\"]/\\&/g')" |
    curl --fail-with-body -K - -H "X-Size: $(wc -c < "$FILE" | tr -d ' ')" -F "firmware=@$FILE" \
      --progress-bar "http://$GARLAND/api/update")
}

if PASSWORD=$(kept); then FROM=keychain; else FROM=; ask; fi
for TRY in 1 2 3; do
  if upload; then
    echo "Done, the garland is restarting."
    [ "$FROM" ] || keep || true
    exit 0
  fi
  case $ANSWER in *'"password"'*) ;; *) echo "The garland did not take it: ${ANSWER:-no answer}"; exit 1 ;; esac
  [ "$TRY" = 3 ] && break
  if [ "$FROM" ]; then echo "The password in the Keychain is no longer right."; else echo "Wrong password, once more."; fi
  FROM=
  sleep 3  # after a wrong one the garland takes none for that long
  ask
done
echo "Wrong password. A new one can be set on the garland page: Settings, Backup, updates and Wi-Fi."
exit 1
