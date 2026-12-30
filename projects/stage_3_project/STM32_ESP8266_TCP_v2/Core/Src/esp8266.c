#include "esp8266.h"
#include "usart.h"
#include "iwdg.h"
#include "modbus.h"
#include <stdio.h>
#include <string.h>

// dma 接收缓存区
static uint8_t dma_buf[512];
// tcp数据缓存区
static uint8_t rx[1024];
// tcp接收数据量
static volatile uint16_t received;
// tcp接收报错
static volatile uint8_t rx_error;

// 中断只保存这批字节并重新接收。普通模式已关闭半传输中断。
static HAL_StatusTypeDef StartReceive(void)
{
    HAL_StatusTypeDef status = HAL_UARTEx_ReceiveToIdle_DMA(&huart4, dma_buf, sizeof(dma_buf));
    if (status == HAL_OK) __HAL_DMA_DISABLE_IT(huart4.hdmarx, DMA_IT_HT);
    return status;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *uart, uint16_t size)
{
    if (uart != &huart4) return;
    if (received + size <= sizeof(rx)) {
        memcpy(rx + received, dma_buf, size);
        received += size;
    } else rx_error = 1;
    if (StartReceive() != HAL_OK) rx_error = 1;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart == &huart4) rx_error = 1;
}

// 以下代码都在主循环执行。只清掉已读部分，保留中断新追加的数据。
static void RemoveBytes(uint16_t count)
{
    __disable_irq();
    received -= count;
    memmove(rx, rx + count, received);
    __enable_irq();
}

// 一对一实验：把同一个客户端发来的 Modbus 字节拼在一起。
static uint8_t request[1024];
static uint16_t used;
static unsigned link_id;

// 每次取一条 AT 消息或一段 +IPD 数据。数据还没收齐就留到下次。
static int ReadMessage(char *line)
{
    uint16_t n = received;
    if (rx_error) Error_Handler();  // 接收失步，停止喂狗，复位后重新连接
    if (!n) return 0;
    line[0] = '\0';

    if (rx[0] == ' ') {  // 某些固件在 > 后多发一个空格
        RemoveBytes(1);
        return 1;
    }
    if (rx[0] == '>') {
        strcpy(line, ">");
        RemoveBytes(1);
        return 1;
    }
    // +IPD,0,12: 后面紧跟 12 个二进制字节，可以包含 0、冒号和换行。
    if (n >= 5 && memcmp(rx, "+IPD,", 5) == 0) {
        uint8_t *colon = memchr(rx, ':', n);
        if (!colon) return 0;
        int header = colon - rx + 1;
        unsigned id, len;
        if (header > 16) Error_Handler();
        memcpy(line, rx, header);
        line[header] = '\0';
        if (sscanf(line, "+IPD,%1u,%5u", &id, &len) != 2 ||
            id > 4 || len > 512) Error_Handler();
        if (n < header + len) return 0;

        if (id != link_id) used = 0;
        link_id = id;
        if (used + len > sizeof(request)) Error_Handler();
        memcpy(request + used, rx + header, len);
        used += len;
        RemoveBytes(header + len);
        line[0] = '\0';
        return 1;
    }

    uint8_t *end = memchr(rx, '\n', n);
    if (!end) return 0;
    int size = end - rx + 1;
    if (size < 128) {
        memcpy(line, rx, size);
        line[size] = '\0';
        if (strstr(line, "CLOSED")) used = 0;
    }
    RemoveBytes(size);
    return 1;
}

// 发送 AT 指令或二进制回复，等待模块确认。等待时仍会接收 +IPD。
static HAL_StatusTypeDef Send(const void *data, uint16_t size, const char *expect, uint32_t timeout)
{
    if (HAL_UART_Transmit(&huart4, (uint8_t *)data, size, 1000) != HAL_OK) return HAL_ERROR;
    uint32_t start = HAL_GetTick();
    char line[128];
    while (HAL_GetTick() - start < timeout) {
        if (!ReadMessage(line)) continue;
        if (strstr(line, expect)) return HAL_OK;
        if (strstr(line, "ERROR") || strstr(line, "FAIL")) return HAL_ERROR;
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
    char line[128];
    if (used < 6) {
        ReadMessage(line);
        return;
    }

    // MBAP 前 6 字节包含事务号、协议号和后续长度。
    uint16_t length = (request[4] << 8) | request[5];
    if (request[2] || request[3] || length < 2 || length > 254) {
        used = 0;
        return;
    }
    uint16_t frame = 6 + length;
    if (used < frame) {
        ReadMessage(line);
        return;
    }

    uint8_t reply[13];  // 最长回复：读两个输入寄存器
    uint16_t size = Modbus_Reply(request, frame, reply);
    used -= frame;
    memmove(request, request + frame, used);
    if (size == 0) return;  // 已移除当前帧，不发送回复

    char cmd[32];
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%u,%u\r\n", link_id, (unsigned)size);
    if (Send(cmd, strlen(cmd), ">", 2000) == HAL_OK)
        Send(reply, size, "SEND OK", 3000);
}
