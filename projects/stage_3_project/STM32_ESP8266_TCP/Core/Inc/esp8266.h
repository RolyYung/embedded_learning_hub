#ifndef ESP8266_H
#define ESP8266_H

#include "stm32f1xx_hal.h"

// 初始化阶段在主循环上下文调用。cmd 包含行尾，timeout_ms 从发送完成后开始计时。
HAL_StatusTypeDef ESP8266_SendCommand(const char *cmd, const char *expected,
                                      uint32_t timeout_ms);

// 仅在 AT 模式下由串口接收回调调用，传入本次新增的字节。
void ESP8266_AppendResponse(const uint8_t *data, uint16_t size);

#endif
