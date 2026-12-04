#!/bin/sh
# Renders all screens on the PC. Needs g++ and the LVGL sources that
# PlatformIO downloads (run `pio run` once first).
set -e
cd "$(dirname "$0")/.."
LVGL=${LVGL:-.pio/libdeps/esp32s3/lvgl}
B=sim/build
mkdir -p "$B" sim/out
if [ ! -f "$B/liblvgl.a" ]; then
  find "$LVGL/src" -name '*.c' > "$B/lvgl.txt"
  i=0
  while read -r f; do
    i=$((i + 1))
    gcc -c -O1 -w -DSLOTCAR_SIM -DLV_CONF_INCLUDE_SIMPLE -Iinclude -I"$LVGL" "$f" -o "$B/lv_$i.o" &
    [ $((i % 16)) -eq 0 ] && wait
  done < "$B/lvgl.txt"
  wait
  ar rcs "$B/liblvgl.a" "$B"/lv_*.o
  rm -f "$B"/lv_*.o
fi
for f in lib/ui/fonts/*.c; do
  gcc -c -O1 -DSLOTCAR_SIM -DLV_CONF_INCLUDE_SIMPLE -Iinclude -I"$LVGL" "$f" -o "$B/$(basename "$f").o"
done
g++ -std=gnu++17 -O1 -Wall -Wextra -DSLOTCAR_SIM -DLV_CONF_INCLUDE_SIMPLE -Iinclude -I"$LVGL" -Ilib/core -Ilib/ui \
  sim/main.cpp lib/core/*.cpp lib/ui/*.cpp "$B"/font_ui_*.o "$B/liblvgl.a" -o "$B/sim"
"$B/sim" de
"$B/sim" en
"$B/sim" ko
python3 - <<'PY' || echo "Pillow missing: PPM files kept"
import glob, os
from PIL import Image
for p in glob.glob("sim/out/*.ppm"):
    Image.open(p).save(p[:-4] + ".png")
    os.remove(p)
PY
