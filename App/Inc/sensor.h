#ifndef APP_SENSOR_H
#define APP_SENSOR_H

#include <stdint.h>

/**
 * @brief Cấu trúc dữ liệu cảm biến
 */
typedef struct {
    float temperature;  /* Nhiệt độ (°C) */
    float humidity;     /* Độ ẩm (%) */
    uint32_t timestamp; /* Thời gian ghi nhận (ms), do app_main gán */
} SensorData_t;

/**
 * @brief Khởi tạo module cảm biến
 */
void Sensor_Init(void);

/**
 * @brief Đọc dữ liệu cảm biến giả lập (không gọi HAL_GetTick())
 * @param data Con trỏ nhận dữ liệu cảm biến
 * @return 1 nếu thành công, 0 nếu con trỏ NULL
 */
uint8_t Sensor_Read(SensorData_t *data);

#endif /* APP_SENSOR_H */
