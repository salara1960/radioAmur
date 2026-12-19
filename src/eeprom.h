/*
 * eeproms.h
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */

#ifndef EEPROM_H_
#define EEPROM_H_

#include "func.h"

#ifdef SET_EEPROM_DATA

	#define EEPROM_OP_TIMEOUT 100000
	#define EEPROM_PAGE_WORDS 32
	#define EEPROM_PAGE_COUNT 64
	#define EDATA_PAGE        (EEPROM_PAGE_COUNT - 1)

	#pragma pack(push,1)
	typedef struct
	{
		uint32_t epoch;
		uint16_t freq;
		uint8_t dev_mode;
		uint8_t volume;
		uint8_t space;
		uint8_t band;
		uint16_t empty;
	} eeprom_t;
	#pragma pack(pop)


	extern eeprom_t eeprom_data;
	extern HAL_EEPROM_HandleTypeDef heeprom;
	extern uint32_t eeprom_buf[EEPROM_PAGE_WORDS];
	extern eeprom_t *edata;
	extern uint16_t edata_page;
	extern uint16_t edata_addr;
	extern bool edata_empty;

	extern uint16_t freq;
	extern uint8_t dev_mode, volume, space, band;


	//------------------------------------------------------------------------------
	void EEPROM_Init();
	HAL_StatusTypeDef readEdata();
	HAL_StatusTypeDef saveEdata();
	bool edataEmpty();
	void makeEdata(uint16_t freq, uint8_t dev_mode, uint8_t volume, uint8_t space, uint8_t band);
	void restoreEdata(uint16_t *freq, uint8_t *dev_mode, uint8_t *volume, uint8_t *space, uint8_t *band);
	bool edataPush();
	bool edataPOP(uint16_t *freq, uint8_t *dev_mode, uint8_t *volume, uint8_t *space, uint8_t *band);
	void prnEdata();

#endif

#endif /* EEPROM_H_ */
