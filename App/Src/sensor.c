#include "sensor.h"
#include <stddef.h>

static float s_sim_temp = 25.0f;
static float s_sim_humi = 60.0f;
static int8_t s_temp_step = 1;
static int8_t s_humi_step = 1;

void Sensor_Init(void)
{
    s_sim_temp = 25.0f;
    s_sim_humi = 60.0f;
    s_temp_step = 1;
    s_humi_step = 1;
}

uint8_t Sensor_Read(SensorData_t *data)
{
    if (data == NULL)
    {
        return 0;
    }

    /* Giả lập biến thiên nhiệt độ trong khoảng 20.0°C - 35.0°C */
    s_sim_temp += 0.25f * (float)s_temp_step;
    if (s_sim_temp >= 35.0f)
    {
        s_temp_step = -1;
    }
    else if (s_sim_temp <= 20.0f)
    {
        s_temp_step = 1;
    }

    /* Giả lập biến thiên độ ẩm trong khoảng 45.0% - 80.0% */
    s_sim_humi += 0.5f * (float)s_humi_step;
    if (s_sim_humi >= 80.0f)
    {
        s_humi_step = -1;
    }
    else if (s_sim_humi <= 45.0f)
    {
        s_humi_step = 1;
    }

    data->temperature = s_sim_temp;
    data->humidity = s_sim_humi;
    /* Lưu ý: timestamp không được xử lý ở đây, app_main sẽ gán timestamp bằng HAL_GetTick() */

    return 1;
}
