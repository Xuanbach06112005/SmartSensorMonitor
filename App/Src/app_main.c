#include "app_main.h"
#include "sensor.h"
#include "logger.h"
#include "uart.h"
#include "cli.h"
#include "main.h"

#define APP_SAMPLE_INTERVAL_MS  1000U

/* Thời điểm lấy mẫu lần trước (dùng cho wrap-safe timer) */
static uint32_t s_last_tick = 0;

void app_init(void)
{
    /* Khởi tạo trạng thái các module phần mềm */
    UART_Init();
    Sensor_Init();
    Logger_Init();
    CLI_Init();

    /* Lưu tick khởi tạo */
    s_last_tick = HAL_GetTick();
}

void app_run(void)
{
    /* FAST TASK: Xử lý ký tự từ CLI (Non-blocking)
     * Chạy ở mỗi vòng lặp while(1) để phản hồi người dùng tức thì.
     */
    CLI_Process();

    /* PERIODIC TASK: Lấy mẫu cảm biến chu kỳ 1000 ms
     * Kiểm tra thời gian theo cơ chế wrap-safe (an toàn khi tràn số 32-bit).
     */
    uint32_t now = HAL_GetTick();
    if ((uint32_t)(now - s_last_tick) >= APP_SAMPLE_INTERVAL_MS)
    {
        s_last_tick = now;

        SensorData_t sample;
        if (Sensor_Read(&sample))
        {
            /* app_main chịu trách nhiệm lấy HAL_GetTick() và gán timestamp */
            sample.timestamp = now;

            /* Ghi vào bộ đệm tĩnh capped buffer (tối đa 32 bản ghi, không overwrite) */
            Logger_Write(&sample);
        }

        /* Heartbeat LED: Đảo trạng thái PC13 mỗi chu kỳ 1000 ms */
        HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    }
}
