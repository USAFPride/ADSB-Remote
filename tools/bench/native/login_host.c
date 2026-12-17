/* Host adapters for the firmware login path. No device or sockets involved. */
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sched.h>
typedef int esp_err_t;
typedef unsigned UBaseType_t;
typedef void *TaskHandle_t;
typedef struct { void *handle; int status; bool cookie; } httpd_req_t;
typedef struct { const char *value; } cJSON;
#define ESP_OK 0
#define ESP_FAIL -1
#define pdPASS 1
#define pdTRUE 1
#define portMAX_DELAY UINT32_MAX
#define CONFIG_ADSBIN_REMOTE_QUEUE 256
#define ESP_LOGI(tag,fmt,...) do {assert(!strcmp(tag,"auth_timing")); \
    char line[256];snprintf(line,sizeof(line),fmt,__VA_ARGS__);assert(!strstr(line,"fixture"));}while(0)
static _Thread_local unsigned prio=5;
static _Atomic int64_t now=1000;
static _Atomic bool paused,entered,ready=true;
static bool configured=true, fail_task, fail_copy, fail_post, fail_send, fail_read, deny;
static int allocations, completions, kdfs, extensions;
static int64_t esp_timer_get_time(void){return now;}
static unsigned uxTaskGetStackHighWaterMark(void *p){(void)p;return 4096;}
static unsigned uxTaskPriorityGet(void *p){(void)p;return prio;}
static void vTaskPrioritySet(void *p,unsigned n){(void)p;prio=n;}
static int xTaskCreatePinnedToCore(void (*fn)(void*),const char *name,unsigned size,void *arg,
                                    unsigned priority,TaskHandle_t *task,int core){
    assert(fn && name && size && !arg && priority==1 && core==1);
    if(fail_task)return 0;
    *task=&allocations;
    return pdPASS;
}
static _Atomic int wakeups;
static void xTaskNotifyGive(TaskHandle_t task){assert(task);wakeups++;}
static void ulTaskNotifyTake(int clear,unsigned delay){
    assert(clear && delay==portMAX_DELAY);
    while(!atomic_load(&wakeups))sched_yield();
    assert(atomic_exchange(&wakeups,0)==1);
}
static httpd_req_t request;
static int httpd_req_async_handler_begin(httpd_req_t *r,httpd_req_t **out){
    if(fail_copy)return ESP_FAIL;
    assert(allocations==completions);
    request=*r;*out=&request;allocations++;
    return ESP_OK;
}
static int httpd_req_async_handler_complete(httpd_req_t *r){
    assert(r==&request && allocations==completions+1);completions++;
    return ESP_OK;
}
static void (*finish)(void *);
static _Atomic bool posted;
static int httpd_queue_work(void *handle,void (*fn)(void *),void *arg){
    assert(handle && arg==&request);
    if(fail_post)return ESP_FAIL;
    finish=fn;posted=true;
    return ESP_OK;
}
static bool device_security_ready(void){return ready;}
static bool device_security_configured(void){return configured;}
static bool public_route(httpd_req_t *r,bool ap,bool post){return r && !ap && post && !deny;}
static bool web_auth_local(httpd_req_t *r,bool ap){return r && !ap && ready && !deny;}
static bool endpoints(httpd_req_t *r,uint32_t *a,uint32_t *b){*a=1;*b=2;return r!=NULL;}
static int httpd_resp_set_status(httpd_req_t *r,const char *v){r->status=atoi(v);return ESP_OK;}
static int httpd_resp_set_hdr(httpd_req_t *r,const char *name,const char *v){
    if(!strcmp(name,"Set-Cookie")){assert(prio==5 && strstr(v,"HttpOnly"));r->cookie=true;}
    return ESP_OK;
}
static int httpd_resp_sendstr(httpd_req_t *r,const char *v){assert(r && v);return fail_send?ESP_FAIL:ESP_OK;}
static int json(httpd_req_t *r,const char *v){r->status=200;return httpd_resp_sendstr(r,v);}
static int forbidden(httpd_req_t *r,const char *v){r->status=403;return httpd_resp_sendstr(r,v);}
static cJSON fixture;
static cJSON *read_json(httpd_req_t *r){assert(r);return &fixture;}
static const char *field(cJSON *obj,const char *key){assert(!strcmp(key,"password"));return obj->value;}
static void wipe_json(cJSON *obj){obj->value=NULL;}
static void esp_fill_random(void *buf,size_t len){memset(buf,42,len);}
static int device_security_set_password(const char *p){assert(p && prio==1);return ESP_OK;}
static pthread_mutex_t vault=PTHREAD_MUTEX_INITIALIZER;
#define lock (&vault)
#define xSemaphoreTake(m,d) assert((d)==portMAX_DELAY && !pthread_mutex_lock(m))
#define xSemaphoreGive(m) assert(!pthread_mutex_unlock(m))
typedef struct {uint8_t salt[16],hash[32];} account_t;
static account_t account;
static int account_read(account_t *a){*a=account;return fail_read?ESP_FAIL:ESP_OK;}
static bool hash_password(const char *p,const uint8_t salt[16],uint8_t hash[32]){
    assert(prio==1 && salt);
    kdfs++;entered=true;
    while(paused)sched_yield();
    if(!strcmp(p,"backend-fixture"))return false;
    memset(hash,(!strcmp(p,"valid-fixture") || !strcmp(p,"reset-fixture"))?0:1,32);
    return true;
}
typedef int modes_frame_t;
static bool s_connected=true;
static unsigned s_frames=1,s_dropped,s_discarded,s_queue_peak;
static bool wifi_station_is_connected(void){return true;}
static int xQueueSend(unsigned q,const modes_frame_t *f,unsigned wait){
    assert(q && *f==extensions && !wait);extensions++;return pdTRUE;
}
static unsigned uxQueueMessagesWaiting(unsigned q){return q;}
static void beast_peak(unsigned *p,unsigned v){if(*p<v)*p=v;}
#include "production_login.inc"

static void *run(void *unused){
    (void)unused;prio=1;
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    verify_login();
    return NULL;
}
static void submit(httpd_req_t *r,const char *input){
    *r=(httpd_req_t){.handle=&request};fixture.value=input;
    assert(login(r)==ESP_OK);
}
static void attempt(const char *input,int expected,bool concurrent){
    httpd_req_t r;
    now+=70000000;entered=false;posted=false;paused=concurrent;
    submit(&r,input);
    assert(!fixture.value && login_busy());
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,run,NULL));
    if(concurrent){
        while(!entered)sched_yield();
        assert(!pthread_mutex_trylock(&vault)); /* feedback can use vault */
        for(int i=0;i<512;i++) remote_beast_offer(&i);
        assert(!pthread_mutex_unlock(&vault));
        submit(&r,"second-fixture");
        assert(r.status==503 && login_busy());
        assert(!posted);
        if(expected==401){
            if(!strcmp(input,"reset-fixture"))ready=false;
            else account.salt[0]++;
        }
        if(expected==403)deny=true;
        if(expected==503)now+=61000000;
        paused=false;
    }
    if(!fail_post){
        while(!posted)sched_yield();
        for(unsigned i=0;i<sizeof(pending_login.password);i++)assert(!pending_login.password[i]);
        finish(&request);
    }
    assert(!pthread_join(thread,NULL));
    assert(!login_busy() && allocations==completions && !wakeups);
    assert(request.status==expected && request.cookie==(expected==200));
    ready=true;deny=false;
}
int main(void){
    httpd_req_t r;
    deny=true;submit(&r,"valid-fixture");assert(!allocations);deny=false;
    fail_task=true;submit(&r,"valid-fixture");assert(r.status==503 && !login_busy() && !fixture.value);
    fail_task=false;fail_copy=true;submit(&r,"valid-fixture");assert(r.status==503 && !login_busy() && !fixture.value);
    fail_copy=false;
    submit(&r,"short");assert(r.status==401 && !allocations);
    submit(&r,"valid-fixture");assert(r.status==429 && !kdfs);
    attempt("wrong-fixture",401,false);
    submit(&r,"valid-fixture");assert(r.status==429);
    attempt("backend-fixture",401,false);
    fail_read=true;attempt("valid-fixture",401,false);fail_read=false;
    attempt("valid-fixture",401,true);
    extensions=0;attempt("reset-fixture",401,true);
    extensions=0;attempt("valid-fixture",403,true); /* access revoked before result */
    extensions=0;attempt("valid-fixture",503,true);
    fail_post=true;attempt("valid-fixture",503,false);fail_post=false;
    submit(&r,"valid-fixture");assert(r.status==429);
    fail_send=true;attempt("valid-fixture",200,false);fail_send=false;
    assert(!sessions[0].expires);
    extensions=0;attempt("valid-fixture",200,true);
    assert(extensions==512 && !s_dropped && !s_discarded && sessions[0].expires>now);
    assert(!invalid_attempts && !next_login);
    assert(account_operation(true,"valid-fixture") && prio==5);
    for(int i=0;i<8;++i)attempt("wrong-fixture",401,false);
    assert(next_login-now==64000000 && allocations==completions);
    puts("Login contention, failure handling and concurrent Beast offers: PASS");
}
