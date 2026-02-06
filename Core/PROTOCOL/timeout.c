/*
 * timeout.c
 *
 *  Created on: Jan 5, 2026
 *      Author: TerenceLeung
 */
#include "timeout.h"
#include "stm32f1xx_hal.h"

TIM_HandleTypeDef htim2;

static packetProtocolHandle_t timeoutHandle =
{
		TIM2_Start,
		TIM2_Stop
};

void TIM2_IRQHandler(void)
{
	if(TIM2->SR & TIM_SR_UIF)
	{
		STM32MCP_timeoutHandler();
		TIM2->SR &= ~TIM_SR_UIF;
	}
}

void TimeOut_Init()
{
	packetProtocol_registerTimeout(&timeoutHandle);
}

void TIM2_Init()
{
	  /* USER CODE BEGIN TIM2_Init 0 */

	  /* USER CODE END TIM2_Init 0 */

	  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	  TIM_MasterConfigTypeDef sMasterConfig = {0};

	  /* USER CODE BEGIN TIM2_Init 1 */
	  /* USER CODE END TIM2_Init 1 */
	  htim2.Instance = TIM2;
	  htim2.Init.Prescaler = 1000;
	  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
	  htim2.Init.Period = 28800;
	  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
	  {
	    Error_Handler();
	  }
	  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
	  {
	    Error_Handler();
	  }
	  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
	  {
	    Error_Handler();
	  }
	  /* USER CODE BEGIN TIM2_Init 2 */
	  /* USER CODE END TIM2_Init 2 */
}

void TIM2_Start()
{
	HAL_TIM_Base_Start_IT(&htim2);
}

void TIM2_Stop()
{
	HAL_TIM_Base_Stop_IT(&htim2);
}
