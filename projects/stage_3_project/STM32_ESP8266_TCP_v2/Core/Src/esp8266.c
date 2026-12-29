#include "esp8266.h"
#include "usart.h"
#include <string.h>

static char response[RES_BUF_SIZE];
static volatile uint16_t response_len;
static volatile uint8_t response_overflow;

// TCP流式输入,衔接多次接收的响应数据
void ESP8266_AppendResponse(
    const uint8_t *data,
    uint16_t size){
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

HAL_StatusTypeDef ESP8266_SendCommand(
    const char *cmd,
    const char *expected,
    uint32_t timeout){

        // clear response buf
        __disable_irq();
        response_len = 0;
        response_overflow = 0;
        response[0] = '\0';
        __enable_irq();

        // transmit command
        HAL_StatusTypeDef status = HAL_UART_Transmit(
            &huart4,
            (uint8_t *)cmd,
            (uint16_t)strlen(cmd),
            1000
        );
        if(status != HAL_OK){
            return status;
        }

        // wait for response
        uint32_t start = HAL_GetTick();
        uint16_t checked = 0;
        char snapshot[RES_BUF_SIZE];
        while (HAL_GetTick() - start < timeout){
            if (response_overflow)
            {
                return HAL_ERROR;
            }

            if (response_len == checked)
            {
                continue;
            }

            __disable_irq();

            checked = response_len;
            memcpy(snapshot, response, checked + 1);
            uint8_t overflow = response_overflow;
            __enable_irq();

            if (overflow ||
                strstr(snapshot, "\r\nERROR\r\n") ||
                strstr(snapshot, "\r\nFAIL\r\n"))
            {
                return HAL_ERROR;
            }

            if (strstr(snapshot, expected))
            {
                return HAL_OK;
            }
        }

        return HAL_TIMEOUT;
    }

