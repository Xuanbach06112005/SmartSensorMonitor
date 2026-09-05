#ifndef APP_MAIN_H
#define APP_MAIN_H

/**
 * @brief Khởi tạo các module trong App layer (Sensor, Logger)
 */
void app_init(void);

/**
 * @brief Vòng lặp chính của App layer (non-blocking, wrap-safe timer)
 */
void app_run(void);

#endif /* APP_MAIN_H */
