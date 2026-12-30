/*
 * sht40.h
 *
 *  Created on: 2026年12月22日
 *      Author: rolyr
 */

#ifndef INC_SHT40_H_
#define INC_SHT40_H_

#include "stm32f1xx_hal.h"

#define SHT40_ADDRESS (0x44 << 1) // 0x88
#define SHT40_CMD_MEASURE 0xFD

typedef enum
{
    SHT40_OK = 0,
    SHT40_TX_ERROR,
    SHT40_RX_ERROR,
    SHT40_CRC_ERROR,
    SHT40_PARAM_ERROR
} SHT40_Status;

SHT40_Status SHT40_Read(
    I2C_HandleTypeDef *hi2c,
    float *temperature,
    float *humidity
);



#endif /* INC_SHT40_H_ */
