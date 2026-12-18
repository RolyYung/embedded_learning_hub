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
#include "dma.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t rxData[32];
volatile uint16_t rxLen = 0;
volatile uint8_t rxReady = 0;
volatile uint8_t txReady = 1;
volatile uint8_t rxRestart = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint16_t Modbus_CRC16(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFU;


    // 你来补充：逐字节处理，每个字节处理 8 位
    uint8_t* temp = data;
    for(int i=0;i<len;i++){
    	uint8_t _data = *temp;
    	crc ^= _data;
    	for(int j = 0; j<8; j++){
    		if(crc & 0x0001U){
    			crc >>= 1;
				crc ^= 0xA001;
    		}else{
    			crc >>= 1;
    		}
    	}
    	temp++;
    }

    return crc;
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
  MX_DMA_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  if(HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxData, sizeof(rxData)) != HAL_OK){
	  Error_Handler();
  }else{
	  __HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	if(rxReady == 1 && txReady == 1){
		uint8_t crcValid = 0;
		if(rxLen == 8){
			volatile uint16_t calculatedCrc = Modbus_CRC16(rxData, rxLen - 2);
			volatile uint16_t frameCrc = (uint16_t)rxData[rxLen - 2]
								   | ((uint16_t)rxData[rxLen - 1] << 8);
			crcValid = (calculatedCrc == frameCrc);
		}else{
			rxRestart = 1;
			rxReady = 0;
			continue;
		}
		if(crcValid == 0){
		  rxRestart = 1;
		  rxReady = 0;
		  continue;
		}
		if(rxData[0] != 0x01){
		  rxReady = 0;
		  rxRestart = 1;
		  continue;
		}
		if(rxData[1] != 0x06){
		  rxReady = 0;
		  rxRestart = 1;
		  continue;
		}
		volatile uint16_t registerAddress = (rxData[2] << 8) | rxData[3];
		volatile uint16_t registerValue   = (rxData[4] << 8) | rxData[5];

		if(registerAddress != 0x0000){
		  rxReady = 0;
		  rxRestart = 1;
		  continue;
		}
		if(registerValue != 0 && registerValue != 1000){
		  rxReady = 0;
		  rxRestart = 1;
		  continue;
		}
		HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
		rxReady = 0;
		rxRestart = 1;
	}

	if(rxRestart == 1){
		rxRestart = 0;
		if (HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxData,sizeof(rxData)) != HAL_OK)
		{
			Error_Handler();
		}

		__HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);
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
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
	if(huart->Instance == USART1){
		rxLen = Size;
		rxReady = 1;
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
