/* HTTP management for trusted local networks only. No TLS: interception by
 * a local active attacker remains possible. Allow private IPv4 management across VLANs on AP/STA addresses.
 * Public IPv4 and native IPv6 are denied; VPN access requires the explicit source allowlist and IP guard. Cookies are host-only, HttpOnly, SameSite=Strict.
 * All mutating routes require JSON and same-origin browser requests. */
#include "web_auth.h"
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "device_security.h"
#include "remote_wireguard.h"
#include "wifi_link.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "lwip/inet.h"
#include "cJSON.h"
#include "web_request.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define SESSION_SECONDS 1800LL
#define SESSION_SLOTS 4
#define LOGIN_BASE_US 2000000LL
typedef struct {
    char token[65];
    int64_t expires;
    uint32_t peer;
    uint32_t local;
} session_t;
/* HTTPD dispatches these handlers on one server task. */
static session_t sessions[SESSION_SLOTS];
static unsigned invalid_attempts;
static int64_t next_login;

/* HTTPD may accept IPv4 clients on an IPv6 dual-stack socket.
 * Normalize IPv4-mapped addresses; reject native IPv6 for this test policy. */
static bool ipv4_endpoint(const struct sockaddr_storage *s,uint32_t *ip) {
    if(s->ss_family==AF_INET) {
        *ip=((const struct sockaddr_in*)s)->sin_addr.s_addr;
        return true;
    }
#if LWIP_IPV6
    if(s->ss_family==AF_INET6) {
        const struct sockaddr_in6 *a=(const struct sockaddr_in6*)s;
        const uint8_t *b=a->sin6_addr.s6_addr;
        static const uint8_t prefix[12]={0,0,0,0,0,0,0,0,0,0,255,255};
        if(memcmp(b,prefix,sizeof(prefix))==0) {
            memcpy(ip,b+12,4);
            return true;
        }
    }
#endif
    return false;
}
static bool endpoints(httpd_req_t *r,uint32_t *peer,uint32_t *local) {
    struct sockaddr_storage p={0},l={0};
    socklen_t pn=sizeof(p),ln=sizeof(l);
    int fd=httpd_req_to_sockfd(r);
    if(fd<0) { ESP_LOGW("web_auth","Invalid HTTP socket"); return false; }
    if(getpeername(fd,(struct sockaddr*)&p,&pn)!=0) {
        ESP_LOGW("web_auth","getpeername failed errno=%d",errno); return false;
    }
    if(getsockname(fd,(struct sockaddr*)&l,&ln)!=0) {
        ESP_LOGW("web_auth","getsockname failed errno=%d",errno); return false;
    }
    if(!ipv4_endpoint(&p,peer) || !ipv4_endpoint(&l,local)) {
        ESP_LOGW("web_auth","Rejected socket families peer=%d local=%d",(int)p.ss_family,(int)l.ss_family);
        return false;
    }
    return true;
}
static bool private_ip(uint32_t ip) {
    uint32_t v=ntohl(ip);
    return (v>>24)==10 || (v>>20)==0xac1 || (v>>16)==0xc0a8;
}
static bool on_interface(const char *key,uint32_t peer,uint32_t local) {
    esp_netif_t *n=esp_netif_get_handle_from_ifkey(key);
    esp_netif_ip_info_t info={0};
    if(!n) { ESP_LOGW("web_auth","Interface %s not found",key); return false; }
    esp_err_t e=esp_netif_get_ip_info(n,&info);
    if(e!=ESP_OK) { ESP_LOGW("web_auth","Interface %s IP query failed: %s",key,esp_err_to_name(e)); return false; }
    /* Management is available to all private IPv4 clients, regardless of
     * VLAN, on the actual AP or STA destination address. No CIDR allowlist.
     * First-time provisioning is still limited to the AP subnet.
     * This is a source-address policy, not a substitute for a WAN firewall. */
    bool match=info.ip.addr==local && private_ip(peer) && private_ip(local) && peer!=local;
    /* A mismatch is expected when checking AP before STA. Log only actual
     * management rejection in web_auth_local, not intermediate candidates. */
    return match;
}
bool web_auth_local(httpd_req_t *r,bool ap_only) {
    uint32_t peer,local;
    if(!device_security_ready()) { ESP_LOGW("web_auth","Security vault not ready"); return false; }
    if(!endpoints(r,&peer,&local)) return false;
    if(on_interface("WIFI_AP_DEF",peer,local)) {
        if(!ap_only && device_security_configured()) return true;
        esp_netif_t *ap=esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
        esp_netif_ip_info_t info={0};
        return ap && esp_netif_get_ip_info(ap,&info)==ESP_OK && info.netmask.addr &&
            (peer & info.netmask.addr)==(local & info.netmask.addr);
    }
    if(!ap_only && device_security_configured() && remote_wireguard_management_allowed(peer,local)) return true;
    if(!ap_only && device_security_configured() && on_interface("WIFI_STA_DEF",peer,local)) return true;
    ESP_LOGW("web_auth","Rejected management request AP-only=%d",ap_only);
    return false;
}
void web_auth_headers(httpd_req_t *r) {
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
    httpd_resp_set_hdr(r,"Referrer-Policy","no-referrer");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; connect-src 'self'; img-src 'self' data: https://tile.openstreetmap.org https://mesonet.agron.iastate.edu; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
}
static esp_err_t forbidden(httpd_req_t *r,const char *msg) {
    httpd_resp_set_status(r,"403 Forbidden");
    httpd_resp_set_type(r,"text/plain");
    return httpd_resp_sendstr(r,msg);
}
static bool request_host_valid(httpd_req_t *r) {
    uint32_t peer,local;
    char host[64],expected[INET_ADDRSTRLEN],with_port[64];
    if(!endpoints(r,&peer,&local) || !inet_ntop(AF_INET,&local,expected,sizeof(expected)) ||
       httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK) return false;
    snprintf(with_port,sizeof(with_port),"%s:80",expected);
    return !strcmp(host,expected)||!strcmp(host,with_port);
}
static bool same_origin(httpd_req_t *r) {
    char host[64],origin[96],expected[96],typ[64],site[24];
    if(!request_host_valid(r) ||
       httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK ||
       httpd_req_get_hdr_value_str(r,"Content-Type",typ,sizeof(typ))!=ESP_OK ||
       strcmp(typ,"application/json")!=0) return false;
    if(httpd_req_get_hdr_value_str(r,"Sec-Fetch-Site",site,sizeof(site))==ESP_OK &&
       strcmp(site,"same-origin") && strcmp(site,"none")) return false;
    esp_err_t e=httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof(origin));
    if(e==ESP_ERR_NOT_FOUND) return true;  /* Preserve clients that omit Origin. */
    if(e!=ESP_OK) return false;
    snprintf(expected,sizeof(expected),"http://%s",host);
    return strcmp(origin,expected)==0;
}
static session_t *find_session(httpd_req_t *r) {
    char cookies[512];
    if(httpd_req_get_hdr_value_str(r,"Cookie",cookies,sizeof(cookies))!=ESP_OK) return NULL;
    uint32_t peer,local;
    if(!endpoints(r,&peer,&local)) return NULL;
    char *p=cookies;
    while(p && *p) {
        while(*p==' ') p++;
        char *end=strchr(p,';');
        if(end) *end=0;
        if(!strncmp(p,"ads_session=",12) && strlen(p+12)==64) {
            int64_t now=esp_timer_get_time();
            for(unsigned i=0;i<SESSION_SLOTS;i++) {
                session_t *s=&sessions[i];
                uint8_t diff=0;
                for(unsigned j=0;j<64;j++) diff|=(uint8_t)(s->token[j]^p[12+j]);
                if(!diff && s->expires>now && s->peer==peer && s->local==local) return s;
            }
        }
        p=end?end+1:NULL;
    }
    return NULL;
}
bool web_auth_require(httpd_req_t *r) {
    web_auth_headers(r);
    if(!web_auth_local(r,false) || !request_host_valid(r)) {
        (void)forbidden(r,"Local management only"); return false;
    }
    if(r->method!=HTTP_GET && !same_origin(r)) {
        (void)forbidden(r,"Same-origin JSON requests only"); return false;
    }
    session_t *s=find_session(r);
    if(!device_security_configured() || !s) {
        httpd_resp_set_status(r,"401 Unauthorized");
        (void)httpd_resp_sendstr(r,"Login required"); return false;
    }
    s->expires=esp_timer_get_time()+SESSION_SECONDS*1000000LL;
    return true;
}
static bool public_route(httpd_req_t *r,bool ap_only,bool post) {
    web_auth_headers(r);
    if(!web_auth_local(r,ap_only) || !request_host_valid(r) || (post && !same_origin(r))) {
        (void)forbidden(r,"Local same-origin management only"); return false;
    }
    return true;
}
bool web_auth_public_read(httpd_req_t *r) {
    return r->method == HTTP_GET && public_route(r,false,false);
}
static void wipe_bytes(void *p,size_t n) {
    volatile unsigned char *v=p;
    while(n--)*v++=0;
}
static void wipe_json(cJSON *root) {
    if(root)for(cJSON *v=root->child;v;v=v->next)
        if(cJSON_IsString(v)&&v->valuestring)wipe_bytes(v->valuestring,strlen(v->valuestring));
    cJSON_Delete(root);
}
static cJSON *read_json(httpd_req_t *r) {
    char body[400]={0};
    if(r->content_len<2||r->content_len>=sizeof(body)) return NULL;
    int got=0;
    while(got<r->content_len) {
        int n=httpd_req_recv(r,body+got,r->content_len-got);
        if(n<=0) { wipe_bytes(body,sizeof(body)); return NULL; }
        got+=n;
    }
    cJSON *root=web_flat_body(body,got) ? cJSON_ParseWithOpts(body,NULL,true) : NULL;
    wipe_bytes(body,sizeof(body));
    if(!cJSON_IsObject(root)) { wipe_json(root); return NULL; }
    for (const cJSON *a=root->child; a; a=a->next)
        for (const cJSON *b=a->next; b; b=b->next)
            if (strcmp(a->string,b->string)==0) { wipe_json(root); return NULL; }
    return root;
}
static const char *field(cJSON *root,const char *name) {
    cJSON *v=cJSON_GetObjectItemCaseSensitive(root,name);
    return cJSON_IsString(v)?v->valuestring:NULL;
}
static esp_err_t json(httpd_req_t *r,const char *msg) {
    httpd_resp_set_type(r,"application/json");
    return httpd_resp_sendstr(r,msg);
}
static esp_err_t bad(httpd_req_t *r,const char *msg) {
    return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,msg);
}
static esp_err_t state(httpd_req_t *r) {
    if(!public_route(r,false,false)) return ESP_OK;
    if(!device_security_configured()) return json(r,"{\"configured\":false,\"authenticated\":false}");
    return json(r,find_session(r)?"{\"configured\":true,\"authenticated\":true}":"{\"configured\":true,\"authenticated\":false}");
}
/* Bound CPU priority on the less frequent setup/change paths too. These
 * mutations remain serialized on HTTPD, including session invalidation. */
static bool account_operation(bool store, const char *pass)
{
    UBaseType_t priority=uxTaskPriorityGet(NULL);
    int64_t start=esp_timer_get_time();
    ESP_LOGI("auth_timing","account_start_us=%lld store=%u",(long long)start,(unsigned)store);
    if(priority>1) vTaskPrioritySet(NULL,1);
    bool ok=store ? device_security_set_password(pass)==ESP_OK
                  : device_security_check_password(pass);
    if(priority>1) vTaskPrioritySet(NULL,priority);
    int64_t end=esp_timer_get_time();
    ESP_LOGI("auth_timing","account_end_us=%lld elapsed_us=%lld store=%u",
             (long long)end,(long long)(end-start),(unsigned)store);
    return ok;
}

static esp_err_t setup(httpd_req_t *r) {
    if(!public_route(r,true,true)) return ESP_OK;
    if(device_security_configured()) return forbidden(r,"Already initialized");
    cJSON *root=read_json(r);
    const char *pass=root?field(root,"password"):NULL,*confirm=root?field(root,"confirm"):NULL;
    bool valid=device_security_valid_password(pass)&&confirm&&!strcmp(pass,confirm);
    bool saved=valid && account_operation(true,pass);
    wipe_json(root);
    if(!valid) return bad(r,"Passwords must match: 12-63 printable ASCII characters");
    if(!saved) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Secure setup failed");
    memset(sessions,0,sizeof(sessions));
    return json(r,"{\"saved\":true,\"restart\":false}");
}
static void fail_login(void) {
    if(invalid_attempts<5) ++invalid_attempts;
    next_login=esp_timer_get_time()+(LOGIN_BASE_US<<invalid_attempts);
}
/* Only HTTPD mutates sessions and rate limits. One async request owns this
 * slot until HTTPD has replied and the worker has released the socket. */
typedef enum { LOGIN_IDLE, LOGIN_ACTIVE, LOGIN_DELIVERY_FAILED } login_state_t;
static _Atomic login_state_t login_state;
static TaskHandle_t login_worker_task;
static struct {
    httpd_req_t *request;
    char password[64];
    int64_t accepted_us;
    bool correct;
} pending_login;
static _Atomic bool reply_done;

static bool login_busy(void)
{
    login_state_t state = atomic_load(&login_state);
    if (state == LOGIN_ACTIVE) return true;
    if (state == LOGIN_DELIVERY_FAILED) {
        /* A dispatch failure must not permit bypassing the failed-attempt delay. */
        fail_login();
        atomic_store(&login_state, LOGIN_IDLE);
    }
    return false;
}

static esp_err_t login_unavailable(httpd_req_t *r)
{
    httpd_resp_set_status(r,"503 Service Unavailable");
    httpd_resp_set_hdr(r,"Retry-After","5");
    return httpd_resp_sendstr(r,"Authentication temporarily busy");
}

static esp_err_t reject_login(httpd_req_t *r)
{
    fail_login();
    httpd_resp_set_status(r,"401 Unauthorized");
    return httpd_resp_sendstr(r,"Incorrect password");
}

static esp_err_t issue_session(httpd_req_t *r)
{
    uint32_t peer,local;
    if(!device_security_configured() || !web_auth_local(r,false) || !endpoints(r,&peer,&local))
        return forbidden(r,"Local management only");
    int64_t now=esp_timer_get_time();
    session_t *s=&sessions[0];
    for(unsigned i=0;i<SESSION_SLOTS;i++) {
        if(sessions[i].expires<=now) { s=&sessions[i]; break; }
        if(sessions[i].expires<s->expires) s=&sessions[i];
    }
    session_t candidate={0};
    uint8_t random[32];
    esp_fill_random(random,sizeof(random));
    static const char hex[]="0123456789abcdef";
    for(unsigned i=0;i<32;i++) {candidate.token[2*i]=hex[random[i]>>4]; candidate.token[2*i+1]=hex[random[i]&15];}
    wipe_bytes(random,sizeof(random));
    candidate.expires=now+SESSION_SECONDS*1000000LL; candidate.peer=peer; candidate.local=local;
    char cookie[160];
    snprintf(cookie,sizeof(cookie),"ads_session=%s; Path=/; HttpOnly; SameSite=Strict",candidate.token);
    esp_err_t e=httpd_resp_set_hdr(r,"Set-Cookie",cookie);
    if(e==ESP_OK) e=json(r,"{\"authenticated\":true}");
    wipe_bytes(cookie,sizeof(cookie));
    if(e==ESP_OK && device_security_ready()) {
        *s=candidate;
        invalid_attempts=0;
        next_login=0;
    }
    wipe_bytes(&candidate,sizeof(candidate));
    return e;
}

static void finish_login(void *arg)
{
    httpd_req_t *r=arg;
    if(!pending_login.correct) {
        (void)reject_login(r);
    } else if(esp_timer_get_time()-pending_login.accepted_us>60000000LL) {
        (void)login_unavailable(r);
    } else {
        (void)issue_session(r);
    }
    atomic_store(&reply_done,true);
    xTaskNotifyGive(login_worker_task);
}

static void verify_login(void)
{
    httpd_req_t *r=pending_login.request;
    pending_login.correct=account_operation(false,pending_login.password);
    wipe_bytes(pending_login.password,sizeof(pending_login.password));
    atomic_store(&reply_done,false);
    bool posted=httpd_queue_work(r->handle,finish_login,r)==ESP_OK;
    if(posted) {
        /* HTTPD may run the callback immediately. Counting notifications retain
         * that wakeup. Never free its request while a callback can reference it. */
        do { ulTaskNotifyTake(pdTRUE,portMAX_DELAY); } while(!atomic_load(&reply_done));
    } else {
        (void)login_unavailable(r);
    }
    /* IDF's completion may wait for a control socket slot. Run it off HTTPD. */
    esp_err_t e=httpd_req_async_handler_complete(r);
    int64_t end=esp_timer_get_time();
    ESP_LOGI("auth_timing","accepted_us=%lld request_end_us=%lld elapsed_us=%lld dispatched=%u released=%u stack_free_bytes=%u",
             (long long)pending_login.accepted_us,(long long)end,(long long)(end-pending_login.accepted_us),
             (unsigned)posted,(unsigned)(e==ESP_OK),(unsigned)uxTaskGetStackHighWaterMark(NULL));
    wipe_bytes(&pending_login,sizeof(pending_login));
    atomic_store(&login_state,posted?LOGIN_IDLE:LOGIN_DELIVERY_FAILED);
}

static void login_worker(void *unused)
{
    (void)unused;
    for(;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        if(atomic_load(&login_state)==LOGIN_ACTIVE) verify_login();
    }
}

static esp_err_t login(httpd_req_t *r)
{
    if(!public_route(r,false,true)) return ESP_OK;
    if(!device_security_configured()) return forbidden(r,"Initialize on AP first");
    if(login_busy()) return login_unavailable(r);
    if(esp_timer_get_time()<next_login) {
        httpd_resp_set_status(r,"429 Too Many Requests");
        httpd_resp_set_hdr(r,"Retry-After","5");
        return httpd_resp_sendstr(r,"Login temporarily rate limited");
    }
    cJSON *root=read_json(r);
    const char *pass=root?field(root,"password"):NULL;
    if(!device_security_valid_password(pass)) {
        wipe_json(root);
        return reject_login(r);
    }
    /* Lazy creation avoids allocating a stack on receivers without logins. */
    if(!login_worker_task &&
       xTaskCreatePinnedToCore(login_worker,"login_kdf",8192,NULL,1,&login_worker_task,1)!=pdPASS) {
        login_worker_task=NULL;
        wipe_json(root);
        return login_unavailable(r);
    }
    httpd_req_t *copy=NULL;
    if(httpd_req_async_handler_begin(r,&copy)!=ESP_OK) {
        wipe_json(root);
        return login_unavailable(r);
    }
    pending_login.request=copy;
    memcpy(pending_login.password,pass,strlen(pass)+1);
    wipe_json(root);
    pending_login.accepted_us=esp_timer_get_time();
    atomic_store(&login_state,LOGIN_ACTIVE);
    xTaskNotifyGive(login_worker_task);
    return ESP_OK;
}
static esp_err_t logout(httpd_req_t *r) {
    if(!web_auth_require(r)) return ESP_OK;
    session_t *s=find_session(r);
    if(s) memset(s,0,sizeof(*s));
    httpd_resp_set_hdr(r,"Set-Cookie","ads_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    return json(r,"{\"authenticated\":false}");
}
static esp_err_t change(httpd_req_t *r) {
    if(!web_auth_require(r)) return ESP_OK;
    if(login_busy()) return login_unavailable(r);
    if(esp_timer_get_time()<next_login) {httpd_resp_set_status(r,"429 Too Many Requests");return httpd_resp_sendstr(r,"Try again later");}
    cJSON *root=read_json(r);
    const char *old=root?field(root,"current"):NULL,*pass=root?field(root,"password"):NULL,*confirm=root?field(root,"confirm"):NULL;
    bool correct=account_operation(false,old);
    bool valid=device_security_valid_password(pass)&&confirm&&!strcmp(pass,confirm);
    bool saved=correct && valid && account_operation(true,pass);
    wipe_json(root);
    if(!correct) {fail_login();return forbidden(r,"Incorrect current password");}
    if(!valid) return bad(r,"Passwords must match: 12-63 printable ASCII characters");
    if(!saved) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Could not save password");
    invalid_attempts=0; next_login=0;
    memset(sessions,0,sizeof(sessions));
    httpd_resp_set_hdr(r,"Set-Cookie","ads_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    return json(r,"{\"saved\":true,\"restart\":false}");
}
static void clear_secret(void *ptr,size_t len) {
    volatile unsigned char *p=ptr;
    while(len--) *p++=0;
}
static esp_err_t ap_password(httpd_req_t *r) {
    if(r->method==HTTP_GET) {
        if(!web_auth_require(r)) return ESP_OK;
        char pass[64]={0};
        wifi_config_t ap_config={0};
        esp_err_t err=esp_wifi_get_config(WIFI_IF_AP,&ap_config);
        if(err==ESP_OK) memcpy(pass,ap_config.ap.password,sizeof(pass));
        clear_secret(&ap_config,sizeof(ap_config));
        if(err!=ESP_OK) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"AP password unavailable");
        cJSON *response=cJSON_CreateObject();
        if(!response) {clear_secret(pass,sizeof(pass));return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Out of memory");}
        bool configured=pass[0]!=0;
        cJSON_AddBoolToObject(response,"configured",configured);
        cJSON_AddBoolToObject(response,"default_password",strcmp(pass,"ADSBin!!")==0);
        if(configured)cJSON_AddStringToObject(response,"password",pass);
        clear_secret(pass,sizeof(pass));
        char *out=cJSON_PrintUnformatted(response);cJSON_Delete(response);
        if(!out)return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Out of memory");
        httpd_resp_set_type(r,"application/json");httpd_resp_set_hdr(r,"Cache-Control","no-store");
        esp_err_t result=httpd_resp_sendstr(r,out);clear_secret(out,strlen(out));cJSON_free(out);return result;
    }
    if(!web_auth_require(r)) return ESP_OK;
    cJSON *root=read_json(r);
    const char *pass=root?field(root,"password"):NULL;
    bool generate=root && cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(root,"generate"));
    char generated[64]={0};
    char selected[64]={0};
    if(generate) {
        static const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789-_!";
        uint8_t random[32];
        esp_fill_random(random,sizeof(random));
        for(size_t i=0;i<32;i++) generated[i]=alphabet[random[i]%(sizeof(alphabet)-1)];
        clear_secret(random,sizeof(random));
        pass=generated;
    }
    bool valid=pass && strlen(pass)>=8 && strlen(pass)<=63;
    if(valid) for(const unsigned char *p=(const unsigned char*)pass;*p;p++)
        if(*p<32 || *p>126) {valid=false;break;}
    if(valid) memcpy(selected,pass,strlen(pass)+1);
    esp_err_t err=valid?wifi_link_set_ap_password(selected):ESP_ERR_INVALID_ARG;
    if(root) {
        for(cJSON *item=root->child;item;item=item->next)
            if(cJSON_IsString(item)&&item->valuestring)clear_secret(item->valuestring,strlen(item->valuestring));
        cJSON_Delete(root);
    }
    if(err!=ESP_OK) {clear_secret(generated,sizeof(generated));clear_secret(selected,sizeof(selected));}
    if(err==ESP_ERR_INVALID_ARG) return bad(r,"AP password must be 8-63 printable ASCII characters");
    if(err==ESP_ERR_INVALID_STATE) {httpd_resp_set_status(r,"409 Conflict");return httpd_resp_sendstr(r,"Setup AP is unavailable");}
    if(err!=ESP_OK) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Could not apply AP password");
    httpd_resp_set_type(r,"application/json");
    cJSON *response=cJSON_CreateObject();
    if(!response) {clear_secret(generated,sizeof(generated));clear_secret(selected,sizeof(selected));return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Out of memory");}
    cJSON_AddBoolToObject(response,"saved",true);
    cJSON_AddBoolToObject(response,"default_password",strcmp(selected,"ADSBin!!")==0);
    cJSON_AddStringToObject(response,"password",selected);
    char *out=cJSON_PrintUnformatted(response);
    cJSON_Delete(response);
    clear_secret(generated,sizeof(generated));
    clear_secret(selected,sizeof(selected));
    if(!out) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Out of memory");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    esp_err_t result=httpd_resp_sendstr(r,out);
    clear_secret(out,strlen(out));
    cJSON_free(out);
    return result;
}
esp_err_t web_auth_register(httpd_handle_t server) {
    const httpd_uri_t routes[]={
        {.uri="/api/auth/state",.method=HTTP_GET,.handler=state},
        {.uri="/api/auth/setup",.method=HTTP_POST,.handler=setup},
        {.uri="/api/auth/logout",.method=HTTP_POST,.handler=logout},
        {.uri="/api/auth/password",.method=HTTP_POST,.handler=change},
        {.uri="/api/auth/login",.method=HTTP_POST,.handler=login},
        {.uri="/api/security/ap-password",.method=HTTP_GET,.handler=ap_password},
        {.uri="/api/security/ap-password",.method=HTTP_POST,.handler=ap_password}
    };
    for(unsigned i=0;i<sizeof(routes)/sizeof(routes[0]);i++) {
        esp_err_t e=httpd_register_uri_handler(server,&routes[i]);
        if(e!=ESP_OK) return e;
    }
    return ESP_OK;
}
