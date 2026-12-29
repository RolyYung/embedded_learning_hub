#include "esp8266.h"
#include "usart.h"
#include <string.h>

static char response[256];
static volatile uint16_t response_len;
static volatile uint8_t response_overflow;

void ESP8266_AppendResponse(const uint8_t *data, uint16_t size)
{
    uint16_t offset = response_len;
    if (size > sizeof(response) - 1U - offset)
    {
        response_overflow = 1;
        return;
    }

    memcpy(response + offset, data, size);
    response[offset + size] = '\0';
    response_len = offset + size;
}

HAL_StatusTypeDef ESP8266_SendCommand(const char *cmd, const char *expected,
                                      uint32_t timeout_ms)
{
    if (!cmd || !*cmd || !expected || !*expected)
        return HAL_ERROR;

    size_t length = strlen(cmd);
    if (length > UINT16_MAX)
        return HAL_ERROR;

    // 1. 清除上一条响应，保持串口接收开启。
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    response_len = 0;
    response[0] = '\0';
    response_overflow = 0;
    __set_PRIMASK(mask);

    // 2. 发送期间也可能收到回显或响应。
    HAL_StatusTypeDef status = HAL_UART_Transmit(
        &huart4, (uint8_t *)cmd, (uint16_t)length, 1000);
    if (status != HAL_OK)
        return status;

    // 3. 只在收到新数据时检查累计响应，允许关键字跨多次回调。
    uint32_t start = HAL_GetTick();
    uint16_t checked = 0;
    char snapshot[sizeof(response)];
    while (HAL_GetTick() - start < timeout_ms)
    {
        if (response_overflow)
            return HAL_ERROR;
        if (response_len == checked)
            continue;

        mask = __get_PRIMASK();
        __disable_irq();
        checked = response_len;
        memcpy(snapshot, response, checked + 1U);
        uint8_t overflow = response_overflow;
        __set_PRIMASK(mask);

        if (overflow || strstr(snapshot, "\r\nERROR\r\n") ||
                        strstr(snapshot, "\r\nFAIL\r\n"))
            return HAL_ERROR;
        if (strstr(snapshot, expected))
            return HAL_OK;
    }
    return HAL_TIMEOUT;
}
