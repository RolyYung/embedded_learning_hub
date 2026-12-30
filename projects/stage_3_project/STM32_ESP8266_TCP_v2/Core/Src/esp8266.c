#include "esp8266.h"
#include "usart.h"
#include "iwdg.h"
#include "modbus.h"
#include <stdio.h>
#include <string.h>

// DMA 接收缓冲区
static uint8_t dma_rx_buf[512];
// UART4 原始数据，包含 AT 响应和 +IPD 数据
static uint8_t uart_rx_buf[1024];
// UART4 缓冲区中尚未处理的字节数
static volatile uint16_t uart_rx_len;

// 中断只保存这批字节并重新接收。普通模式已关闭半传输中断。
static HAL_StatusTypeDef StartReceive(void)
{
    HAL_StatusTypeDef status = HAL_UARTEx_ReceiveToIdle_DMA(&huart4, dma_rx_buf, sizeof(dma_rx_buf));
    if (status == HAL_OK) __HAL_DMA_DISABLE_IT(huart4.hdmarx, DMA_IT_HT);
    return status;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *uart, uint16_t size)
{
    if (uart != &huart4) return;
    if (uart_rx_len + size <= sizeof(uart_rx_buf)) {
        memcpy(uart_rx_buf + uart_rx_len, dma_rx_buf, size);
        uart_rx_len += size;
    }
    StartReceive();
}

// 以下代码都在主循环执行。只清掉已读部分，保留中断新追加的数据。
static void RemoveBytes(uint16_t count)
{
    __disable_irq();
    uart_rx_len -= count;
    memmove(uart_rx_buf, uart_rx_buf + count, uart_rx_len);
    __enable_irq();
}

// 一对一实验：把同一个客户端发来的 Modbus 字节拼在一起。
static uint8_t modbus_request[1024];
static uint16_t modbus_request_len;
static unsigned link_id;

// 每次取一条 AT 消息或一段 +IPD 数据。数据还没收齐就留到下次。
// at_response 保存 AT 响应，解析 +IPD 时临时存放协议头。
static int ReadMessage(char *at_response)
{
    uint16_t uart_rx_len_copy = uart_rx_len;
    if (!uart_rx_len_copy) return 0;
    at_response[0] = '\0';

    // +IPD,0,12: 后面紧跟 12 个二进制字节，可以包含 0、冒号和换行。
    if (uart_rx_len_copy >= 5 && memcmp(uart_rx_buf, "+IPD,", 5) == 0) {
        uint8_t *colon = memchr(uart_rx_buf, ':', uart_rx_len_copy);
        if (!colon) return 0;
        int header_len = colon - uart_rx_buf + 1;
        unsigned id, len;
        memcpy(at_response, uart_rx_buf, header_len);
        at_response[header_len] = '\0';
        if (sscanf(at_response, "+IPD,%1u,%5u", &id, &len) != 2) return 0;
        if (uart_rx_len_copy < header_len + len) return 0;

        link_id = id;
        memcpy(modbus_request + modbus_request_len, uart_rx_buf + header_len, len);
        modbus_request_len += len;
        RemoveBytes(header_len + len);
        at_response[0] = '\0';
        return 1;
    }

    if (uart_rx_buf[0] == '>') {
        strcpy(at_response, ">");
        RemoveBytes(1);
        return 1;
    }

    uint8_t *end = memchr(uart_rx_buf, '\n', uart_rx_len_copy);
    if (!end) return 0;
    int size = end - uart_rx_buf + 1;
    if (size < 128) {
        memcpy(at_response, uart_rx_buf, size);
        at_response[size] = '\0';
        if (strstr(at_response, "CLOSED")) modbus_request_len = 0;
    }
    RemoveBytes(size);
    return 1;
}

// 发送 AT 指令或二进制回复，等待模块确认。等待时仍会接收 +IPD。
static HAL_StatusTypeDef Send(const void *data, uint16_t size, const char *expect, uint32_t timeout)
{
    if (HAL_UART_Transmit(&huart4, (uint8_t *)data, size, 1000) != HAL_OK) return HAL_ERROR;
    uint32_t start = HAL_GetTick();
    char at_response[128];
    while (HAL_GetTick() - start < timeout) {
        if (!ReadMessage(at_response)) continue;
        if (strstr(at_response, expect)) return HAL_OK;
        if (strstr(at_response, "ERROR") || strstr(at_response, "FAIL")) return HAL_ERROR;
    }
    return HAL_TIMEOUT;
}

HAL_StatusTypeDef ESP8266_Init(void)
{
    static const char *commands[] = {
        "AT\r\n",
        "ATE0\r\n",
        "AT+CWMODE_CUR=1\r\n",
        "AT+CWJAP=\"ROLY-WIFI\",\"77b52=4K\"\r\n",
        "AT+CIPMODE=0\r\n",
        "AT+CIPMUX=1\r\n",
        "AT+CIPSERVER=1,8080\r\n"
    };
    HAL_Delay(2000);  // 等待 ESP8266 上电启动
    if (StartReceive() != HAL_OK) return HAL_ERROR;
    for (unsigned int i = 0; i < sizeof(commands)/sizeof(commands[0]); i++) {
        const char *cmd = commands[i];
        HAL_IWDG_Refresh(&hiwdg);
        uint32_t timeout = strstr(cmd, "CWJAP") ? 15000 : 2000;
        HAL_StatusTypeDef status = Send(cmd, strlen(cmd), "OK\r\n", timeout);
        if (status != HAL_OK) return status;
    }
    return HAL_OK;
}

void ESP8266_Process(void)
{
    char at_response[128];
    if (modbus_request_len < 6) {
        ReadMessage(at_response);
        return;
    }

    // 本实验的请求长度高字节为 0，只读低字节。
    uint16_t msg_length = modbus_request[5];
    uint16_t frame_length = 6 + msg_length;
    if (modbus_request_len < frame_length) {
        ReadMessage(at_response);
        return;
    }

    uint8_t reply[13];  // 最长回复：读两个输入寄存器
    uint16_t reply_length = Modbus_Reply(modbus_request, frame_length, reply);
    modbus_request_len -= frame_length;
    memmove(modbus_request, modbus_request + frame_length, modbus_request_len);

    char cmd[32];
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%u,%u\r\n", link_id, (unsigned)reply_length);
    if (Send(cmd, strlen(cmd), ">", 2000) == HAL_OK)
        Send(reply, reply_length, "SEND OK", 3000);
}
