
#include "mpr121.h"


#ifdef SET_MPR121

const uint32_t min_wait_ms = 500;
const uint32_t max_wait_ms = 5000;

uint32_t tmr_ctrl = 0;
int8_t who = none_play;
uint16_t kc = 0;
uint32_t porog_time = 0;

I2C_HandleTypeDef *portKBD = &hi2c;
uint8_t cntKBD = 0;
volatile uint16_t kbdCode = 0;
volatile uint32_t kbdCnt = 0;
volatile uint16_t kbdPress = 0;
uint8_t kbdRdy = 1;
bool kbdPresent = false;
bool kbdInitOk = false;
int16_t kbdAddr = 0;
bool kbdEnable = false;

//******************************************************************************************
HAL_StatusTypeDef _I2C_Init(void)
{
    irqKBD();

	hi2c.Instance = I2C_1;
	hi2c.Init.Mode = HAL_I2C_MODE_MASTER;

	hi2c.Init.DigitalFilter = I2C_DIGITALFILTER_1CLOCKCYCLES;//I2C_DIGITALFILTER_OFF;
	hi2c.Init.AnalogFilter = I2C_ANALOGFILTER_DISABLE;
	hi2c.Init.AutoEnd = I2C_AUTOEND_ENABLE;//DISABLE;

	// Настройка частоты - 400/100 KHz
	// HIGH : (PRESC + 1) * 31,25 ns = 312,5 * (SCLH + 1) = 1250 ns
	// LOW  : (PRESC + 1) * 31,25 ns = 312,5 * (SCLL + 1) = 1250 ns
	// HIGH + LOW = 1250 + 1250 = 2500 ns -> 400 KHz
	// HIGH + LOW = 5000 + 5000 = 10000 ns > 100 KHz
	hi2c.Clock.PRESC = 9;
	hi2c.Clock.SCLDEL = 1;
	hi2c.Clock.SDADEL = 1;
	hi2c.Clock.SCLH = 3;//14 ~ 98KHz;//15 ~ 90KHz;//3 ~ 400KHz;//7 ~ 200 KHz
	hi2c.Clock.SCLL = 3;//14 ~ 98KHz;//15 ~ 90KHz;//3 ~ 400KHz;

	return HAL_I2C_Init(&hi2c);
}
//------------------------------------------------------------------------------
void irqKBD()
{
	// support IRQ from MPR121 PORT0.3 на плате ELBEAR ACE-NANO
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = KBD_INT_PIN;
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_INPUT;
    GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP;
    HAL_GPIO_Init(KBD_INT_PORT, &GPIO_InitStruct);
    HAL_GPIO_InitInterruptLine(GPIO_MUX_PORT0_3_LINE_3, GPIO_INT_MODE_FALLING);
}
//------------------------------------------------------------------------------
void chkErrKBD(HAL_StatusTypeDef ret)
{
	if (ret != HAL_OK) devError |= devKBD; else devError &= ~devKBD;
}
//-------------------------------------------------------------------------------------------
void kbdWriteRegs(uint8_t reg, uint8_t *data, size_t len)
{
	uint8_t buf[32] = { reg };
	memcpy(&buf[1], data, (len < sizeof(buf)) ? len : sizeof(buf) - 1);
	HAL_StatusTypeDef rt = HAL_I2C_Master_Transmit(portKBD, kbdAddr, buf, len + 1, max_wait_ms);

	if (rt != HAL_OK) devError |= devKBD; else devError &= ~devKBD;
}
//-------------------------------------------------------------------------------------------
void kbdReadRegs(uint8_t reg, uint8_t *data, size_t len)
{
	HAL_StatusTypeDef rt = HAL_I2C_Master_Transmit(portKBD, kbdAddr, &reg, 1, min_wait_ms);
	rt |= HAL_I2C_Master_Receive(portKBD, kbdAddr, data, len, min_wait_ms);

	if (rt != HAL_OK) devError |= devKBD; else devError &= ~devKBD;
}
//-------------------------------------------------------------------------------------------
bool KBD_getAddr(int16_t *addr)
{
	int16_t i = 0, adr = KBD_ADDR1;
	uint8_t reg = SRESET;

	uint8_t byte = 0x63;
	for (i = 0; i < 4; i++) {
		adr += i;
		HAL_DelayMs(50);
		if (HAL_I2C_Master_Transmit(portKBD, adr, &reg, 1, min_wait_ms) == HAL_OK) {
			if (HAL_I2C_Master_Receive(portKBD, adr, &byte, 1, min_wait_ms) == HAL_OK) {
				*addr = adr;
				return true;
			}
		}
	}
    return false;
}
//-------------------------------------------------------------------------------------------
bool kbdInit()
{
uint8_t byte = 0;

	byte = 0x63;
	kbdWriteRegs(SRESET, &byte, 1);
	HAL_DelayMs(10);

	// read Touch Status register
	kbdReadRegs(TS2, &byte, 1);
	if (byte & 0x80) {//clear OVCF
		byte = 0x80;
		kbdWriteRegs(TS2, &byte, 1);
		//
		kbdReadRegs(TS2, &byte, 1);
	}
	if (byte & 0x80) {
		//Report(1, "[%s] ERROR MPR121: TS2=0x%02X\n", __func__, byte);
		return false;
	}

	// Put the MPR into setup mode
	byte = 0;
	kbdWriteRegs(ECR, &byte, 1);// turn off all electrodes to stop

	uint8_t data[] = { 1, 1, 0, 0, 1, 1, 0xFF, 2 };
	kbdWriteRegs(MHDR, data, sizeof(data));//0x2B ...

/**/
	data[0] = 0x11;
	data[1] = 0xD0;//0x5C - 16uA
	data[2] = 4;//0x14;//0x5D - Period set to 16 ms (Default)
	kbdWriteRegs(DTR, data, 3);//0x5B ... 0x5D

	memset(data, 0, 5);
	kbdWriteRegs(ACCR0, data, 5);//0x7B ... 0x7F

	//byte = 0xCC;
	//kbdWriteRegs(ECR, &byte, 1);
/**/

	// apply next setting for all electrodes
	uint8_t dat[] = {
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH,
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH,
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH,
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH,
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH,
			TOU_THRESH, REL_THRESH, TOU_THRESH, REL_THRESH
	};
	kbdWriteRegs(E0TTH, dat, sizeof(dat));

	// Proximity Settings
	memset(dat + 2, 0, 9);
	dat[0] = 0xff;//,   //MHD_Prox_R
	dat[1] = 0xff;//,   //NHD_Prox_R
	dat[4] = 1;//,      //MHD_Prox_F
	dat[5] = 1;//,      //NHD_Prox_F
	dat[6] = 0xff;//,   //NCL_Prox_F
	dat[7] = 0xff;//,   //FDL_Prox_F
	kbdWriteRegs(MHDPROXR, dat, 11);

	//line 13
	dat[0] = TOU_THRESH;// Touch Threshold
	dat[1] = REL_THRESH;// Release Threshold
	kbdWriteRegs(E12TTH, dat, 2);

	dat[0] = 4;
	//dat[1] = 0x0C;
	kbdWriteRegs(AFE2, dat, 1);

	byte = 0x8F;
	kbdWriteRegs(ECR, &byte, 1);

	return true;
}
//-------------------------------------------------------------------------------------------
uint16_t kbd_get_touch()// get touch status
{
uint8_t data[2] = {0};

	kbdReadRegs(TS1, data, 2);

	uint16_t ret = data[0];
	ret |= ((data[1] & 0x1f) << 8);
	if (!ret) return ret;

	int tn = 0;
	for (int j = 0; j < NUM_OF_ELECTRODES - 1; j++) if ((ret & (1 << j))) tn++;

	uint16_t key = 0;
	if (tn == 1) {
		     if (ret & (1 << STAR))  key = 0x2a;//'*';
		else if (ret & (1 << SEVEN)) key = 0x37;//'7';
		else if (ret & (1 << FOUR))  key = 0x34;//'4';
		else if (ret & (1 << ONE))   key = 0x31;//'1';
		else if (ret & (1 << ZERO))  key = 0x30;//'0';
		else if (ret & (1 << EIGHT)) key = 0x38;//'8';
		else if (ret & (1 << FIVE))  key = 0x35;//'5';
		else if (ret & (1 << TWO))   key = 0x32;//'2';
		else if (ret & (1 << POUND)) key = 0x23;//'#';
		else if (ret & (1 << NINE))  key = 0x39;//'9';
		else if (ret & (1 << SIX))   key = 0x36;//'6';
		else if (ret & (1 << THREE)) key = 0x33;//'3';
	}

	return key;
}
//------------------------------------------------------------------------------
void initCtrlPins()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	// for play/stop pin mp3 module | добавлен инвертор на транзисторе КТ3102 в режиме с открытым коллекторм !
	GPIO_InitStruct.Pin = EMPTY_PIN_9;
	GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_OUTPUT;
	GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;
	HAL_GPIO_Init(EMPTY_PORT0, &GPIO_InitStruct);
	HAL_GPIO_WritePin(EMPTY_PORT0, EMPTY_PIN_9, GPIO_PIN_LOW);//EMPTY_PORT0->SET = EMPTY_PIN_9;//set pin to HIGH -> LOW to play/stop mp3 module
	// next and prev pins mp3 module | добавлены инверторы на транзисторах КТ3102 в режиме с открытым коллекторм !
	GPIO_InitStruct.Pin = EMPTY_PIN_5 | EMPTY_PIN_7;
	GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_OUTPUT;
	GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;
	HAL_GPIO_Init(EMPTY_PORT1, &GPIO_InitStruct);
	HAL_GPIO_WritePin(EMPTY_PORT1, EMPTY_PIN_5 | EMPTY_PIN_7, GPIO_PIN_LOW);//EMPTY_PORT0->SET = EMPTY_PIN_5 | EMPTY_PIN_7;//set pins to HIGH -> LOW to next&prev mp3 module
	//
}
//------------------------------------------------------------------------------
const char *keyName(uint16_t kc)
{
	switch (kc) {
		case 0x34:// '4' -> prev track
			return "prev track";
		case 0x36:// '6' -> next track
			return "next track";
		case 0x2a:// '*'
			switch (to_mode) {
				case FM_MODE:
					return "mode FM";
				case SD_MODE:
					return "mode MP3";
				case AM_MODE:
					return "mode AM";
			}
		break;
		case 0x23:// '#' -> stop/play
			if (keyPlayStop)
				return "play";
			else
				return "stop";
		break;
		case 0x37://volume--
			return "volume--";
		case 0x39://volume++
			return "volume++";
	}
	return "???";
}
//------------------------------------------------------------------------------
uint32_t startPlayStop(uint32_t tm)
{
	HAL_GPIO_WritePin(EMPTY_PORT0, EMPTY_PIN_9, GPIO_PIN_HIGH);//EMPTY_PORT0->OUTPUT = EMPTY_PIN_9;

	who = stop_play;

	return get_tmr(tm);
}
//------------------------------------------------------------------------------
void stopPulse(uint8_t pin)
{
	switch (pin) {//set pins to 0
		case stop_play:
			EMPTY_PORT0->CLEAR = EMPTY_PIN_9;//HAL_GPIO_WritePin(EMPTY_PORT0, EMPTY_PIN_9, GPIO_PIN_LOW);
		break;
		case next_play:
			EMPTY_PORT1->CLEAR = EMPTY_PIN_5;//HAL_GPIO_WritePin(EMPTY_PORT1, EMPTY_PIN_5, GPIO_PIN_LOW);
		break;
		case prev_play:
			EMPTY_PORT1->CLEAR = EMPTY_PIN_7;//HAL_GPIO_WritePin(EMPTY_PORT1, EMPTY_PIN_7, GPIO_PIN_LOW);
		break;
	}
	who = none_play;
}
//------------------------------------------------------------------------------
uint32_t PlayNext(uint32_t tm)
{
	EMPTY_PORT1->OUTPUT = EMPTY_PIN_5;
	who = next_play;

	return get_tmr(tm);
}
//
//------------------------------------------------------------------------------
uint32_t PlayPrev(uint32_t tm)
{
	EMPTY_PORT1->OUTPUT = EMPTY_PIN_7;
	who = prev_play;

	return get_tmr(tm);
}
//-----------------------------------------------------------------------------------------


#endif

