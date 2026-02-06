/*
 * lowpower.h
 *
 *  Created on: Jan 7, 2026
 *      Author: TerenceLeung
 */

#ifndef POWER_MODE_LOWPOWER_H_
#define POWER_MODE_LOWPOWER_H_
#ifdef __cplusplus
extern "C" {
#endif
#include "main.h"
#include "stdint.h"

extern uint8_t GET_RESET_SOURCE();

extern void ShuntDownTask();

extern void bootStart();

#ifdef __cplusplus
}
#endif
#endif /* POWER_MODE_LOWPOWER_H_ */
