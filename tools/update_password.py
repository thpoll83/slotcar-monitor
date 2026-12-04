# PlatformIO extra script, listed twice in platformio.ini (pre and post). Reads the update password from ota_password.txt
# (written by install.sh / install.bat, not in Git) and
#   - compiles it into the firmware as OTA_PASSWORD
#   - hands it to espota for "pio run -e ota -t upload"
# Without the file the firmware accepts no updates over Wi-Fi.
import os
import re

Import("env")  # noqa: F821  (provided by PlatformIO)

path = os.path.join(env.subst("$PROJECT_DIR"), "ota_password.txt")
password = ""
if os.path.isfile(path):
    with open(path, encoding="utf-8") as f:
        password = f.read().strip()

if password and not re.fullmatch(r"[A-Za-z0-9._-]{8,32}", password):
    raise SystemExit(
        "ota_password.txt: use 8 to 32 characters from A-Z a-z 0-9 . _ -"
    )

if not password:
    if "OTA_PASSWORD_NOTED" not in env:
        print("No ota_password.txt: updates over Wi-Fi are switched off in this build.")
        env["OTA_PASSWORD_NOTED"] = True
elif "OTA_PASSWORD_SET" not in env:
    # First run (pre): the define must be in place before the sources compile.
    env.Append(CPPDEFINES=[("OTA_PASSWORD", env.StringifyMacro(password))])
    env["OTA_PASSWORD_SET"] = True
elif env.subst("$UPLOAD_PROTOCOL") == "espota":
    # Second run (post): the platform has set up the uploader by now.
    env.Append(UPLOADERFLAGS=["--auth=" + password])
