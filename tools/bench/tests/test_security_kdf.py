"""Exercise firmware KDF policy with deterministic backend results on the host."""
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
SOURCE = (ROOT / "components/device_security/device_security.c").read_text(encoding="utf8")


class SecurityKdfTests(unittest.TestCase):
    def test_credential_paths(self):
        self.assertIn("PSA_KEY_DERIVATION_INPUT_COST, rounds", SOURCE)
        self.assertIn("hash_password(pass,a.salt,a.hash)", SOURCE)
        self.assertIn("hash_password(pass,a.salt,digest)", SOURCE)
        self.assertIn("bool good=hash_ok &&", SOURCE)
        self.assertRegex(SOURCE, r"if\(!good\).*return ESP_FAIL;.*\s+ready=true;")

    def test_kdf_policy(self):
        gcc = os.getenv("ADSBIN_HOST_CC") or shutil.which("gcc")
        if not gcc and Path("C:/msys64/ucrt64/bin/gcc.exe").exists():
            gcc = "C:/msys64/ucrt64/bin/gcc.exe"
        if not gcc:
            self.skipTest("Native GCC unavailable")

        # Compile the actual wrappers and comparison, substituting only the PSA adapter.
        vector = hashlib.pbkdf2_hmac("sha256", b"self-test", bytes(16), 2)
        program = """
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
"""
        program += re.search(r"#define PBKDF_ROUNDS .*", SOURCE)[0] + "\n"
        program += SOURCE[SOURCE.index("static void wipe"):SOURCE.index("static bool derive_pbkdf2")]
        program += "static uint8_t answer[32]={" + ",".join(map(str, vector)) + "};\n"
        program += """
static bool success = true;
static bool derive_pbkdf2(const char *pass, const uint8_t *salt, uint32_t cost, uint8_t *out) {
    if (strcmp(pass, "self-test") == 0) {
        assert(cost == 2 && !memcmp(salt, (uint8_t[16]){0}, 16));
    } else {
        assert(cost == 200000);
    }
    memcpy(out, answer, 32);
    return success;
}
"""
        program += SOURCE[SOURCE.index("static bool hash_password"):SOURCE.index("static esp_err_t crypt")]
        program += """
int main(void) {
    uint8_t salt[16]={0}, digest[32];
    assert(hash_password("fixture", salt, digest));
    assert(pbkdf2_self_test());
    for (unsigned i=0; i<32; ++i) {
        answer[i] ^= 1;
        assert(!pbkdf2_self_test());
        answer[i] ^= 1;
    }
    success = false;
    assert(!pbkdf2_self_test());
    assert(!hash_password("fixture", salt, digest));
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "kdf.exe"
            env = os.environ.copy()
            env["PATH"] = str(Path(gcc).parent) + os.pathsep + env["PATH"]
            subprocess.run([gcc, "-std=c11", "-x", "c", "-", "-o", str(exe)],
                           input=program, text=True, check=True, env=env)
            subprocess.run([str(exe)], check=True, env=env)
