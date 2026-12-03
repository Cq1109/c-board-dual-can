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
#include "can.h"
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
#define CAN1_TX_ID 0x100
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t can1_fifo0_flg=0;
uint32_t can1_fifo0_rx_id=0;
uint8_t can1_fifo0_rx_datas[8];

volatile uint8_t can2_fifo0_flg=0;
uint32_t can2_fifo0_rx_id=0;
uint8_t can2_fifo0_rx_datas[8];

uint32_t last_tick=0;

uint8_t tx_datas[8]={0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void Filter_Init()
{
	CAN_FilterTypeDef sFilterCfg={0};
	
	sFilterCfg.FilterActivation=CAN_FILTER_ENABLE;
	sFilterCfg.FilterFIFOAssignment=CAN_FilterFIFO0;
	sFilterCfg.FilterMode=CAN_FILTERMODE_IDMASK;
	sFilterCfg.FilterScale=CAN_FILTERSCALE_32BIT;
	sFilterCfg.SlaveStartFilterBank=14;
	
	sFilterCfg.FilterBank=0;
	sFilterCfg.FilterIdHigh=0x0000;
	sFilterCfg.FilterIdLow=0x0000;
	sFilterCfg.FilterMaskIdHigh=0x0000;
	sFilterCfg.FilterMaskIdLow=0x0000;
	if(HAL_CAN_ConfigFilter(&hcan1,&sFilterCfg) !=HAL_OK)Error_Handler();
	
	sFilterCfg.FilterBank=14;
	sFilterCfg.FilterIdHigh=0x4000;
	sFilterCfg.FilterIdLow=0x0000;
	sFilterCfg.FilterMaskIdHigh=0xFFE0;
	sFilterCfg.FilterMaskIdLow=0x0000;
	if(HAL_CAN_ConfigFilter(&hcan2,&sFilterCfg) !=HAL_OK)Error_Handler();
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	CAN_RxHeaderTypeDef Header;
	uint8_t Datas[8];
	if(hcan->Instance==CAN1){
		HAL_CAN_GetRxMessage(hcan,CAN_FILTER_FIFO0,&Header,Datas);
		can1_fifo0_rx_id=Header.StdId;
		for(int i=0;i<8;i++)can1_fifo0_rx_datas[i]=Datas[i];
		can1_fifo0_flg=1;
		HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
	}
	else if(hcan->Instance==CAN2){
		HAL_CAN_GetRxMessage(hcan,CAN_FILTER_FIFO0,&Header,Datas);
		can2_fifo0_rx_id=Header.StdId;
		for(int i=0;i<8;i++)can2_fifo0_rx_datas[i]=Datas[i];
		can2_fifo0_flg=1;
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
  MX_CAN1_Init();
  MX_CAN2_Init();
  /* USER CODE BEGIN 2 */
  Filter_Init();
  HAL_CAN_Start(&hcan1);

  HAL_CAN_Start(&hcan2);
  HAL_CAN_ActivateNotification(&hcan2,CAN_IT_RX_FIFO0_MSG_PENDING);
  
//  if(HAL_CAN_Start(&hcan1)!=HAL_OK){
//	Error_Handler();
//  }
//  if(HAL_CAN_Start(&hcan2)!=HAL_OK){
//	Error_Handler();
//  }
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
	  if(HAL_GetTick()-last_tick>=1000)
	  {
		 CAN_TxHeaderTypeDef TxHeader={0};
		 TxHeader.StdId=0x100;
		 TxHeader.IDE=CAN_ID_STD;
		 TxHeader.RTR=CAN_RTR_DATA;
		 TxHeader.DLC=8;
		 TxHeader.TransmitGlobalTime=DISABLE;
		 uint32_t TxMailbox;
		 HAL_CAN_AddTxMessage(&hcan1,&TxHeader,tx_datas,&TxMailbox);
		 last_tick = HAL_GetTick();
		 
		 
	  }
	  
	  if(can2_fifo0_flg==1){
		if(can2_fifo0_rx_id==0x200){
			CAN_TxHeaderTypeDef TxHeader={0};
			TxHeader.StdId=0x201;
			TxHeader.IDE=CAN_ID_STD;
			TxHeader.RTR=CAN_RTR_DATA;
			TxHeader.DLC=8;
			TxHeader.TransmitGlobalTime=DISABLE;
			uint32_t TxMailbox;
			HAL_CAN_ActivateNotification(&hcan2,CAN_IT_RX_FIFO0_MSG_PENDING);
			HAL_CAN_AddTxMessage(&hcan2,&TxHeader,can2_fifo0_rx_datas,&TxMailbox);
		}
		can2_fifo0_flg=0;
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 6;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
