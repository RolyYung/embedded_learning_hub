#include "esp8266.h"
#include "usart.h"
#include <string.h>
#include "ringbuffer.h"

#define ESP8266_RING_SIZE 1024
#define IPD_HEADER_SIZE  16
#define IPD_PAYLOAD_SIZE 512

static char response[RES_BUF_SIZE];
static volatile uint16_t response_len;
static volatile uint8_t response_overflow;

static uint8_t ring_buf[ESP8266_RING_SIZE];
static RingBuffer esp_ring;



// DMA接收缓冲区
static uint8_t dma_rx_buf[DMA_RX_BUF_SIZE];

// AT/TCP接收模式
typedef enum
{
    ESP8266_RX_AT,
    ESP8266_RX_TCP
} ESP8266_RxMode;

static volatile ESP8266_RxMode rx_mode = ESP8266_RX_AT;

static uint8_t ipd_header_buf[IPD_HEADER_SIZE];
static uint8_t ipd_payload_buf[IPD_PAYLOAD_SIZE];

static IPD_Parser parser;

static void IPD_Parser_Init(void);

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

HAL_StatusTypeDef ESP8266_StartReceive(void)
{
    HAL_StatusTypeDef status;
    status = HAL_UARTEx_ReceiveToIdle_DMA(
        &huart4,
        dma_rx_buf,
        DMA_RX_BUF_SIZE
    );

    if (status == HAL_OK)
    {
        __HAL_DMA_DISABLE_IT(huart4.hdmarx, DMA_IT_HT);
    }
    return status;
}


HAL_StatusTypeDef ESP8266_WiFi_Init(void){
    HAL_StatusTypeDef status;

    status = ESP8266_SendCommand(
        "AT\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    status = ESP8266_SendCommand(
        "AT+CWMODE=1\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    return ESP8266_SendCommand(
        "AT+CWJAP=\"ROLY-WIFI\",\"77b52=4K\"\r\n",
        "\r\nOK\r\n", 10000);
}

HAL_StatusTypeDef ESP8266_TCP_Server_Init(void)
{
    HAL_StatusTypeDef status;

    status = ESP8266_SendCommand(
        "AT+CIPMODE=0\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    status = ESP8266_SendCommand(
        "AT+CIPMUX=1\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;
    
    status = ESP8266_SendCommand(
        "AT+CIPSERVER=1,8080\r\n", "\r\nOK\r\n", 1000);
    if(status == HAL_OK){
        // AT 初始化成功, 开始接收TCP通信数据.
        rx_mode = ESP8266_RX_TCP;
    }

    return status;
}

HAL_StatusTypeDef ESP8266_Init(void)
{
    RingBuffer_Init(
        &esp_ring,
        ring_buf,
        sizeof(ring_buf)
    );

    IPD_Parser_Init();
    return ESP8266_StartReceive();
}


void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == UART4)
    {
        if(rx_mode == ESP8266_RX_AT){
            ESP8266_AppendResponse(dma_rx_buf, Size);
        }
        else if(rx_mode == ESP8266_RX_TCP){
            for(uint16_t i = 0; i < Size; i++){
                RingBuffer_Write(&esp_ring, dma_rx_buf[i]);
            }
        }
        ESP8266_StartReceive();
    }
}

static void IPD_Parser_Init(void)
{
    // 初始化解析状态
    parser.state = READ_HEADER;
    // 关联两个缓冲区
    parser.header_buf = ipd_header_buf;
    parser.payload_buf = ipd_payload_buf;
    
    // 初始化两个接收位置
    parser.header_index = 0;
    parser.payload_index = 0;
    // 初始化连接ID和数据长度
    parser.link_id = 0;
    parser.payload_len = 0;
    // 初始化数据包完成标志
    parser.payload_ready = 0;
}
