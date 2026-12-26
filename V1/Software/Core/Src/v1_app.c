#include "v1_app.h"
#include "v1_config.h"
#include "v1_dimensions.h"
#include "v1_logic.h"
#include "v1_time.h"
#include "main.h"
#include "i2c.h"
#include "oled.h"
#include "ds18.h"
#include "ultrasonic.h"
#include <stdio.h>

volatile V1_Debug g_v1_debug={0};
static uint32_t last_shot;
#if !V1_TX_TEST_ONLY
static uint32_t last_display, last_oled_probe;
static uint32_t temp_started, temp_last_attempt, temp_last_good, distance_time;
static uint8_t temp_pending, display_initialized;
static V1_Key keys[2];
static V1_HoldKey key3;
enum { V1_KEY3_CLEAR_MS = 2000u };

static void TemperatureTask(uint32_t now)
{
    if (temp_pending && V1_TimeReached32(now,temp_started,V1_TEMP_CONVERSION_MS)) {
        int16_t centi;
        if (DS18B20_ReadResult(&centi)) {
            g_v1_debug.temperature_centi=centi;
            g_v1_debug.temperature_valid=1;
            temp_last_good=HAL_GetTick();
            temp_pending=0;
        } else if (ds18_status!=DS18_NOT_READY || V1_TimeReached32(now,temp_started,V1_TEMP_MAX_WAIT_MS)) {
            g_v1_debug.temperature_valid=0;
            temp_pending=0;
        }
        g_v1_debug.temperature_error=(uint8_t)ds18_status;
    }
    if (!temp_pending && V1_TimeReached32(now,temp_last_attempt,1000)) {
        temp_last_attempt=now;
        temp_pending=(uint8_t)DS18B20_StartConversion();
        temp_started=HAL_GetTick();
        g_v1_debug.temperature_error=(uint8_t)ds18_status;
        if (!temp_pending) g_v1_debug.temperature_valid=0;
    }
    now=HAL_GetTick();
    if (V1_TimeReached32(now,temp_last_good,V1_TEMP_STALE_MS)) g_v1_debug.temperature_valid=0;
}
static void ApplyDimensions(V1_Dimensions dimensions)
{
    g_v1_debug.length_cm = dimensions.length_cm;
    g_v1_debug.width_cm = dimensions.width_cm;
    g_v1_debug.height_cm = dimensions.height_cm;
}

static void SaveDimension(uint8_t key, uint32_t now)
{
    g_v1_debug.last_key=key;
    g_v1_debug.save_ok=0;
    /* Store only the current valid distance within the existing fresh window. */
    if (g_v1_debug.receiver_status!=US_OK || g_v1_debug.distance_cm<=0 ||
        V1_TimeReached32(now,distance_time,1500)) return;

    const uint16_t cm=(uint16_t)g_v1_debug.distance_cm;
    V1_Dimensions dimensions = {
        g_v1_debug.length_cm, g_v1_debug.width_cm, g_v1_debug.height_cm
    };
    if (key==1) dimensions.length_cm=cm;
    else if (key==2) dimensions.width_cm=cm;
    else dimensions.height_cm=cm;
    if (V1_DimensionsSave(&dimensions)) {
        ApplyDimensions(dimensions);
        g_v1_debug.save_ok=1;
    }
}
static int KeyTask(uint32_t now)
{
    if (V1_KeyUpdate(&keys[0],HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_9)==GPIO_PIN_RESET,now))
        SaveDimension(1,now);
    if (V1_KeyUpdate(&keys[1],HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_13)==GPIO_PIN_RESET,now))
        SaveDimension(2,now);

    const uint8_t down=(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_14)==GPIO_PIN_RESET);
    const V1_KeyEvent event=V1_HoldKeyUpdate(&key3,down,now,V1_KEY3_CLEAR_MS);
    if (event==V1_KEY_SHORT) SaveDimension(3,now);
    return event==V1_KEY_LONG;
}
static void Fixed2(char *out, unsigned capacity, int32_t centi)
{
    uint32_t magnitude=(uint32_t)(centi<0 ? -centi : centi);
    snprintf(out,capacity,"%s%lu.%02lu",centi<0?"-":"",(unsigned long)(magnitude/100),(unsigned long)(magnitude%100));
}
static const char *StatusText(void)
{
    switch (g_v1_debug.receiver_status) {
    case US_OK:return "OK";
    case US_RX_LOW:return "RX_LOW";
    case US_TIMEOUT:return "TIMEOUT";
    case US_OUT_OF_RANGE:return "RANGE";
    default:return "WAIT";
    }
}
static void DisplayTask(uint32_t now)
{
    static uint8_t page, frame_pending;
    if (V1_TimeReached32(now,last_oled_probe,1000)) {
        last_oled_probe=now;
        g_v1_debug.oled_present=(HAL_I2C_IsDeviceReady(&hi2c1,OLED_ADDRESS,1,10)==HAL_OK);
        if (!g_v1_debug.oled_present) display_initialized=0;
        else if (!display_initialized) {
            OLED_ClearIOError();
            OLED_Init();
            display_initialized=(uint8_t)!OLED_HasIOError();
        }
    }
    if (!display_initialized) { frame_pending=0; return; }
    if (frame_pending) {
        /* At most one ~12ms page transfer per main-loop iteration at 100kHz. */
        OLED_RefreshPage(page++);
        if (page>=8) frame_pending=0;
        if (OLED_HasIOError()) { display_initialized=0; g_v1_debug.oled_present=0; frame_pending=0; }
        return;
    }
    if (!V1_TimeReached32(now,last_display,250)) return;
    last_display=now;
    char row[32],t[12],d[12],l[12],w[12],h[12],a[12],v[12];
    Fixed2(t,sizeof(t),g_v1_debug.temperature_centi);
    const int32_t held_distance=g_v1_debug.last_valid_distance_cm;
    Fixed2(l,sizeof(l),g_v1_debug.length_cm);
    Fixed2(w,sizeof(w),g_v1_debug.width_cm);
    Fixed2(h,sizeof(h),g_v1_debug.height_cm);
    uint32_t area=(uint32_t)g_v1_debug.length_cm*g_v1_debug.width_cm;
    uint32_t volume=area*g_v1_debug.height_cm;
    Fixed2(a,sizeof(a),(int32_t)(area/100));
    Fixed2(v,sizeof(v),(int32_t)(volume/10000));
    OLED_ClearBuffer();
    if (g_v1_debug.temperature_valid) snprintf(row,sizeof(row),"T:%sC K:%u%s",t,g_v1_debug.last_key,g_v1_debug.save_ok?"+":"-");
    else snprintf(row,sizeof(row),"T:ERR 20C* K:%u%s",g_v1_debug.last_key,g_v1_debug.save_ok?"+":"-");
    OLED_ShowString(0,0,(const unsigned char*)row,12);
    if (held_distance>0) {
        Fixed2(d,sizeof(d),held_distance);
        snprintf(row,sizeof(row),"D:%sm %s%s",d,
                 g_v1_debug.receiver_status==US_OK?"":"HOLD ",StatusText());
    } else {
        snprintf(row,sizeof(row),"D:-- %s",StatusText());
    }
    OLED_ShowString(0,12,(const unsigned char*)row,12);
    snprintf(row,sizeof(row),"L:%s W:%s",l,w);
    OLED_ShowString(0,24,(const unsigned char*)row,12);
    if (g_v1_debug.length_cm && g_v1_debug.width_cm) snprintf(row,sizeof(row),"H:%s A:%s",h,a);
    else snprintf(row,sizeof(row),"H:%s A:--",h);
    OLED_ShowString(0,36,(const unsigned char*)row,12);
    char tof[14];
    const char *tof_text="--";
    if (held_distance>0) {
        snprintf(tof,sizeof(tof),"%luus",(unsigned long)g_v1_debug.last_valid_raw_tof_us);
        tof_text=tof;
    }
    const char *volume_text=(g_v1_debug.length_cm && g_v1_debug.width_cm && g_v1_debug.height_cm)?v:"--";
    snprintf(row,sizeof(row),"V:%s t:%s",volume_text,tof_text);
    OLED_ShowString(0,48,(const unsigned char*)row,12);
    page=0;
    frame_pending=1;
}
#endif
void V1_App_Init(void)
{
    V1_TimeInit();
    Ultrasonic_Init();
    g_v1_debug.distance_cm=-1;
    g_v1_debug.temperature_centi=V1_FALLBACK_TEMP_CENTI;
    uint32_t now=HAL_GetTick();
    last_shot=now-V1_SHOT_INTERVAL_MS;
#if !V1_TX_TEST_ONLY
    ApplyDimensions(V1_DimensionsLoad());
    last_oled_probe=now-1000;
    temp_last_attempt=now-1000;
#endif
}
void V1_App_Task(void)
{
    uint32_t now=HAL_GetTick();
#if V1_TX_TEST_ONLY
    if (V1_TimeReached32(now,last_shot,V1_SHOT_INTERVAL_MS)) {
        last_shot=now;
        Ultrasonic_TestBurst();
        ++g_v1_debug.shot_count;
    }
#else
    const int clear_history=KeyTask(now);
    now=HAL_GetTick(); /* A dimension save can include a Flash page erase. */
    if (V1_TimeReached32(now,last_shot,V1_SHOT_INTERVAL_MS)) {
        last_shot=now;
        float temperature_c=g_v1_debug.temperature_valid ? g_v1_debug.temperature_centi/100.0f : V1_FALLBACK_TEMP_CENTI/100.0f;
        g_v1_debug.distance_cm=Ultrasonic_Measure(temperature_c);
        g_v1_debug.receiver_status=(uint8_t)ultrasonic_status;
        g_v1_debug.raw_tof_us=capture_val;
        g_v1_debug.rejected_edges=rejected_edges;
        ++g_v1_debug.shot_count;
        distance_time=HAL_GetTick();
        if (g_v1_debug.receiver_status==US_OK) {
            g_v1_debug.last_valid_distance_cm=g_v1_debug.distance_cm;
            g_v1_debug.last_valid_raw_tof_us=g_v1_debug.raw_tof_us;
            ++g_v1_debug.success_count;
        }
    }
    /* If a shot finished on the clear iteration, clear its history as well. */
    if (clear_history) {
        g_v1_debug.last_valid_distance_cm=0;
        g_v1_debug.last_valid_raw_tof_us=0;
        g_v1_debug.success_count=0;
        g_v1_debug.last_key=3;
        g_v1_debug.save_ok=0;
    }
    now=HAL_GetTick();
    /* Temperature bus transfers happen only after the echo capture has stopped. */
    TemperatureTask(now);
    DisplayTask(HAL_GetTick());
#endif
    HAL_Delay(1);
}
