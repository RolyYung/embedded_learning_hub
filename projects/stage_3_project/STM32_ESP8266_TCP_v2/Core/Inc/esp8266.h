#ifndef A7D9393F_7D77_43BE_9179_0CC3B5479506
#define A7D9393F_7D77_43BE_9179_0CC3B5479506

#include "stm32f1xx_hal.h"

#define RES_BUF_SIZE 256
#define DMA_RX_BUF_SIZE 256


HAL_StatusTypeDef ESP8266_SendCommand(
    const char *cmd,
    const char *expected,
    uint32_t timeout);

void ESP8266_AppendResponse(
    const uint8_t *data,
    uint16_t size
);

HAL_StatusTypeDef ESP8266_StartReceive(void);

HAL_StatusTypeDef ESP8266_WiFi_Init(void);
HAL_StatusTypeDef ESP8266_TCP_Server_Init(void);

#endif /* A7D9393F_7D77_43BE_9179_0CC3B5479506 */
