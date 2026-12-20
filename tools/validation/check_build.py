"""Check non-secret bench build invariants; not a network/security test."""
import json
import re
import pathlib
import sys

mode, config_path, build_path = sys.argv[1:]
assert mode in ("lan", "vpn", "maintenance")
config = {}
for line in pathlib.Path(config_path).read_text().splitlines():
    if line.startswith("CONFIG_") and "=" in line:
        key, value = line.split("=", 1)
        config[key] = value

expected = {
    "CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ": "400",
    "CONFIG_IDF_TARGET": '"esp32p4"',
    "CONFIG_ESP32P4_REV_MIN_FULL": "301",
    "CONFIG_ESPTOOLPY_FLASHSIZE_16MB": "y",
    "CONFIG_USB_HOST_DWC_DMA_CAP_MEMORY_IN_PSRAM": "y",
    "CONFIG_ADSBIN_WEB_HTTP_CONFIG": "y",
    "CONFIG_ADSBIN_MLAT_EXPERIMENTAL": "y",
}
for key, value in expected.items():
    assert config.get(key) == value, f"{key}: expected {value}, got {config.get(key)}"
for key in ("CONFIG_ADSBIN_REMOTE_ENABLE",
            "CONFIG_SECURE_BOOT", "CONFIG_SECURE_FLASH_ENC_ENABLED",
            "CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK"):
    assert config.get(key) != "y", f"Unexpected enabled option: {key}"
assert (config.get("CONFIG_ADSBIN_REMOTE_WIREGUARD") == "y") == (mode != "lan")
assert (config.get("CONFIG_ADSBIN_WG_REMOTE_WEB") == "y") == (mode == "maintenance")
build = pathlib.Path(build_path)
size = (build / "adsbin.bin").stat().st_size
assert 0 < size <= 0x300000, f"Application too large: {size}"
commands = json.loads((build / "compile_commands.json").read_text())
assert not any("/components/sinks/" in x["file"].replace(chr(92), "/") for x in commands), "Legacy sink source compiled"
assert not any(pathlib.Path(x["file"]).name == "web_ota.c" for x in commands)
assert any(pathlib.Path(x["file"]).name == "adsbin_logging.c" for x in commands)
mapping = (build / "adsbin.map").read_text(errors="replace")
# GNU ld lists extracted archive members before discarded sections. An IDF
# component may be resolved and compiled without contributing archive members.
archives = mapping.split("Discarded input sections", 1)[0].replace("\\", "/")
managed = set(re.findall(r"esp-idf/((?:esphome|espressif)__[^/]+)/", archives))
expected_managed = {"espressif__cjson", "espressif__esp_wifi_remote",
                    "espressif__esp_hosted", "espressif__usb"}
if mode != "lan":
    expected_managed.update({"esphome__wireguard", "esphome__libsodium"})
assert managed == expected_managed, f"Review managed archive changes: {managed ^ expected_managed}"
if mode != "lan":
    assert config.get("CONFIG_LWIP_SO_LINGER") == "y"
    assert config.get("CONFIG_LWIP_MAX_SOCKETS") == "24", "VPN bench socket capacity"
    assert config.get("CONFIG_ESP_NETIF_BRIDGE_EN") == "y", "Separate ESP-NETIF client data required"
    wg_sources = [x for x in commands if pathlib.Path(x["file"]).name in ("wireguardif.c", "wireguard.c", "esp_wireguard.c")]
    assert {pathlib.Path(x["file"]).name for x in wg_sources} >= {"wireguardif.c", "wireguard.c", "esp_wireguard.c"}, "Missing WireGuard compilation"
    assert all("CONFIG_WIREGUARD_MAX_SRC_IPS=3" in x.get("command", " ".join(x.get("arguments", []))) for x in wg_sources), "WireGuard allowed-IP capacity must be consistent"
    sources = [x for x in commands if pathlib.Path(x["file"]).name == "ip4.c"]
    assert sources, "Missing lwIP IPv4 compilation"
    assert all("ESP_IDF_LWIP_HOOK_FILENAME" in x.get("command", " ".join(x.get("arguments", []))) for x in sources), "IPv4 hook definition absent"
    for name in ("adsbin_ip4_route_src", "adsbin_ip4_input"):
        assert name in mapping, f"Missing map symbol: {name}"
print(f"{mode}: configuration checks passed; app {size} / 3145728 bytes")
