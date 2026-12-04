# PlatformIO extra script, listed twice in platformio.ini (pre and post). Reads the update password from ota_password.txt
# (written by install.sh / install.bat, not in Git) and
#   - compiles it into the firmware as OTA_PASSWORD
#   - hands it to espota for "pio run -e ota -t upload"
# Without the file the firmware accepts no updates over Wi-Fi.
import os
import re

Import("env")  # noqa: F821  (provided by PlatformIO)

PATTERN = r"[A-Za-z0-9._-]{8,32}"

if "OTA_PASSWORD_VALUE" not in env:
    # First run (pre). Read the file once, so that the firmware and the
    # uploader get the same password even if the file changes during the build.
    path = os.path.join(env.subst("$PROJECT_DIR"), "ota_password.txt")
    password = ""
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as f:
            password = f.read().strip()
    if password and not re.fullmatch(PATTERN, password):
        raise SystemExit("ota_password.txt: use 8 to 32 characters from A-Z a-z 0-9 . _ -")
    env["OTA_PASSWORD_VALUE"] = password
    if password:
        # The define must be in place before the sources compile.
        env.Append(CPPDEFINES=[("OTA_PASSWORD", env.StringifyMacro(password))])
    else:
        print("No ota_password.txt: updates over Wi-Fi are switched off in this build.")
elif env["OTA_PASSWORD_VALUE"] and env.subst("$UPLOAD_PROTOCOL") == "espota":
    # Second run (post): the platform has set up the uploader by now.
    env.Append(UPLOADERFLAGS=["--auth=" + env["OTA_PASSWORD_VALUE"]])
