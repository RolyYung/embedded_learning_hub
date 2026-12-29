#ifndef A7D9393F_7D77_43BE_9179_0CC3B5479506
#define A7D9393F_7D77_43BE_9179_0CC3B5479506

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define RES_BUF_SIZE 256
#define DMA_RX_BUF_SIZE 256


typedef enum
{
    READ_HEADER,
    READ_PAYLOAD
} IPD_State;

typedef struct
{
    IPD_State state;
    uint8_t *header_buf;
    uint16_t header_index;   // header写入位置
    uint8_t link_id;
    uint16_t payload_len;    // 有效数据长度

    uint8_t *payload_buf;
    uint16_t payload_index;  // 数据位

    uint8_t payload_ready;   // 0 表示未收齐，1 表示已收齐、等待处理
} IPD_Parser;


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
HAL_StatusTypeDef ESP8266_Init(void);

#endif /* A7D9393F_7D77_43BE_9179_0CC3B5479506 */
