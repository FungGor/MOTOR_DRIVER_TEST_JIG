/*
 * UDHAL_UART.c
 *
 *  Created on: Dec 16, 2025
 *      Author: TerenceLeung
 */
#include "UDHAL_UART.h"

UART_HandleTypeDef huart2;
uint8_t receivedByte[1];

uint8_t UART_OFF = 0x00;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart2)
	{
		payLoadHandler(receivedByte[0]);
		HAL_UART_Receive_IT(&huart2, receivedByte, 1);
	}
}

void UART_Init()
{
	  huart2.Instance = USART2;
	  huart2.Init.BaudRate = 115200;
	  huart2.Init.WordLength = UART_WORDLENGTH_8B;
	  huart2.Init.StopBits = UART_STOPBITS_1;
	  huart2.Init.Parity = UART_PARITY_NONE;
	  huart2.Init.Mode = UART_MODE_TX_RX;
	  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	  if (HAL_UART_Init(&huart2) != HAL_OK)
	  {
	    Error_Handler();
	  }
}

uint8_t UART_DeInit()
{
    if(HAL_UART_DeInit(&huart2) == HAL_OK)
    {
    	UART_OFF = 0x01;
    }
    else if(HAL_UART_DeInit(&huart2) != HAL_OK)
    {
    	UART_OFF = 0xFF;
    }
    return UART_OFF;
}

/*The function will be triggered with UART Receive Interrupt*/
void UART_Rx_ISR()
{
	// Enable the UART Data Register not empty Interrupt
	__HAL_UART_ENABLE_IT(&huart2, UART_IT_RXNE);

	// Start the UART reception in interrupt mode
	HAL_UART_Receive_IT(&huart2, receivedByte, 1);
}

/*Start UART Transmission*/
void PacketTransmit(const uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
	/*It's better to have simulation with SWD, cJTAG debug protocol*/
	HAL_UART_Transmit(&huart2, pData, Size, Timeout);
}
