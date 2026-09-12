#ifndef APP_MAIN_H
#define APP_MAIN_H

/**
 * @brief Khởi tạo các module trong App layer (UART, Sensor, Logger, CLI)
 */
void app_init(void);

/**
 * @brief Vòng lặp chính của App layer (non-blocking Fast Task CLI + wrap-safe Periodic Task 1000ms)
 */
void app_run(void);

#endif /* APP_MAIN_H */
