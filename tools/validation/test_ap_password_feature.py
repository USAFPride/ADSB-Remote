"""Focused source regressions for authenticated setup AP password management."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]


class ApPasswordFeatureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.auth = (ROOT / "components/web_ui/web_auth.c").read_text()
        cls.wifi = (ROOT / "components/wifi_link/wifi_link.c").read_text()
        cls.security = (ROOT / "components/device_security/device_security.c").read_text()
        cls.ui = (ROOT / "components/web_ui/index.html").read_text()

    def test_route_uses_existing_authenticated_json_gate(self):
        handler = self.auth.split("static esp_err_t ap_password(", 1)[1].split(
            "esp_err_t web_auth_register", 1
        )[0]
        self.assertGreaterEqual(handler.count("web_auth_require(r)"), 2)
        self.assertIn('"/api/security/ap-password",.method=HTTP_GET', self.auth)
        self.assertIn('"/api/security/ap-password",.method=HTTP_POST', self.auth)
        self.assertIn('"Cache-Control","no-store"', handler)

    def test_ap_secret_uses_vault_and_restores_on_boot(self):
        self.assertIn('"mlat_fb_token", "ap_pass"', self.security)
        self.assertIn('device_security_set_secret("ap_pass", password)', self.wifi)
        self.assertIn('device_security_get_secret("ap_pass", saved_password', self.wifi)
        self.assertIn('device_security_setup_ap_code(setup_code', self.wifi)
        self.assertIn("WIFI_AUTH_WPA2_PSK", self.wifi)

    def test_live_apply_changes_only_ap_interface(self):
        setter = self.wifi.split("esp_err_t wifi_link_set_ap_password(", 1)[1]
        self.assertIn("esp_wifi_set_config(WIFI_IF_AP, &cfg)", setter)
        self.assertNotIn("esp_wifi_stop(", setter)
        self.assertNotIn("esp_wifi_disconnect(", setter)
        self.assertIn("password[i] < 32", setter)
        self.assertIn("password[i] > 126", setter)

    def test_security_ui_has_manual_generate_show_copy_and_disconnect_warning(self):
        for text in (
            'id="apPasswordShow"', 'id="apPasswordCopy"',
            'id="apPasswordGenerate"', 'id="apPasswordSave"',
            "Connected AP clients will disconnect", "navigator.clipboard",
        ):
            self.assertIn(text, self.ui)


if __name__ == "__main__":
    unittest.main()
