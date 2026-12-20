"""Offline NVS compatibility and management and WireGuard routing tests with synthetic inputs."""
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
COMPONENTS = ROOT / 'components'
PREAMBLE = r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
"""

CONFIG = PREAMBLE + r"""
typedef int esp_err_t, nvs_handle_t;
typedef void *SemaphoreHandle_t;
enum { ESP_OK, ESP_ERR_NO_MEM, ESP_ERR_INVALID_ARG, ESP_ERR_NVS_NOT_FOUND };
#define xSemaphoreTake(m,t) ((void)0)
#define xSemaphoreGive(m) ((void)0)
#define xSemaphoreCreateMutex() (&s_lock)
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGI(...) ((void)0)
#define nvs_open(ns,mode,h) (assert(!strcmp(ns,"adsbin")),ESP_OK)
#define nvs_flash_init() ESP_OK
#define nvs_close(h) ((void)0)
#define nvs_commit(h) ESP_OK
static struct {char key[16]; unsigned size; unsigned char value[8];} records[6];
static unsigned count;
static int transfer(const char *key, void *ptr, unsigned size, bool write) {
    assert(size<=8 && strlen(key)<16);
    unsigned i=0;
    while(i<count && strcmp(key,records[i].key)) ++i;
    if(i==count) {
        if(!write) return ESP_ERR_NVS_NOT_FOUND;
        assert(count<6);
        ++count;
        strcpy(records[i].key,key);
        records[i].size=size;
    }
    assert(records[i].size==size);
    if(write) memcpy(records[i].value,ptr,size);
    else memcpy(ptr,records[i].value,size);
    return ESP_OK;
}
#define nvs_get_blob(h,k,p,n) transfer(k,p,*(n),false)
#define nvs_set_blob(h,k,p,n) transfer(k,(void *)(p),n,true)
#define nvs_get_i32(h,k,p) transfer(k,p,4,false)
#define nvs_get_u32 nvs_get_i32
#define nvs_get_u8(h,k,p) transfer(k,p,1,false)
#define nvs_set_i32(h,k,v) transfer(k,&(int32_t){v},4,true)
#define nvs_set_u32(h,k,v) transfer(k,&(uint32_t){v},4,true)
#define nvs_set_u8(h,k,v) transfer(k,&(uint8_t){v},1,true)
#include "adsbin_config.c"
int main(int argc,char **argv) {
    assert(argc==3);
    int step=atoi(argv[1]);
    if(step) {
        FILE *f=fopen(argv[2],"rb");
        assert(f && fread(records,sizeof(records),1,f)==1);
        fclose(f);
        count=6;
    }
    assert(config_init()==ESP_OK);
    adsbin_config_t cfg;
    assert(config_get(&cfg)==ESP_OK);
    assert(cfg.tuner_gain_tenth_db==496 && cfg.max_targets==256 && cfg.target_expiry_s==60);
    if(step) {
        assert(cfg.ref_valid && cfg.ref_lat_deg==10+step && cfg.ref_lon_deg==-20);
        assert(config_set_ref_position(95,5,true)==ESP_ERR_INVALID_ARG);
    }
    assert(config_set_ref_position(11+step,-20,true)==ESP_OK);
    assert(config_commit()==ESP_OK && count==6);
    FILE *f=fopen(argv[2],"wb");
    assert(f && fwrite(records,sizeof(records),1,f)==1);
    fclose(f);
}
"""

ROUTE = PREAMBLE + r"""
typedef int err_t;
typedef uint32_t ip4_addr_t;
struct ip_hdr { struct {uint32_t addr;} src,dest; };
struct pbuf { struct ip_hdr ip; };
struct netif { err_t (*output)(struct netif *,struct pbuf *,const ip4_addr_t *); char name[2]; };
static struct netif lan,tunnel;
static bool up,link_up;
static unsigned freed;
#define ERR_RTE -1
#define ip4_addr_get_u32(a) (*(a))
#define netif_is_up(n) up
#define netif_is_link_up(n) link_up
#define ip4_route_src_hook(s,d) (&lan)
#define pbuf_copy_partial(p,d,n,o) (memcpy(d,&(p)->ip,n),n)
#define pbuf_free(p) (++freed)
"""
CHECK = r"""
int main(void) {
    s_guard_ip=1;
    s_destination_ip=2;
    s_guard_netif=&tunnel;
    uint32_t management=3, other=4;
    assert(adsbin_ip4_route_src(&other,&s_destination_ip)==&lan);
    assert(adsbin_ip4_route_src(&s_guard_ip,&s_destination_ip)==&s_drop_netif);
    s_guard_ready=up=true;
    assert(adsbin_ip4_route_src(&s_guard_ip,&s_destination_ip)==&s_drop_netif);
    link_up=true;
    assert(adsbin_ip4_route_src(&s_guard_ip,&s_destination_ip)==&tunnel);
    assert(adsbin_ip4_route_src(&s_guard_ip,&management)==&s_drop_netif);
    s_management_ip=management;
    assert(adsbin_ip4_route_src(&s_guard_ip,&management)==&tunnel);
    assert(adsbin_ip4_route_src(&s_guard_ip,&other)==&s_drop_netif);
    struct pbuf packet={.ip={{2},{1}}};
    assert(!adsbin_ip4_input(&packet,&tunnel));
    assert(adsbin_ip4_input(&packet,&lan));
    packet.ip.src.addr=4;
    assert(adsbin_ip4_input(&packet,&tunnel));
    packet.ip.src.addr=3;
    assert(!adsbin_ip4_input(&packet,&tunnel));
    s_guard_ready=false;
    assert(adsbin_ip4_input(&packet,&tunnel) && freed==3);
    assert(adsbin_ip4_route_src(&s_guard_ip,&s_destination_ip)==&s_drop_netif);
}
"""


AUTH = PREAMBLE + r"""
typedef int esp_err_t;
enum {ESP_OK, ESP_ERR_NOT_FOUND, HTTP_GET, HTTP_POST, SESSION_SECONDS=10};
typedef struct { int method; const char *type, *site, *origin; } httpd_req_t;
typedef struct { int64_t expires; } session_t;
static session_t session;
static bool host=true, local=true, login=true, configured=true;
#define web_auth_headers(r) ((void)0)
#define request_host_valid(r) host
#define web_auth_local(r,ap) local
#define forbidden(r,m) 0
#define find_session(r) (login ? &session : NULL)
#define device_security_configured() configured
#define httpd_resp_set_status(r,s) ((void)0)
#define httpd_resp_sendstr(r,m) 0
#define esp_timer_get_time() 0
static int httpd_req_get_hdr_value_str(httpd_req_t *r,const char *key,char *out,size_t capacity) {
    const char *value=!strcmp(key,"Host") ? "example.invalid" :
        !strcmp(key,"Content-Type") ? r->type :
        !strcmp(key,"Origin") ? r->origin : r->site;
    if(!value) return ESP_ERR_NOT_FOUND;
    if(strlen(value)>=capacity) return -1;
    strcpy(out,value);
    return ESP_OK;
}
"""
AUTH_CHECK = r"""
int main(void) {
    httpd_req_t r={HTTP_POST,"application/json","same-origin","http://example.invalid"};
    assert(web_auth_require(&r) && session.expires==10000000);
    session.expires=1;
    r.type="application/octet-stream";
    assert(!web_auth_require(&r));
    r.type="application/json";
    r.origin="http://other.invalid";
    assert(!web_auth_require(&r));
    r.origin=NULL;
    r.site="cross-site";
    assert(!web_auth_require(&r));
    r.site=NULL;
    host=false;
    assert(!web_auth_require(&r));
    host=true;
    local=false;
    assert(!web_auth_require(&r));
    local=true;
    login=false;
    assert(!web_auth_require(&r));
    r.method=HTTP_GET;
    assert(!web_auth_require(&r));
    login=true;
    configured=false;
    assert(!web_auth_require(&r) && session.expires==1);
    configured=true;
    assert(web_auth_require(&r));
    r.method=HTTP_POST;
    assert(web_auth_require(&r));
}
"""


def build(folder, source, root):
    folder.mkdir()
    src = folder / 'test.c'
    src.write_text(source, encoding='utf8')
    exe = folder / 'test.exe'
    subprocess.run([os.getenv('ADSBIN_HOST_CC', 'gcc'), '-std=c11', '-O2',
                    '-I' + str(root), '-I' + str(folder.parent),
                    str(src), '-o', str(exe)], check=True)
    return exe


def main():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('--release', action='store_true', help='requires local v1.0.0 history')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for header in ('esp_err.h', 'esp_log.h', 'nvs_flash.h', 'nvs.h',
                       'freertos/FreeRTOS.h', 'freertos/semphr.h'):
            p = root / header
            p.parent.mkdir(exist_ok=True)
            p.touch()
        auth = (COMPONENTS / 'web_ui/web_auth.c').read_text(encoding='utf8')
        origin = auth[auth.index('static bool same_origin('):auth.index('static session_t *find_session')]
        require = auth[auth.index('bool web_auth_require('):auth.index('static bool public_route(')]
        subprocess.run([str(build(root / 'auth', AUTH + origin + require + AUTH_CHECK, root))], check=True)
        wg = (COMPONENTS / 'remote_beast/remote_wireguard.c').read_text(encoding='utf8')
        hooks = wg[wg.index('static uint32_t s_destination_ip;'):wg.index('static portMUX_TYPE s_route_lock')]
        subprocess.run([str(build(root / 'route', ROUTE + hooks + CHECK, root))], check=True)
        images = []
        for version in (['released', 'current'] if args.release else ['current']):
            folder = root / version
            folder.mkdir()
            for path in ('config/adsbin_config.c', 'config/include/adsbin_config.h',
                         'common/include/adsbin_err.h'):
                data = (subprocess.check_output(['git', 'show', '382ff8bd52d515e2c5f29a3bf09f5a635f98e3ab:components/' + path],
                                                cwd=ROOT) if version == 'released' else (COMPONENTS / path).read_bytes())
                (folder / Path(path).name).write_bytes(data)
            images.append(build(folder / 'app', CONFIG, root))
        for i, exe in enumerate([images[0], images[-1], images[0]]):
            subprocess.run([str(exe), str(i), str(root / 'mock.bin')], check=True)
    print('Management authentication, WireGuard route guards and configuration round trip passed', 'with v1.0.0' if args.release else '')


if __name__ == '__main__':
    main()
