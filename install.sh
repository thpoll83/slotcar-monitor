#!/usr/bin/env bash
# Builds the firmware and flashes it to the board over USB.
#
#   ./install.sh                  build and flash, port found automatically
#   ./install.sh /dev/ttyACM0     build and flash through this port
#   ./install.sh --ota            flash over Wi-Fi to slotcar.local
#   ./install.sh --build-only     build without flashing
#   ./install.sh --password       choose a new update password, then flash over USB
#
# The first run asks for an update password and stores it in ota_password.txt.
# The board asks for it before it accepts new firmware over Wi-Fi.
#
# PlatformIO goes into .venv inside this folder. Nothing is installed system-wide.
set -euo pipefail
cd "$(dirname "$0")"

ENV_NAME=esp32s3
TARGET=(-t upload)
PORT=()
case "${1:-}" in
  --build-only) TARGET=() ;;
  --ota) ENV_NAME=ota ;;
  --password) rm -f ota_password.txt ;;
  -h|--help) sed -n '2,13p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
  "") ;;
  *) PORT=(--upload-port "$1") ;;
esac

PY=$(command -v python3 || command -v python || true)
if [ -z "$PY" ] || ! "$PY" -c 'import sys; sys.exit(sys.version_info < (3, 8))' 2>/dev/null; then
  echo "Python 3.8 or newer is missing. Install it from https://www.python.org/downloads/ and run this script again." >&2
  exit 1
fi

if [ ! -x .venv/bin/pio ]; then
  echo "Installing PlatformIO into .venv ..."
  if ! "$PY" -m venv .venv; then
    echo "Could not create .venv. On Debian/Ubuntu run: sudo apt install python3-venv" >&2
    exit 1
  fi
  .venv/bin/python -m pip install --quiet --upgrade pip platformio
fi

if [ ! -s ota_password.txt ]; then
  if [ "$ENV_NAME" = ota ]; then
    echo "ota_password.txt is missing. Flash once over USB first: ./install.sh" >&2
    exit 1
  elif [ -t 0 ]; then
    echo
    echo "Choose a password for firmware updates over Wi-Fi."
    echo "8 to 32 characters from A-Z a-z 0-9 . _ -   (you can read it later in ota_password.txt)"
    while :; do
      printf "Update password: "
      IFS= read -r PW
      if printf '%s' "$PW" | grep -Eq '^[A-Za-z0-9._-]{8,32}$'; then break; fi
      echo "Not accepted. Use 8 to 32 characters from A-Z a-z 0-9 . _ -"
    done
    (umask 077; printf '%s\n' "$PW" > ota_password.txt)
    echo "Saved in ota_password.txt."
  else
    echo "No ota_password.txt and no terminal to ask: this build accepts no updates over Wi-Fi."
  fi
fi

if [ ${#TARGET[@]} -gt 0 ] && [ "$ENV_NAME" = esp32s3 ]; then
  echo "Connect the board with a USB-C data cable now."
  if [ "$(uname)" = Linux ] && ! id -nG | grep -qwE 'dialout|uucp|root'; then
    echo "Note: your user is not in the dialout group. If the upload fails with"
    echo "'permission denied', run: sudo usermod -aG dialout \$USER   then log in again."
  fi
fi

echo "The first build downloads the ESP32 toolchain (about 1 GB) and takes several minutes."
if .venv/bin/pio run -e "$ENV_NAME" "${TARGET[@]}" "${PORT[@]}"; then
  [ ${#TARGET[@]} -gt 0 ] && echo "Done. The board restarts and shows the home screen."
  exit 0
fi

cat >&2 <<'MSG'

Upload failed. Put the board into download mode and run the script again:
  1. Hold the BOOT button.
  2. Press and release RESET.
  3. Release BOOT.
After the upload, press RESET once to start the firmware.
MSG
exit 1
