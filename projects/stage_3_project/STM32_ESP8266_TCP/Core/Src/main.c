/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include "sht40.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
    WAIT_HEADER,
    READ_LINK_ID,
    READ_LENGTH,
    READ_PAYLOAD
} IPD_State;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RING_BUF_SIZE 256
#define IPD_PAYLOAD_MAX 512
#define MODBUS_ADU_MAX 260

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t rx_byte;

uint8_t rx_buf[256];

volatile uint16_t rx_len = 0;

volatile uint32_t rx_overflow = 0;

volatile HAL_StatusTypeDef rx_status;
volatile HAL_StatusTypeDef tx_status;

volatile HAL_StatusTypeDef wifi_status;

volatile HAL_StatusTypeDef tcp_status = HAL_ERROR;

volatile uint8_t ring_buf[RING_BUF_SIZE];

volatile uint16_t head = 0;
volatile uint16_t tail = 0;

volatile uint32_t ring_overflow = 0;
volatile uint8_t ring_mode = 0;

volatile uint32_t total_read = 0;

IPD_State ipd_state = WAIT_HEADER;

const char ipd_header[] = "+IPD,";
uint8_t header_index = 0;

uint8_t link_id = 0;
uint8_t link_id_valid = 0;

uint16_t payload_len = 0;
uint8_t length_valid = 0;

uint8_t payload_buf[IPD_PAYLOAD_MAX];
uint16_t payload_index = 0;

volatile uint32_t ipd_packet_count = 0;

volatile uint8_t payload_ready = 0;

volatile HAL_StatusTypeDef send_status = HAL_ERROR;

volatile uint32_t send_success_count = 0;
volatile uint32_t send_error_count = 0;

volatile uint8_t led_state = 0;

volatile uint32_t modbus_request_count = 0;

uint8_t modbus_buf[MODBUS_ADU_MAX];

uint16_t modbus_index = 0;
uint8_t modbus_link_id = 0;

float temperature = 0.0f;
float humidity = 0.0f;

SHT40_Status read_status;

uint32_t sht40_last_tick = 0;

volatile uint8_t sht40_data_valid = 0;

volatile uint8_t buzzer_state = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
HAL_StatusTypeDef ESP8266_SendCommand(
    const char *cmd,
    const char *expected,
    uint32_t timeout)
{
    char snapshot[sizeof(rx_buf)];

    // 1. 清空上一次的接收数据
    __disable_irq();
    rx_len = 0;
    rx_buf[0] = '\0';
    rx_overflow = 0;
    __enable_irq();

    // 2. 发送 AT 指令
    tx_status = HAL_UART_Transmit(
        &huart4,
        (uint8_t *)cmd,
        strlen(cmd),
        1000
    );

    if (tx_status != HAL_OK)
    {
        return tx_status;
    }

    // 3. 记录开始等待的时间
    uint32_t start = HAL_GetTick();

    // 4. 等待 ESP8266 响应
    while (HAL_GetTick() - start < timeout)
    {
        // 获取当前接收数据的快照
        __disable_irq();
        memcpy(snapshot, rx_buf, rx_len + 1);
        uint32_t overflow = rx_overflow;
        __enable_irq();

        if (overflow != 0)
        {
            return HAL_ERROR;
        }

        if (strstr(snapshot, "\r\nERROR\r\n") != NULL)
        {
            return HAL_ERROR;
        }

        if (strstr(snapshot, expected) != NULL)
        {
            return HAL_OK;
        }
    }

    // 5. 等待超时
    return HAL_TIMEOUT;
}

HAL_StatusTypeDef ESP8266_WiFi_Init(void)
{
    HAL_StatusTypeDef status;

    status = ESP8266_SendCommand(
        "AT\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    status = ESP8266_SendCommand(
        "ATE0\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    status = ESP8266_SendCommand(
        "AT+CWMODE_CUR=1\r\n", "\r\nOK\r\n", 1000);

    if (status != HAL_OK)
        return status;

    status = ESP8266_SendCommand(
        "AT+CWJAP_CUR=\"ROLY-WIFI\",\"77b52=4K\"\r\n",
        "\r\nOK\r\n",
        20000);

    if (status != HAL_OK)
        return status;

    return ESP8266_SendCommand(
        "AT+CIFSR\r\n", "\r\nOK\r\n", 1000);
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

    return ESP8266_SendCommand(
        "AT+CIPSERVER=1,8080\r\n",
        "\r\nOK\r\n", 1000);
}

void RingBuffer_Write(uint8_t data)
{
    uint16_t next = (head + 1) % RING_BUF_SIZE;

    if (next == tail)
    {
        ring_overflow++;
        return;
    }

    ring_buf[head] = data;
    head = next;
}

uint8_t RingBuffer_Read(uint8_t *data)
{
    if (head == tail)
    {
        return 0;
    }

    *data = ring_buf[tail];
    tail = (tail + 1) % RING_BUF_SIZE;

    return 1;
}

void ESP8266_ParseByte(uint8_t byte)
{
    switch (ipd_state)
    {
        case WAIT_HEADER:

            if (byte == ipd_header[header_index])
            {
                header_index++;

                if (header_index == 5)
                {
                    header_index = 0;

                    link_id = 0;
                    link_id_valid = 0;

                    ipd_state = READ_LINK_ID;
                }
            }
            else
            {
                header_index = (byte == '+') ? 1 : 0;
            }

            break;

        case READ_LINK_ID:

            if (byte >= '0' && byte <= '4'
                && link_id_valid == 0)
            {
                link_id = byte - '0';
                link_id_valid = 1;
            }
            else if (byte == ',' && link_id_valid == 1)
            {
                payload_len = 0;
                length_valid = 0;

                ipd_state = READ_LENGTH;
            }
            else
            {
                ipd_state = WAIT_HEADER;
            }

            break;

        case READ_LENGTH:

            if (byte >= '0' && byte <= '9')
            {
                uint32_t next_len =
                    payload_len * 10U + (byte - '0');

                if (next_len > IPD_PAYLOAD_MAX)
                {
                    ipd_state = WAIT_HEADER;
                    break;
                }

                payload_len = next_len;
                length_valid = 1;
            }
            else if (byte == ':' && length_valid == 1
                     && payload_len > 0)
            {
                payload_index = 0;
                ipd_state = READ_PAYLOAD;
            }
            else
            {
                ipd_state = WAIT_HEADER;
            }

            break;

        case READ_PAYLOAD:

            payload_buf[payload_index] = byte;
            payload_index++;

            if (payload_index == payload_len)
            {
                ipd_packet_count++;

                payload_ready = 1;  // 新增

                ipd_state = WAIT_HEADER;
            }

            break;

        default:

            header_index = 0;
            ipd_state = WAIT_HEADER;

            break;
    }
}

HAL_StatusTypeDef ESP8266_WaitResponse(
    const char *expected,
    uint32_t timeout)
{
    uint8_t byte;
    char response[128] = {0};
    uint16_t index = 0;

    uint32_t start = HAL_GetTick();

    while (HAL_GetTick() - start < timeout)
    {
        if (RingBuffer_Read(&byte))
        {
            IPD_State old_state = ipd_state;

            ESP8266_ParseByte(byte);

            if (old_state != WAIT_HEADER ||
                ipd_state != WAIT_HEADER ||
                header_index != 0)
            {
                index = 0;
                response[0] = '\0';
                continue;
            }

            if (index >= sizeof(response) - 1)
            {
                memmove(response, response + 64,
                        index - 64);
                index -= 64;
            }

            response[index++] = (char)byte;
            response[index] = '\0';

            if (strstr(response, "\r\nERROR\r\n") ||
                strstr(response, "\r\nSEND FAIL\r\n"))
            {
                return HAL_ERROR;
            }

            if (strstr(response, expected))
            {
                return HAL_OK;
            }
        }
    }

    return HAL_TIMEOUT;
}

HAL_StatusTypeDef ESP8266_TCP_Send(
    uint8_t id,
    const uint8_t *data,
    uint16_t len)
{
    char cmd[40];
    HAL_StatusTypeDef status;

    if (id > 4 || data == NULL ||
        len == 0 || len > IPD_PAYLOAD_MAX)
    {
        return HAL_ERROR;
    }

    // 1. 生成 AT+CIPSEND 指令
    snprintf(cmd, sizeof(cmd),
             "AT+CIPSEND=%u,%u\r\n",
             (unsigned int)id,
             (unsigned int)len);

    // 2. 发送 AT 指令
    status = HAL_UART_Transmit(
        &huart4,
        (uint8_t *)cmd,
        strlen(cmd),
        1000
    );

    if (status != HAL_OK)
        return status;

    // 3. 等待 ESP8266 准备接收数据
    status = ESP8266_WaitResponse(">", 3000);

    if (status != HAL_OK)
        return status;

    // 4. 发送实际数据
    status = HAL_UART_Transmit(
        &huart4,
        (uint8_t *)data,
        len,
        1000
    );

    if (status != HAL_OK)
        return status;

    // 5. 等待发送结果
    return ESP8266_WaitResponse(
        "\r\nSEND OK\r\n", 5000);
}

uint16_t Modbus_TCP_Process(
    const uint8_t *req,
    uint16_t req_len,
    uint8_t *resp)
{
    uint8_t func = req[7];
    uint8_t error = 0;

    modbus_request_count++;

    // 复制 MBAP 报文头
    memcpy(resp, req, 7);

    resp[7] = func;

    switch (func)
    {

        // 读取线圈状态
        case 0x01:
        {
            if (req_len != 12)
            {
                error = 0x03;
                break;
            }

            uint16_t address =
                (req[8] << 8) | req[9];

            uint16_t quantity =
                (req[10] << 8) | req[11];

            if (quantity == 0 || quantity > 2000)
            {
                error = 0x03;
                break;
            }

            if ((uint32_t)address + quantity > 2)
            {
                error = 0x02;
                break;
            }

            uint8_t coil_states[2] = {
                led_state,
                buzzer_state
            };

            uint8_t coil_data = 0;

            for (uint16_t i = 0; i < quantity; i++)
            {
                coil_data |=
                    (coil_states[address + i] & 0x01) << i;
            }

            resp[4] = 0x00;
            resp[5] = 0x04;

            resp[8] = 0x01;
            resp[9] = coil_data;

            return 10;
        }
        // 读取输入寄存器
        case 0x04:
        {
            if (req_len != 12)
            {
                error = 0x03;
                break;
            }

            uint16_t address =
                (req[8] << 8) | req[9];

            uint16_t quantity =
                (req[10] << 8) | req[11];

            // 检查读取数量
            if (quantity == 0 || quantity > 125)
            {
                error = 0x03;
                break;
            }

            // 检查寄存器地址范围
            if ((uint32_t)address + quantity > 2)
            {
                error = 0x02;
                break;
            }

            // 检查温湿度数据是否有效
            if (!sht40_data_valid)
            {
                error = 0x04;
                break;
            }

            // 温度乘以100并四舍五入
            float scaled_temp = temperature * 100.0f;

            int16_t temp_value = (int16_t)(
                scaled_temp >= 0 ?
                scaled_temp + 0.5f :
                scaled_temp - 0.5f
            );

            // 湿度乘以100并四舍五入
            uint16_t humi_value =
                (uint16_t)(humidity * 100.0f + 0.5f);

            // 输入寄存器映射
            uint16_t registers[2];

            registers[0] = (uint16_t)temp_value;
            registers[1] = humi_value;

            // 设置 MBAP 长度
            uint16_t mbap_len = 3 + quantity * 2;

            resp[4] = mbap_len >> 8;
            resp[5] = mbap_len & 0xFF;

            // 设置数据字节数
            resp[8] = quantity * 2;

            // 填充寄存器数据
            for (uint16_t i = 0; i < quantity; i++)
            {
                uint16_t value = registers[address + i];

                resp[9 + i * 2] = value >> 8;
                resp[10 + i * 2] = value & 0xFF;
            }

            return 9 + quantity * 2;
        }

        case 0x05:
        {
            if (req_len != 12)
            {
                error = 0x03;
                break;
            }

            uint16_t address =
                (req[8] << 8) | req[9];

            uint16_t value =
                (req[10] << 8) | req[11];

            if (address > 0x0001)
            {
                error = 0x02;
                break;
            }

            if (value != 0xFF00 &&
                value != 0x0000)
            {
                error = 0x03;
                break;
            }

            uint8_t state = (value == 0xFF00);

            // LED 控制
            if (address == 0x0000)
            {
                led_state = state;

                HAL_GPIO_WritePin(
                    GPIOA,
                    GPIO_PIN_3,
                    led_state ?
                        GPIO_PIN_SET : GPIO_PIN_RESET
                );
            }

            // 蜂鸣器控制
            else if (address == 0x0001)
            {
                buzzer_state = state;

                HAL_GPIO_WritePin(
					GPIOA,
					GPIO_PIN_6,
					buzzer_state ? GPIO_PIN_SET : GPIO_PIN_RESET
				);
            }

            memcpy(resp + 8, req + 8, 4);

            return 12;
        }

        default:
            error = 0x01;
            break;
    }



    // Modbus 异常响应
    resp[4] = 0x00;
    resp[5] = 0x03;
    resp[7] = func | 0x80;
    resp[8] = error;

    return 9;
}

void Modbus_TCP_Feed(
    uint8_t id,
    const uint8_t *data,
    uint16_t len)
{
    if (modbus_index != 0 &&
        modbus_link_id != id)
    {
        modbus_index = 0;
    }

    modbus_link_id = id;

    for (uint16_t i = 0; i < len; i++)
    {
        if (modbus_index >= MODBUS_ADU_MAX)
        {
            modbus_index = 0;
        }

        modbus_buf[modbus_index++] = data[i];

        if (modbus_index < 6)
        {
            continue;
        }

        uint16_t mbap_len =
            (modbus_buf[4] << 8) |
             modbus_buf[5];

        // 检查协议编号和报文长度
        if (modbus_buf[2] != 0 ||
            modbus_buf[3] != 0 ||
            mbap_len < 2 ||
            mbap_len > 254)
        {
            modbus_index = 0;
            return;
        }

        uint16_t frame_len = 6 + mbap_len;

        if (modbus_index == frame_len)
        {
            uint8_t response[MODBUS_ADU_MAX];

            uint16_t response_len =
                Modbus_TCP_Process(
                    modbus_buf,
                    frame_len,
                    response
                );

            modbus_index = 0;

            send_status = ESP8266_TCP_Send(
                id,
                response,
                response_len
            );

            if (send_status == HAL_OK)
            {
                send_success_count++;
            }
            else
            {
                send_error_count++;
            }
        }
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_UART4_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */

  HAL_Delay(2000);

  rx_status = HAL_UART_Receive_IT(
      &huart4,
      &rx_byte,
      1
  );

  if (rx_status == HAL_OK)
  {
      wifi_status = ESP8266_WiFi_Init();
  }
  else
  {
      wifi_status = rx_status;
  }

  if (wifi_status == HAL_OK)
  {
      tcp_status = ESP8266_TCP_Server_Init();
  }

  if (tcp_status == HAL_OK)
  {
      ring_mode = 1;
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  uint8_t byte;

	      while (!payload_ready &&
	             RingBuffer_Read(&byte))
	      {
	          total_read++;

	          ESP8266_ParseByte(byte);
	      }

	      if (payload_ready)
	      {
	          uint8_t request_buf[IPD_PAYLOAD_MAX];

	          uint16_t request_len = payload_len;
	          uint8_t request_id = link_id;

	          memcpy(
	              request_buf,
	              payload_buf,
	              request_len
	          );

	          payload_ready = 0;

	          Modbus_TCP_Feed(
	              request_id,
	              request_buf,
	              request_len
	          );
	      }

	      if (HAL_GetTick() - sht40_last_tick >= 1000)
	      {
	          sht40_last_tick = HAL_GetTick();

	          read_status = SHT40_Read(
	              &hi2c2,
	              &temperature,
	              &humidity
	          );

	          sht40_data_valid = (read_status == SHT40_OK);
	      }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == UART4)
    {
        if (ring_mode == 1)
        {
            RingBuffer_Write(rx_byte);
        }
        else
        {
            if (rx_len < sizeof(rx_buf) - 1)
            {
                rx_buf[rx_len] = rx_byte;
                rx_len++;
                rx_buf[rx_len] = '\0';
            }
            else
            {
                rx_overflow++;
            }
        }

        rx_status = HAL_UART_Receive_IT(
            &huart4, &rx_byte, 1);
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
