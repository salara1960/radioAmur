/*
 * air.c
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */
#include "air.h"

#ifdef SET_AIR
	USART_HandleTypeDef husart1 = {0};
	USART_HandleTypeDef *airPort = NULL;
	char rx_air[BUFFER_LENGTH] = {0};
	char buf_air[BUFFER_LENGTH] = {0};
	uint8_t rx_uk = 0;
	//static char shex[64] = {0};
	bool air_done = false;


	void airSend(char *st)
	{
		toUppers(st);
		HAL_USART_Print(airPort, st, USART_TIMEOUT_DEFAULT);
		Report(0, "%s", st);//, prnHex(st));
	}
	//------------------------------------------------------------------------------
	/*
	char *prnHex(char *st)
	{
		memset(shex, 0, sizeof(shex));
		int len = strlen(st), dl = sizeof(shex) / 3;

		for (int i = 0; i < (len <= dl) ? len : dl; i++)
			sprintf(st+strlen(st), " %02X", *(uint8_t *)(st + i));

		return shex;
	}
	*/
	//------------------------------------------------------------------------------
	void toUppers(char *st)
	{
	    for (int i = 0; i < strlen(st); i++) *(st + i) = toupper(*(st + i));
	}
	//-----------------------------------------------------------------------------
#endif

