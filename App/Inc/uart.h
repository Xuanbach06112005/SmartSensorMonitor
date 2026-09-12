#ifndef APP_UART_H
#define APP_UART_H

#include <stdint.h>

/**
 * @brief Khởi tạo trạng thái phần mềm cho module UART.
 *        Lưu ý: Phần cứng USART1 đã được STM32CubeMX khởi tạo trong main.c
 *        thông qua MX_USART1_UART_Init(), hàm này không cấu hình lại phần cứng.
 */
void UART_Init(void);

/**
 * @brief Gửi một ký tự qua USART1 (Blocking TX đơn giản cho V1).
 * @param ch Ký tự cần gửi.
 */
void UART_SendChar(char ch);

/**
 * @brief Gửi một chuỗi ký tự kết thúc bằng '\0' qua USART1 (Blocking TX).
 * @param str Con trỏ chuỗi ký tự.
 */
void UART_SendString(const char *str);

/**
 * @brief Gửi một chuỗi ký tự kèm ký tự xuống dòng "\r\n".
 * @param str Con trỏ chuỗi ký tự.
 */
void UART_SendLine(const char *str);

/**
 * @brief Nhận một ký tự từ USART1 theo cơ chế non-blocking polling.
 *        Kiểm tra cờ RXNE và đọc trực tiếp thanh ghi DR.
 * @param ch Con trỏ lưu ký tự nhận được.
 * @return 1 nếu nhận thành công ký tự mới, 0 nếu không có dữ liệu hoặc con trỏ NULL.
 */
uint8_t UART_ReceiveChar(char *ch);

#endif /* APP_UART_H */
