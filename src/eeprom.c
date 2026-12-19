/*
 * eeproms.c
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */

#include "eeprom.h"

#ifdef SET_EEPROM_DATA


//------------------------------------------------------------------------------

eeprom_t eeprom_data = {0};
HAL_EEPROM_HandleTypeDef heeprom;
uint32_t eeprom_buf[EEPROM_PAGE_WORDS] = {0};
eeprom_t *edata = (eeprom_t *)&eeprom_buf;
uint16_t edata_page = EDATA_PAGE;
uint16_t edata_addr = EDATA_PAGE * EEPROM_PAGE_WORDS * sizeof(uint32_t);
bool edata_empty = false;

//------------------------------------------------------------------------------
void EEPROM_Init()
{
	heeprom.Instance = EEPROM_REGS;
	heeprom.Mode = HAL_EEPROM_MODE_TWO_STAGE;
	heeprom.ErrorCorrection = HAL_EEPROM_ECC_ENABLE;
	heeprom.EnableInterrupt = HAL_EEPROM_SERR_DISABLE;

	if (HAL_EEPROM_Init(&heeprom) != HAL_OK) devError |= devEEPROM;
	HAL_EEPROM_CalculateTimings(&heeprom, OSC_SYSTEM_VALUE);
}
//------------------------------------------------------------------------------
HAL_StatusTypeDef readEdata()
{
	HAL_StatusTypeDef ret = HAL_EEPROM_Read(&heeprom, edata_addr, eeprom_buf, EEPROM_PAGE_WORDS, EEPROM_OP_TIMEOUT);
	if (ret != HAL_OK) devError |= devEEPROM;
	return ret;
}
//------------------------------------------------------------------------------
HAL_StatusTypeDef saveEdata()
{
	HAL_StatusTypeDef ret = HAL_EEPROM_Write(&heeprom, edata_addr, eeprom_buf, EEPROM_PAGE_WORDS, HAL_EEPROM_WRITE_SINGLE, EEPROM_OP_TIMEOUT);
	if (ret != HAL_OK) devError |= devEEPROM;
	return ret;
}
//------------------------------------------------------------------------------
bool edataEmpty()
{
uint32_t zero = 0;

	if (readEdata() == HAL_OK) {
		for (uint8_t i = 0; i < (sizeof(eeprom_t) / sizeof(uint32_t)); i++) zero |= eeprom_buf[i];
	} else zero = 1;

	return (zero ? false : true);
}
//------------------------------------------------------------------------------
void makeEdata(uint16_t freq, uint8_t dev_mode, uint8_t volume, uint8_t space, uint8_t band)
{
	edata->epoch = getRTC();//epoch;
	edata->freq = freq;
	edata->dev_mode = dev_mode;
	edata->volume = volume;
	edata->space = space;
	edata->band = band;
}
//------------------------------------------------------------------------------
void restoreEdata(uint16_t *freq, uint8_t *dev_mode, uint8_t *volume, uint8_t *space, uint8_t *band)
{
	if (epoch < edata->epoch) {
		epoch = edata->epoch;
		setRTC(epoch);
	} else {
		edata->epoch = epoch;
		saveEdata();
	}

	*freq = edata->freq;
	*dev_mode = edata->dev_mode;
	*volume = edata->volume;
	*space = edata->space;
	*band = edata->band;
}
//------------------------------------------------------------------------------
bool edataPush()
{
bool ret = false;

	if (!edataEmpty()) { // page not empty
		uint8_t total_word = sizeof(eeprom_t) / sizeof(uint32_t);
		HAL_EEPROM_Erase(&heeprom, edata_addr, total_word, HAL_EEPROM_WRITE_SINGLE, EEPROM_OP_TIMEOUT);
		if (HAL_EEPROM_Read(&heeprom, edata_addr, eeprom_buf, EEPROM_PAGE_WORDS, EEPROM_OP_TIMEOUT) == HAL_OK) {
			if (!edataEmpty()) return ret;
		}
	}
	makeEdata(freq, dev_mode, volume, space, band);
	if (saveEdata() == HAL_OK) ret = true;

	return ret;
}
//------------------------------------------------------------------------------
bool edataPOP(uint16_t *freq, uint8_t *dev_mode, uint8_t *volume, uint8_t *space, uint8_t *band)
{
bool ret = false;

	if (readEdata() == HAL_OK) {
		uint16_t f;
		uint8_t d, v, s, b;
		restoreEdata(&f, &d, &v, &s, &b);
		*freq = f;
		*dev_mode = d;
		*volume = v;
		*space = s;
		*band = b;
		ret = true;
	}

	return ret;
}
//------------------------------------------------------------------------------
void prnEdata()
{
	edata_empty = edataEmpty();
	if (edata_empty)
		Report(1, "EEPROM: page %u empty\n", edata_page);
	else
		Report(1, "EEPROM: page %u not empty, epoch=%lu, freq=%u dev_mode=%u volume=%u space=%u band=%u\n",
					edata_page,
					edata->epoch, edata->freq, edata->dev_mode, edata->volume, edata->space, edata->band);edata_empty = edataEmpty();
}
//------------------------------------------------------------------------------


#endif

