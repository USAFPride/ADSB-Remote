"""Run production logging and bounded request handling against host stubs."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
COMMON = ROOT / "components/common"
WEB = ROOT / "components/web_ui"


class ProductionTests(unittest.TestCase):
    def test_logging_and_requests(self):
        gcc = os.getenv("ADSBIN_HOST_CC") or shutil.which("gcc")
        if not gcc and Path("C:/msys64/ucrt64/bin/gcc.exe").exists():
            gcc = "C:/msys64/ucrt64/bin/gcc.exe"
        self.assertTrue(gcc, "Set ADSBIN_HOST_CC to a native GCC")
        source = (WEB / "web_ui.c").read_text(encoding="utf8")
        handler = source[source.index("static esp_err_t logging_post"):
                         source.index("static esp_err_t diagnostics_get")]
        code = r"""
#include "adsbin_logging.h"
#include "web_request.h"
#include <assert.h>
typedef int esp_err_t;
typedef struct { size_t content_len, offset; const char *body; bool authorized; } httpd_req_t;
#define ESP_OK 0
#define HTTPD_400_BAD_REQUEST 400
#define ESP_LOGI(...) ((void)0)
#define httpd_resp_set_type(...) ((void)0)
#define httpd_resp_set_hdr(...) ((void)0)
#define httpd_resp_sendstr(...) 200
#define httpd_resp_send_err(req,status,msg) (status)
static bool web_auth_require(httpd_req_t *r) { return r->authorized; }
static int httpd_req_recv(httpd_req_t *r, char *buf, size_t remaining) {
    assert(remaining && r->authorized);
    if (!r->body) return -1;
    *buf = r->body[r->offset++];
    return 1;
}
""" + handler + r"""
#define SEND(s) logging_post(&(httpd_req_t){sizeof(s)-1,0,s,true})
#define FLAT(s) web_flat_body(s,sizeof(s)-1)
int main(void) {
    assert(adsbin_log_mode()==ADSBIN_LOG_NORMAL);
    assert(logging_post(&(httpd_req_t){7,0,"\"Debug\"",false})==ESP_OK);
    assert(!strcmp(adsbin_log_name(),"Normal"));
    assert(SEND("\"Detailed\"")==200 && adsbin_log_mode()==ADSBIN_LOG_DETAILED);
    assert(SEND("\"Debug\"")==200 && adsbin_log_mode()==ADSBIN_LOG_DEBUG);
    assert(SEND("\"debug\"")==400);
    assert(SEND("\"Normal\0\"")==400);
    assert(SEND("\"Normal\"x")==400);
    assert(SEND("{}")==400 && SEND("")==400);
    assert(SEND("\"Detailed\" ")==400);
    assert(logging_post(&(httpd_req_t){8,0,NULL,true})==400);
    assert(!strcmp(adsbin_log_name(),"Debug"));
    assert(SEND("\"Normal\"")==200 && adsbin_log_mode()==ADSBIN_LOG_NORMAL);
    assert(FLAT("{\"v\":\"[{}]\\\"\\\\u0000\"}"));
    assert(!FLAT("{\"v\":\"\\u0000\"}"));
    assert(!FLAT("{}\0"));
    assert(!FLAT("{\"v\":{}}"));
    assert(!FLAT("{\"v\":[]}"));
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "production.exe"
            env = os.environ.copy()
            env["PATH"] = str(Path(gcc).parent) + os.pathsep + env["PATH"]
            subprocess.run([gcc, "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-I", str(COMMON / "include"), "-I", str(WEB),
                            str(COMMON / "adsbin_logging.c"), "-x", "c", "-", "-o", str(exe)],
                           check=True, input=code, text=True, env=env)
            subprocess.run([str(exe)], check=True, env=env)

    def test_log_privacy_and_access(self):
        source = (WEB / "web_ui.c").read_text(encoding="utf8")
        self.assertEqual(source.count('"logging_mode"'), 1)
        diagnostics = source[source.index("static esp_err_t diagnostics_get"):source.index("static esp_err_t reboot_post")]
        self.assertLess(diagnostics.index("web_auth_require"), diagnostics.index('"logging_mode"'))
        self.assertIn('.uri="/api/system/logging", .method=HTTP_POST, .handler=logging_post', source)
        app = (ROOT / "main/adsbin_app.c").read_text(encoding="utf8")
        self.assertIn('if (detailed) ESP_LOGI("rf_diag"', app)
        self.assertIn('if (debug) ESP_LOGI("usb_perf"', app)
        self.assertNotIn('esp_log_level_set("*"', app)
        for path in (ROOT / "components").rglob("*.c"):
            text = path.read_text(encoding="utf8")
            self.assertNotRegex(text, r"ESP_LOG[EWIDV]\([^;]*(?:\.serial\b|lat_deg|lon_deg|IPSTR|MACSTR)")
