"""Подтягивает OTA_PASS из локального include/Secrets.h во флаги espota.

Пароль никогда не хранится в platformio.ini, не попадает в git и не выводится в лог.
"""

Import("env")  # type: ignore[name-defined]  # noqa: F821

import os
import re


def _load_ota_password(project_dir: str) -> str:
    secrets_path = os.path.join(project_dir, "include", "Secrets.h")
    if not os.path.isfile(secrets_path):
        return ""
    with open(secrets_path, "r", encoding="utf-8") as fh:
        content = fh.read()
    match = re.search(r'^\s*#define\s+OTA_PASS\s+"([^"]*)"', content, re.MULTILINE)
    return match.group(1) if match else ""


_password = _load_ota_password(env.subst("$PROJECT_DIR"))  # noqa: F821
if _password:
    env.Append(UPLOAD_FLAGS=[f"--auth={_password}"])  # noqa: F821
