#ifndef APP_LOGGER_H
#define APP_LOGGER_H

#include <stdint.h>
#include "sensor.h"

#define LOGGER_MAX_RECORDS 32U

/**
 * @brief Khởi tạo module logger (reset số lượng bản ghi về 0)
 */
void Logger_Init(void);

/**
 * @brief Ghi bản ghi mới vào mảng tĩnh (Capped buffer V0.2)
 * @param data Con trỏ dữ liệu cảm biến
 * @return 1 nếu ghi thành công, 0 nếu mảng đã đầy hoặc data NULL (không overwrite dữ liệu cũ)
 */
uint8_t Logger_Write(const SensorData_t *data);

/**
 * @brief Lấy số lượng bản ghi hiện có trong buffer
 * @return Số lượng bản ghi (tối đa LOGGER_MAX_RECORDS)
 */
uint16_t Logger_GetCount(void);

/**
 * @brief Lấy con trỏ đến bản ghi theo chỉ mục
 * @param index Chỉ mục bản ghi (0 .. count-1)
 * @return Con trỏ đến bản ghi hoặc NULL nếu chỉ mục không hợp lệ
 */
const SensorData_t* Logger_GetRecord(uint16_t index);

/**
 * @brief Xóa toàn bộ dữ liệu log
 */
void Logger_Clear(void);

#endif /* APP_LOGGER_H */
