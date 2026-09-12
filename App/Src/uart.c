#include "uart.h"
#include "usart.h"
#include <string.h>
#include <stddef.h>

void UART_Init(void)
{
    /* Phần cứng USART1 đã được khởi tạo bởi MX_USART1_UART_Init() trong main.c.
     * Hàm này chỉ xóa cờ lỗi ORE (Overrun Error) nếu có trước khi bắt đầu nhận dữ liệu.
     */
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE) != RESET)
    {
        __HAL_UART_CLEAR_OREFLAG(&huart1);
    }
}

void UART_SendChar(char ch)
{
    /* Blocking TX đơn giản cho V1: Truyền 1 byte trực tiếp qua HAL */
    HAL_UART_Transmit(&huart1, (const uint8_t *)&ch, 1, 50);
}

void UART_SendString(const char *str)
{
    if (str == NULL)
    {
        return;
    }

    uint16_t len = (uint16_t)strlen(str);
    if (len > 0)
    {
        /* Blocking TX đơn giản cho V1 */
        HAL_UART_Transmit(&huart1, (const uint8_t *)str, len, 1000);
    }
}

void UART_SendLine(const char *str)
{
    if (str != NULL)
    {
        UART_SendString(str);
    }
    UART_SendString("\r\n");
}

uint8_t UART_ReceiveChar(char *ch)
{
    if (ch == NULL)
    {
        return 0;
    }

    /* Xóa lỗi Overrun (ORE) nếu phần cứng nhận ký tự mới khi bộ đệm chưa kịp đọc */
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE) != RESET)
    {
        __HAL_UART_CLEAR_OREFLAG(&huart1);
    }

    /* Kiểm tra cờ RXNE (Receive Data Register Not Empty).
     * Khi có 1 byte mới trong thanh ghi DR, bit RXNE sẽ bằng 1.
     */
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE) != RESET)
    {
        /* Đọc trực tiếp từ thanh ghi USART1->DR (Data Register).
         * Thao tác đọc này cũng tự động xóa cờ RXNE về 0.
         */
        *ch = (char)(huart1.Instance->DR & 0x00FFU);
        return 1;
    }

    return 0;
}
