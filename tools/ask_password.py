"""Helper for install.bat. cmd.exe cannot validate text safely on its own.

  ask_password.py --check   exit 0 if ota_password.txt holds a valid password
  ask_password.py           take the password from the variable PW (empty =
                            make a random one), write ota_password.txt
"""
import os
import re
import secrets
import string
import sys

PATTERN = r"[A-Za-z0-9._-]{8,32}"
FILE = "ota_password.txt"

if "--check" in sys.argv:
    try:
        with open(FILE, encoding="utf-8") as f:
            sys.exit(0 if re.fullmatch(PATTERN, f.read().strip()) else 1)
    except OSError:
        sys.exit(1)

password = os.environ.get("PW", "")
if not password:
    password = "".join(secrets.choice(string.ascii_letters + string.digits) for _ in range(16))
    print("Random password:", password)
if not re.fullmatch(PATTERN, password):
    sys.exit(1)
with open(FILE, "w", encoding="utf-8") as f:
    f.write(password + "\n")
print("Saved in", FILE)
