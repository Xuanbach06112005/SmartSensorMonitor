#include "logger.h"
#include <stddef.h>

/* Bộ nhớ tĩnh lưu trữ log - không dùng malloc */
static SensorData_t s_log_buffer[LOGGER_MAX_RECORDS];
static uint16_t s_log_count = 0;

void Logger_Init(void)
{
    s_log_count = 0;
}

uint8_t Logger_Write(const SensorData_t *data)
{
    if (data == NULL)
    {
        return 0;
    }

    /* Logger V0.2: Capped buffer - Khi đầy từ chối ghi và không overwrite */
    if (s_log_count >= LOGGER_MAX_RECORDS)
    {
        return 0;
    }

    s_log_buffer[s_log_count] = *data;
    s_log_count++;
    return 1;
}

uint16_t Logger_GetCount(void)
{
    return s_log_count;
}

const SensorData_t* Logger_GetRecord(uint16_t index)
{
    if (index >= s_log_count)
    {
        return NULL;
    }

    return &s_log_buffer[index];
}

void Logger_Clear(void)
{
    s_log_count = 0;
}
