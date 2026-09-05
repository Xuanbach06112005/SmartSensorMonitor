#include "app_main.h"
#include "sensor.h"
#include "logger.h"
#include "main.h"

#define APP_SAMPLE_INTERVAL_MS  1000U

static uint32_t s_last_tick = 0;

void app_init(void)
{
    Sensor_Init();
    Logger_Init();
    s_last_tick = HAL_GetTick();
}

void app_run(void)
{
    uint32_t now = HAL_GetTick();

    /* Kiểm tra thời gian chu kỳ theo cơ chế wrap-safe */
    if ((uint32_t)(now - s_last_tick) >= APP_SAMPLE_INTERVAL_MS)
    {
        s_last_tick = now;

        SensorData_t sample;
        if (Sensor_Read(&sample))
        {
            /* app_main chịu trách nhiệm lấy HAL_GetTick() và gán timestamp */
            sample.timestamp = now;

            /* Ghi vào capped buffer (Logger V0.2) */
            Logger_Write(&sample);
        }

        /* Heartbeat LED: Đảo trạng thái PC13 mỗi chu kỳ lấy mẫu */
        HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    }
}
