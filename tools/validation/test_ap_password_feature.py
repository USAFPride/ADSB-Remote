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
        self.assertIn('err==ESP_ERR_NOT_FOUND', self.wifi)
        self.assertIn('"ADSBin!!"', self.wifi)
        self.assertIn("WIFI_AUTH_WPA2_PSK", self.wifi)

    def test_upgrade_keeps_saved_and_legacy_generated_passwords(self):
        startup = self.wifi.split('char saved_password[64]', 1)[1].split('wc.ap.authmode', 1)[0]
        self.assertLess(startup.index('if(saved_ap_password)'), startup.index('device_security_setup_ap_code'))
        self.assertLess(startup.index('device_security_setup_ap_code'), startup.index('"ADSBin!!"'))
        legacy = self.security.split('esp_err_t device_security_setup_ap_code(', 1)[1].split('static bool secret_name', 1)[0]
        self.assertIn('nvs_get_blob(n,"ap_seed"', legacy)
        self.assertNotIn('nvs_set_blob(n,"ap_seed"', legacy)
        self.assertNotIn('esp_fill_random', legacy)

    def test_factory_reset_erases_legacy_and_saved_password(self):
        reset = self.security.split('static void factory_reset(', 1)[1]
        self.assertIn('nvs_flash_erase()', reset)
        self.assertIn('"ap_pass"', self.security)
        self.assertIn('"ap_seed"', self.security)

    def test_warning_tracks_active_password_after_save_and_reload(self):
        handler = self.auth.split('static esp_err_t ap_password(', 1)[1].split('esp_err_t web_auth_register', 1)[0]
        self.assertIn('esp_wifi_get_config(WIFI_IF_AP', handler)
        self.assertEqual(handler.count('"default_password"'), 2)
        self.assertIn('strcmp(pass,"ADSBin!!")==0', handler)
        self.assertIn('strcmp(selected,"ADSBin!!")==0', handler)
        self.assertIn('id="defaultApWarning"', self.ui)
        self.assertIn('id="defaultApSecurityLink"', self.ui)
        self.assertIn("$('defaultApWarning').hidden=!d.default_password", self.ui)
        self.assertIn("$('defaultApWarning').hidden=!result.default_password", self.ui)
        self.assertIn('You can finish setup without changing it.', self.ui)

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
