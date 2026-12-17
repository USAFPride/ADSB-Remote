"""Compile actual login, account verification and forwarding paths against host adapters."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
NATIVE = ROOT / "tools/bench/native"


def section(text, start, end):
    first = text.index(start)
    return text[first:text.index(end, first)]


class LoginIsolationTests(unittest.TestCase):
    def test_login_contention(self):
        gcc = os.getenv("ADSBIN_HOST_CC") or shutil.which("gcc")
        if not gcc and Path("C:/msys64/ucrt64/bin/gcc.exe").exists():
            gcc = "C:/msys64/ucrt64/bin/gcc.exe"
        self.assertTrue(gcc, "Set ADSBIN_HOST_CC to a native GCC")
        auth = (ROOT / "components/web_ui/web_auth.c").read_text(encoding="utf8")
        sec = (ROOT / "components/device_security/device_security.c").read_text(encoding="utf8")
        beast = (ROOT / "components/remote_beast/remote_beast.c").read_text(encoding="utf8")
        pieces = [
            section(sec, "static void wipe(", "static bool derive_pbkdf2"),
            section(sec, "bool device_security_valid_password(", "esp_err_t device_security_set_password("),
            section(sec, "bool device_security_check_password(", "/* A separate random"),
            section(beast, "void remote_beast_offer(", "#else"),
            section(auth, "#define SESSION_SECONDS", "/* HTTPD may accept"),
            section(auth, "static void wipe_bytes(", "static void wipe_json("),
            section(auth, "static bool account_operation(", "static esp_err_t setup("),
            section(auth, "static void fail_login(", "static esp_err_t logout("),
        ]
        self.assertIn("if(login_busy())", section(auth, "static esp_err_t change(", "esp_err_t web_auth_register"))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            (path / "production_login.inc").write_text("\n".join(pieces), encoding="utf8")
            exe = path / "login.exe"
            env = os.environ.copy()
            env["PATH"] = str(Path(gcc).parent) + os.pathsep + env["PATH"]
            subprocess.run([gcc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-pthread",
                            "-I", tmp, str(NATIVE / "login_host.c"), "-o", str(exe)],
                           check=True, env=env)
            subprocess.run([str(exe)], check=True, env=env, timeout=15)
