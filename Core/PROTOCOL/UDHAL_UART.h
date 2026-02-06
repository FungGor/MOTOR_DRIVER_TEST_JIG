/*
 * UDHAL_UART.h
 *
 *  Created on: Dec 16, 2025
 *      Author: TerenceLeung
 */

#ifndef PROTOCOL_UDHAL_UART_H_
#define PROTOCOL_UDHAL_UART_H_
#ifdef __cplusplus
extern "C" {
#endif
#include "main.h"
#include "packet_exchange.h"

extern void UART_Init();

extern uint8_t UART_DeInit();

extern void UART_Rx_ISR();

extern void PacketTransmit(const uint8_t *pData, uint16_t Size, uint32_t Timeout);

#ifdef __cplusplus
}
#endif
#endif /* PROTOCOL_UDHAL_UART_H_ */
