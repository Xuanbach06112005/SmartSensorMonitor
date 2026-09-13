#include "cli.h"
#include "uart.h"
#include "sensor.h"
#include "logger.h"
#include "main.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>

#define CLI_BUFFER_SIZE  64U

/* Bộ đệm nhận lệnh tĩnh - Không dùng malloc */
static char s_cli_buffer[CLI_BUFFER_SIZE];
static uint8_t s_cli_index = 0;

/**
 * @brief Chuyển đổi số float thành chuỗi có 1 chữ số thập phân (ví dụ: 25.4)
 *        Giúp định dạng chuỗi an toàn không phụ thuộc thư viện float printf của compiler.
 */
static void CLI_FormatFloat1Dec(float val, char *out_buf, size_t out_size)
{
    int32_t int_part = (int32_t)val;
    float diff = val - (float)int_part;
    if (diff < 0.0f)
    {
        diff = -diff;
    }
    int32_t frac_part = (int32_t)(diff * 10.0f + 0.5f);
    if (frac_part >= 10)
    {
        int_part += (val >= 0.0f) ? 1 : -1;
        frac_part = 0;
    }
    snprintf(out_buf, out_size, "%ld.%d", (long)int_part, (int)frac_part);
}

/**
 * @brief Phân tích và thực thi câu lệnh đã nhận
 */
static void CLI_ExecuteCommand(const char *cmd)
{
    if (strcmp(cmd, "help") == 0)
    {
        UART_SendLine("Commands:");
        UART_SendLine("help");
        UART_SendLine("status");
        UART_SendLine("sensor read");
        UART_SendLine("log count");
        UART_SendLine("log dump");
        UART_SendLine("log clear");
    }
    else if (strcmp(cmd, "status") == 0)
    {
        char msg[80];
        snprintf(msg, sizeof(msg), "System Uptime: %lu ms", (unsigned long)HAL_GetTick());
        UART_SendLine(msg);
        snprintf(msg, sizeof(msg), "Log Records: %u / %u", (unsigned int)Logger_GetCount(), (unsigned int)LOGGER_MAX_RECORDS);
        UART_SendLine(msg);
        UART_SendLine("Heartbeat LED: PC13 Active (1000 ms)");
    }
    else if (strcmp(cmd, "sensor read") == 0)
    {
        SensorData_t sample;
        if (Sensor_Read(&sample))
        {
            char temp_str[16];
            char humi_str[16];
            char msg[80];

            CLI_FormatFloat1Dec(sample.temperature, temp_str, sizeof(temp_str));
            CLI_FormatFloat1Dec(sample.humidity, humi_str, sizeof(humi_str));

            snprintf(msg, sizeof(msg), "Temperature: %s C", temp_str);
            UART_SendLine(msg);
            snprintf(msg, sizeof(msg), "Humidity: %s %%", humi_str);
            UART_SendLine(msg);
            snprintf(msg, sizeof(msg), "Timestamp: %lu ms", (unsigned long)HAL_GetTick());
            UART_SendLine(msg);
        }
        else
        {
            UART_SendLine("Error: Failed to read sensor!");
        }
    }
    else if (strcmp(cmd, "log count") == 0)
    {
        char msg[32];
        snprintf(msg, sizeof(msg), "Records: %u", (unsigned int)Logger_GetCount());
        UART_SendLine(msg);
    }
    else if (strcmp(cmd, "log dump") == 0)
    {
        /* Lưu ý kiến trúc V1:
         * log dump sử dụng UART TX blocking đơn giản. Khi dump 32 records (~1KB),
         * CPU sẽ dừng trong khoảng ~85 ms ở baudrate 115200. Đây là giới hạn đã biết
         * của bản V1 và sẽ được nâng cấp lên DMA / Non-blocking TX ở phiên bản sau.
         */
        uint16_t count = Logger_GetCount();
        if (count == 0)
        {
            UART_SendLine("Log is empty.");
        }
        else
        {
            for (uint16_t i = 0; i < count; i++)
            {
                const SensorData_t *rec = Logger_GetRecord(i);
                if (rec != NULL)
                {
                    char temp_str[16];
                    char humi_str[16];
                    char line[80];

                    CLI_FormatFloat1Dec(rec->temperature, temp_str, sizeof(temp_str));
                    CLI_FormatFloat1Dec(rec->humidity, humi_str, sizeof(humi_str));

                    snprintf(line, sizeof(line), "[%u] t=%lu temp=%s hum=%s",
                             (unsigned int)i,
                             (unsigned long)rec->timestamp,
                             temp_str,
                             humi_str);
                    UART_SendLine(line);
                }
            }
        }
    }
    else if (strcmp(cmd, "log clear") == 0)
    {
        Logger_Clear();
        UART_SendLine("Log cleared.");
    }
    else
    {
        UART_SendLine("Unknown command. Type 'help' for available commands.");
    }
}

void CLI_Init(void)
{
    s_cli_index = 0;
    s_cli_buffer[0] = '\0';

    /* In thông điệp chào mừng khởi động hệ thống */
    UART_SendLine("");
    UART_SendLine("========================================");
    UART_SendLine("  Smart Sensor Monitor (STM32F103)");
    UART_SendLine("  Type 'help' for available commands");
    UART_SendLine("========================================");
    UART_SendString("> ");
}

void CLI_Process(void)
{
    char ch = 0;

    /* Nhận tất cả ký tự hiện có trong thanh ghi DR (Non-blocking polling) */
    while (UART_ReceiveChar(&ch))
    {
				if(ch == '\n'){
					continue;
					}
        else if (ch == '\r')
        {
            if (s_cli_index > 0)
            {
                UART_SendLine("");
                s_cli_buffer[s_cli_index] = '\0';
                CLI_ExecuteCommand(s_cli_buffer);
                s_cli_index = 0;
                UART_SendString("\r\n> ");
            }
            else
            {
                /* Người dùng nhấn Enter khi chưa gõ ký tự nào */
                UART_SendString("\r\n> ");
            }
        }
        else if (ch == '\b' || ch == 0x7F)
        {
            /* Xử lý phím Backspace / Delete: Xóa ký tự khỏi buffer và màn hình */
            if (s_cli_index > 0)
            {
                s_cli_index--;
                UART_SendString("\b \b");
            }
        }
        else if (ch >= 32 && ch <= 126)
        {
            /* Ký tự in được: Lưu vào bộ đệm và echo lại terminal */
            if (s_cli_index < (CLI_BUFFER_SIZE - 1))
            {
                s_cli_buffer[s_cli_index++] = ch;
                UART_SendChar(ch);
            }
        }
    }
}
