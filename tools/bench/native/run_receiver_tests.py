"""Exercise the production table and temperature monitor with single-threaded host stubs."""
import os
from pathlib import Path
import subprocess
import tempfile

COMPONENTS = Path(__file__).resolve().parents[3] / 'components'

FIXTURE = r"""
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>
typedef int esp_err_t;
enum { ESP_OK, ESP_ERR_NO_MEM, ESP_ERR_INVALID_ARG, ESP_ERR_INVALID_STATE };
#define esp_timer_get_time() 0
#define heap_caps_calloc(n,s,caps) calloc(n,s)
#define heap_caps_free free
typedef void *SemaphoreHandle_t;
static int depth;
#define xSemaphoreCreateMutex() (&depth)
#define xSemaphoreTake(m,wait) assert((m) && ++depth==1)
#define xSemaphoreGive(m) assert((m) && --depth==0)
#include "traffic/traffic.c"

static bool visit(const traffic_target_t *target, void *out) {
    assert(depth==1);
    *(traffic_target_t *)out=*target;
    return true;
}
static void tracks(void) {
    traffic_handle_t h;
    traffic_config_t cfg;
    traffic_config_default(&cfg);
    cfg.max_targets=1;
    assert(traffic_init(&cfg,&h)==ESP_OK);
    receiver_ref_t ref={.valid=true,.lat_deg=10,.lon_deg=10};
    assert(traffic_set_receiver_ref(h,&ref)==ESP_OK);
    adsb_msg_t m={.icao=1,.downlink_format=17,.rx_time_us=1000000,
                  .has_position=true,.lat_deg=10,.lon_deg=10.1};
    assert(traffic_ingest(h,&m)==ESP_OK);
    m.rx_time_us+=1000000;
    m.has_altitude=m.altitude_is_geometric=true;
    m.altitude_ft=12345;
    m.lon_deg=NAN;
    assert(traffic_ingest(h,&m)==ESP_OK);
    m.lon_deg=60;
    assert(traffic_ingest(h,&m)==ESP_OK);
    m.lon_deg=11;
    assert(traffic_ingest(h,&m)==ESP_OK);
    traffic_target_t target={0};
    size_t n=0;
    assert(traffic_iterate(h,visit,&target,&n)==ESP_OK && n==1);
    assert(target.position_valid && target.position_us==1000000 && target.has_relative);
    assert(target.lon_deg==10.1 && target.has_extended_squitter && target.msg_count==4);
    assert(target.altitude_ft==12345 && target.altitude_is_geometric);
    traffic_stats_t stats;
    assert(traffic_get_stats(h,&stats)==ESP_OK);
    assert(stats.filtered_motion==1 && stats.filtered_range==1 && stats.filtered_sanity==1);
    assert(stats.total_position_fixes==1 && stats.peak_range_valid);
    assert(traffic_age(h,31000000,NULL)==ESP_OK && traffic_count(h)==1);
    assert(traffic_iterate(h,visit,&target,&n)==ESP_OK && n==1);
    assert(!target.position_valid && !target.has_relative);
    m=(adsb_msg_t){.icao=2,.rx_time_us=32000000};
    assert(traffic_ingest(h,&m)==ESP_OK && traffic_count(h)==1);
    assert(traffic_iterate(h,visit,&target,&n)==ESP_OK && n==1);
    assert(target.icao==2 && !target.has_altitude && !target.has_extended_squitter);
    uint32_t expired=0;
    assert(traffic_age(h,92000000,&expired)==ESP_OK && expired==1 && !traffic_count(h));
    free(h->slots);
    free(h);
}

typedef int portMUX_TYPE, BaseType_t, TickType_t, temperature_sensor_config_t;
typedef void *temperature_sensor_handle_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define taskENTER_CRITICAL(lock) assert(++*(lock)==1)
#define taskEXIT_CRITICAL(lock) assert(--*(lock)==0)
static int errors,warnings,info,disabled,uninstalled,reads;
static float reading;
static int failed;
#define ESP_LOGE(tag,...) (++errors)
#define ESP_LOGW(tag,...) (++warnings)
#define ESP_LOGI(tag,...) (++info)
#define TEMPERATURE_SENSOR_CONFIG_DEFAULT(lo,hi) ((lo)==20 && (hi)==100)
#define temperature_sensor_install(c,s) (assert(*(c)),*(s)=&reading,ESP_OK)
#define temperature_sensor_enable(s) ESP_OK
#define temperature_sensor_disable(s) (++disabled)
#define temperature_sensor_uninstall(s) (++uninstalled)
#define temperature_sensor_get_celsius(s,c) (++reads,*(c)=reading,failed)
#define xTaskGetTickCount() 0
#define pdMS_TO_TICKS(ms) (ms)
#define pdPASS 1
static int create;
#define xTaskCreatePinnedToCore(fn,name,stack,arg,prio,handle,core) \
    (assert((stack)==3072 && (prio)==1 && (core)==1),create)
static jmp_buf stop;
#define vTaskDelayUntil(t,ms) do {assert(*(t)==0 && (ms)==1000);longjmp(stop,1);} while(0)
#include "status/status.c"

static void temperatures(void) {
    float current;
    assert(status_get_temperature(&current)==ESP_ERR_INVALID_STATE);
    assert(isnan(status_get_peak_temperature()));
    assert(status_init()==ESP_ERR_NO_MEM && disabled==1 && uninstalled==1 && errors==1);
    create=pdPASS;
    assert(status_init()==ESP_OK);
    reading=79;
    if(!setjmp(stop)) status_task(NULL);
    assert(reads==1 && warnings==0);
    reading=80;
    status_temp_sample();
    assert(warnings==1 && !s_overtemp_latched);
    reading=95;
    status_temp_sample();
    assert(warnings==2 && s_overtemp_latched);
    reading=94;
    status_temp_sample();
    assert(warnings==2 && s_overtemp_latched);
    reading=92;
    status_temp_sample();
    assert(!s_overtemp_latched && info==2);
    failed=1;
    reading=99;
    status_temp_sample();
    assert(warnings==3 && status_get_peak_temperature()==95);
    assert(status_get_temperature(&current)==ESP_OK && current==92);
}
int main(void) { tracks(); temperatures(); return 0; }
"""


def main():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for header in ('esp_err.h', 'esp_timer.h', 'esp_heap_caps.h', 'esp_log.h',
                       'freertos/FreeRTOS.h', 'freertos/semphr.h', 'freertos/task.h',
                       'driver/temperature_sensor.h'):
            path = root / header
            path.parent.mkdir(exist_ok=True)
            path.touch()
        src = root / 'receiver.c'
        src.write_text(FIXTURE)
        exe = root / 'receiver.exe'
        dirs = [root, COMPONENTS] + [COMPONENTS / name / 'include'
                                    for name in ('common', 'traffic', 'receiver_ref', 'status')]
        subprocess.run([os.getenv('ADSBIN_HOST_CC', 'gcc'), '-std=c11', '-O2',
                        *['-I' + str(p) for p in dirs], str(src), '-lm', '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
    print('Traffic filtering, aging, eviction and temperature watchdog passed')


if __name__ == '__main__':
    main()
