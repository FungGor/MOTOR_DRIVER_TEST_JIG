/*
 * lowpower.c
 *
 *  Created on: Jan 7, 2026
 *      Author: TerenceLeung
 */
#include "lowpower.h"
#include "UDHAL_UART.h"
#include "stm32f1xx_hal.h"

uint8_t GET_RESET_SOURCE()
{
	uint8_t rst_source = 0xFF;
	if(__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST))
	{
		rst_source = 0x7F;
	}
	else if(__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST))
	{
		rst_source = 0x7C;
	}
	else if(__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST))
	{
		rst_source = 0x7B;
	}
	else if(__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST))
	{
		rst_source = 0x7E;
	}
	else if(__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST))
	{
		rst_source = 0x7D;
	}
	return rst_source;
}

void ShuntDownTask()
{
	if(UART_DeInit() == 0x01)
	{
		/*Suspend System Tick*/
		HAL_SuspendTick();
		/*Starts Power Off*/
		HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON,PWR_STOPENTRY_WFI);
	}
	else if(UART_DeInit() == 0xFF)
	{
        /*Fuck Off*/
    	/*System Shutdown Fails*/
    	/*What Happens if UART cannot de-init ??*/
	}
}

void bootStart()
{
	/* Reset all the system peripherals ! Reset the program counter! You could de-active EXTI First
	 * Resume RTOS tasks !
	 * */
	SystemClock_Config();
	HAL_ResumeTick();
	HAL_NVIC_SystemReset();
}
