#include "modbus.h"
#include "main.h"
#include "i2c.h"
#include "sht40.h"
#include <string.h>

// 下标 0、1 分别对应 LED、蜂鸣器，以及温度、湿度。
static uint8_t coil[2];
static uint16_t input[2];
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

// 调用方已经按 MBAP 长度取出一帧，至少 8 字节。返回应发送的字节数。
uint16_t Modbus_Reply(const uint8_t *req, uint16_t length, uint8_t *out)
{
    memcpy(out, req, 8);  // 保留事务号、单元号和功能码
    uint8_t func = req[7];
    uint8_t error = 0;

    if (func != 1 && func != 4 && func != 5) error = 1;
    else if (length != 12) error = 3;
    else {
        uint16_t addr = (req[8] << 8) | req[9];
        uint16_t value = (req[10] << 8) | req[11];

        if (func == 5) {  // 写单个线圈，成功时原样回复
            if (addr > 1) error = 2;
            else if (value != 0xFF00 && value != 0) error = 3;
            else {
                coil[addr] = (value == 0xFF00);
                HAL_GPIO_WritePin(GPIOA, addr == 0 ? LED_Pin : Buzzer_Pin,
                                  coil[addr] ? GPIO_PIN_SET : GPIO_PIN_RESET);
                memcpy(out + 8, req + 8, 4);
                return 12;
            }
        }
        // 读请求的 value 表示读取数量。
        else if (value == 0 || value > (func == 1 ? 2000 : 125)) error = 3;
        else if (addr + value > 2) error = 2;
        else if (func == 1) {  // 读线圈，每位表示一个开关
            out[5] = 4;
            out[8] = 1;
            out[9] = coil[addr];
            if (value == 2) out[9] |= coil[1] << 1;
            return 10;
        }
        else if (!sensor_ok) error = 4;
        else {  // 功能码 04，先发高字节，再发低字节
            out[8] = 2 * value;
            out[5] = 3 + out[8];
            for (int i = 0; i < value; i++) {
                uint16_t v = input[addr + i];
                out[9 + 2*i] = v >> 8;
                out[10 + 2*i] = v & 0xFF;
            }
            return 9 + out[8];
        }
    }

    // 异常响应：功能码最高位置 1，后面跟异常码。
    out[4] = 0;
    out[5] = 3;
    out[7] = func | 0x80;
    out[8] = error;
    return 9;
}
