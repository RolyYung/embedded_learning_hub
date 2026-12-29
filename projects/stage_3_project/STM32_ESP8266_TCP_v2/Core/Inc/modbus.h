#ifndef MODBUS_H
#define MODBUS_H

#include <stdint.h>

void Modbus_UpdateSensor(void);
uint16_t Modbus_Reply(const uint8_t *request, uint16_t length, uint8_t *reply);

#endif
