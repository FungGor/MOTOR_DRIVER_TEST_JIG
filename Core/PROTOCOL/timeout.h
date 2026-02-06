/*
 * timeout.h
 *
 *  Created on: Jan 5, 2026
 *      Author: TerenceLeung
 */

#ifndef PROTOCOL_TIMEOUT_H_
#define PROTOCOL_TIMEOUT_H_
#ifdef __cplusplus
extern "C" {
#endif
#include "main.h"
#include "stdbool.h"
#include "packet_exchange.h"

extern void TIM2_IRQHandler(void);

extern void TIM2_Init();

extern void TimeOut_Init();

extern void TIM2_Start();

extern void TIM2_Stop();

#ifdef __cplusplus
}
#endif
#endif /* PROTOCOL_TIMEOUT_H_ */
