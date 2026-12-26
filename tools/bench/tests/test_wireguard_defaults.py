"""Regression checks for compile-time WireGuard defaults and runtime gating."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[3]


class WireGuardDefaultTests(unittest.TestCase):
    def test_clean_defaults_and_kconfig_enable_wireguard_support(self):
        defaults = (ROOT / "sdkconfig.defaults").read_text()
        kconfig = (ROOT / "main/Kconfig.projbuild").read_text()
        self.assertRegex(defaults, r"(?m)^CONFIG_ADSBIN_REMOTE_WIREGUARD=y$")
        block = re.search(
            r"config ADSBIN_REMOTE_WIREGUARD(?P<body>.*?)(?=\n    config |\nendmenu)",
            kconfig,
            re.S,
        )
        self.assertIsNotNone(block)
        self.assertRegex(block.group("body"), r"(?m)^\s*default y$")

    def test_ci_profiles_keep_intentional_wireguard_split(self):
        lan = (ROOT / "tools/validation/sdkconfig.lan.defaults").read_text()
        vpn = (ROOT / "tools/validation/sdkconfig.vpn.defaults").read_text()
        maintenance = (ROOT / "tools/validation/sdkconfig.maintenance.defaults").read_text()
        workflow = (ROOT / ".github/workflows/remote-build.yml").read_text()
        self.assertIn("# CONFIG_ADSBIN_REMOTE_WIREGUARD is not set", lan)
        self.assertRegex(vpn, r"(?m)^CONFIG_ADSBIN_REMOTE_WIREGUARD=y$")
        self.assertIn("CONFIG_ADSBIN_WG_REMOTE_WEB=y", maintenance)
        self.assertIn("mode: [standard, lan, vpn, maintenance]", workflow)

    def test_runtime_activation_still_requires_saved_enable_and_valid_config(self):
        source = (ROOT / "components/remote_beast/remote_wireguard.c").read_text()
        start = source.split("esp_err_t remote_wireguard_start(void)", 1)[1].split("\n#else", 1)[0]
        self.assertIn("load_enabled(&enabled)", start)
        self.assertIn("if (!enabled) { s_wg_boot_mark=0; return ESP_OK; }", start)
        self.assertIn("wireguard_settings_load(&s_settings)", start)
        self.assertIn("load_destination()", start)


if __name__ == "__main__":
    unittest.main()
