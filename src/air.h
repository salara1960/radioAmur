/*
 * air.h
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */

#ifndef AIR_H_
#define AIR_H_

#include "func.h"

#ifdef SET_AIR

	extern USART_HandleTypeDef husart1;
	extern USART_HandleTypeDef *airPort;
	extern char rx_air[BUFFER_LENGTH];
	extern char buf_air[BUFFER_LENGTH];
	extern uint8_t rx_uk;
	extern bool air_done;


	void airSend(char *st);
	//char *prnHex(char *st);
	void toUppers(char *st);

#endif

#endif /* AIR_H_ */
