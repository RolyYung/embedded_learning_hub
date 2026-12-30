#include "modbus.h"
#include "main.h"
#include "i2c.h"
#include "sht40.h"
#include <string.h>

#define REQUEST_SIZE 12  // 这三种请求均为 MBAP 头 7 字节 + 功能码 1 + 地址 2 + 数量或写入值 2
#define COIL_ON  0xFF00  // 功能码 05 规定的开启值
#define COIL_OFF 0x0000

static uint8_t coil[2];    // 线圈地址 0 为 LED，1 为蜂鸣器
static uint16_t input[2];  // 输入寄存器地址 0 为温度，1 为湿度
static uint8_t sensor_ok;

void Modbus_UpdateSensor(void)
{
    float temp, humidity;
    sensor_ok = (SHT40_Read(&hi2c2, &temp, &humidity) == SHT40_OK);
    if (!sensor_ok) return;

    // 寄存器只存整数，例如 23.56 摄氏度存为 2356。
    input[0] = (uint16_t)(int16_t)(temp * 100 + (temp >= 0 ? 0.5f : -0.5f));
    input[1] = (uint16_t)(humidity * 100 + 0.5f);
}

// 请求下标：0~5 事务号、协议号、长度 | 6 单元号 | 7 功能码 | 8~9 地址 | 10~11 数量或写入值
// 返回整帧字节数。返回 0 表示丢弃当前请求，不发送响应。
uint16_t Modbus_Reply(const uint8_t *req, uint16_t length, uint8_t *out)
{
    if (length != REQUEST_SIZE) return 0;

    uint8_t func = req[7];
    // Modbus 先发高字节，左移 8 位后再拼上低字节。
    uint16_t addr = (req[8] << 8) | req[9];
    uint16_t value = (req[10] << 8) | req[11];

    memcpy(out, req, 8);  // 复制 7 字节 MBAP 头和 1 字节功能码
    // out[4~5] 只统计从单元号开始的长度。本项目响应很短，高字节 out[4] 始终为 0。
    switch (func) {
    case 0x01:  // 读 LED 和蜂鸣器状态
        out[5] = 4;  // 单元号、功能码、数据字节数、开关状态各占 1 字节
        out[8] = 1;  // 两个开关只需两个 bit，放在同一个字节中
        out[9] = coil[addr];
        if (value == 2) out[9] |= coil[1] << 1;  // 同时读两个时，bit0 是 LED，bit1 是蜂鸣器
        return 10;  // 前 6 字节 + 长度字段指定的 4 字节

    case 0x04:  // 读温湿度，每个寄存器占两个字节
        if (!sensor_ok) return 0;  // 尚未采样成功
        out[8] = 2 * value;    // 数据字节数 = 每个寄存器 2 字节 × 读取数量
        out[5] = 3 + out[8];   // 单元号、功能码、数据字节数共 3 字节，再加实际数据
        for (int i = 0; i < value; i++) {
            uint16_t v = input[addr + i];
            out[9 + 2*i] = v >> 8;     // 高字节放在下标 9、11
            out[10 + 2*i] = v & 0xFF;  // 低字节放在下标 10、12
        }
        return 9 + out[8];  // 前 6 字节 + 3 个固定字段 + 数据，共 11 或 13 字节

    case 0x05:  // 控制 LED 或蜂鸣器，原样回复
        if (value != COIL_ON && value != COIL_OFF) return 0;
        coil[addr] = (value == COIL_ON);
        HAL_GPIO_WritePin(GPIOA, addr == 0 ? LED_Pin : Buzzer_Pin,
                          coil[addr] ? GPIO_PIN_SET : GPIO_PIN_RESET);
        memcpy(out + 8, req + 8, 4);  // 补上地址 2 字节和写入值 2 字节
        return REQUEST_SIZE;  // 写成功后原样返回请求

    default:
        return 0;
    }
}
