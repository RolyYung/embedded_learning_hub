/*
 * sht40.c
 *
 *  Created on: 2026年12月22日
 *      Author: rolyr
 */

#include "sht40.h"

static uint8_t SHT40_CRC8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;

    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= data[i];

        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x31;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    return crc;
}

SHT40_Status SHT40_Read(
    I2C_HandleTypeDef *hi2c,
    float *temperature,
    float *humidity
){
	if (hi2c == NULL ||
	    temperature == NULL ||
	    humidity == NULL)
	{
	    return SHT40_PARAM_ERROR;
	}

	HAL_StatusTypeDef status;
	uint8_t cmd = SHT40_CMD_MEASURE;
	status = HAL_I2C_Master_Transmit(
			  hi2c,
			  SHT40_ADDRESS,
	          &cmd,
	          1,
	          100
	      );
	if(status != HAL_OK){
		return SHT40_TX_ERROR;
	}

	HAL_Delay(10);
	uint8_t rx_buf[6] = {0};
	status = HAL_I2C_Master_Receive(
			  hi2c,
			  SHT40_ADDRESS,
	          rx_buf,
	          6,
	          100
	      );
	if(status != HAL_OK){
		return SHT40_RX_ERROR;
	}


	uint16_t raw_temp = (rx_buf[0] << 8) | rx_buf[1];
	uint16_t raw_humi = (rx_buf[3] << 8) | rx_buf[4];

	uint8_t crc_temp = SHT40_CRC8(&rx_buf[0], 2);
	uint8_t crc_humi = SHT40_CRC8(&rx_buf[3], 2);
	uint8_t crc_ok =
		  (crc_temp == rx_buf[2]) &&
		  (crc_humi == rx_buf[5]);

	if(crc_ok != 1){
		return SHT40_CRC_ERROR;
	}

	*temperature = -45.0f + 175.0f * raw_temp / 65535.0f;
	*humidity = -6.0f + 125.0f * raw_humi / 65535.0f;

	if (*humidity < 0.0f)
	  *humidity = 0.0f;

	if (*humidity > 100.0f)
	  *humidity = 100.0f;

	return SHT40_OK;

}
