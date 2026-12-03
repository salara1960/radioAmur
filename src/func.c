/*
 * func.c
 *
 *  Created on: Aug 2, 2026
 *      Author: alarm
 */
#include "func.h"

//------------------------------------------------------------------------------
uint16_t devError = devOK;

volatile uint32_t varta = 0;


const uint32_t speed = 115200;
char buff[BUFF_SIZE] = {0};
char tps[LINE_SIZE] = {0};

USART_HandleTypeDef *prt = NULL;
USART_HandleTypeDef husart = {0};
USART_HandleTypeDef *logPort = NULL;//&husart;
char rx_buf[BUFFER_LENGTH] = {0};
char buf[BUFFER_LENGTH] = {0};
uint8_t rx_pointer = 0;
#ifdef SET_AIR
	USART_HandleTypeDef husart1 = {0};
	USART_HandleTypeDef *airPort = NULL;//&husart1;
	char rx_air[BUFFER_LENGTH] = {0};
	char buf_air[BUFFER_LENGTH] = {0};
	uint8_t rx_uk = 0;
	//static char shex[64] = {0};
	bool air_done = false;
#endif


RTC_HandleTypeDef hrtc;

uint32_t epoch = 1796312899;
//1796056999;//1795863299;//1795772699;//1795527199;//1795194099;//1795161899;
//1795020004;//1794933399;//1794826799;//1794762099;//1794565399;//1794504699;
//1794482499;//1794316099;//1794151199;//1793956750;//1793893899;//1793886799;
//1793807220;//1793791925;//1793691399;//1793446199;//1793391055;//1793358199;
//1793090099;//1788266199;//1788211121;//1788169699;//1787914799;//1787653790;
//1787304899;//1786961260;//1786891090;//1786617510;//1786555199;//1786532296;
//1786473599;//1786224488;//1786046799;//1786006580;//1785937399;//1785868388;//1785756099;//1785687199;
uint8_t tZone = 2;
volatile uint32_t seconda = 0;


I2C_HandleTypeDef hi2c = {0};
I2C_HandleTypeDef *portOLED = &hi2c;
#ifdef SET_MPR121
	I2C_HandleTypeDef *portKBD = &hi2c;

	uint8_t cntKBD = 0;
	volatile uint16_t kbdCode = 0;
	volatile uint32_t kbdCnt = 0;
	uint8_t kbdRdy = 1;

	bool kbdPresent = false;
	bool kbdInitOk = false;
	int16_t kbdAddr = 0;
	bool kbdEnable = false;
#endif

#ifdef SET_BK1088
	I2C_HandleTypeDef *portRADIO = NULL;
#endif


ADC_HandleTypeDef hadc = {0};
TSENS_HandleTypeDef htsens = {0};
HAL_StatusTypeDef sens = HAL_OK;
uint32_t temp = 0, ltemp = 0;

RTC_TimeTypeDef CurrentTime = {0};
RTC_TimeTypeDef LastTime = {0};

HAL_StatusTypeDef dma = HAL_ERROR;
DMA_InitTypeDef hdma;
DMA_ChannelHandleTypeDef hdma_ch0;

s_recq_t que;
bool queFlag = false;
evt_t evt = noneEvt;

bool keyPlayStop = false;

#ifdef SET_IRQ_RDS
	uint32_t cnt_in = 0;
#endif

#ifdef SET_ST7789
	SPI_HandleTypeDef spi = {0};
	SPI_HandleTypeDef *spiPORT = &spi;
	DMA_ChannelHandleTypeDef hdma_ch1;

	//volatile uint8_t dma_ready = 1;
#endif

#ifdef SET_SYS_TMR
	SCR1_TIMER_TypeDef hscr1_timer;
#endif

//-----------------------------------------------------------------------------
//      Функция преобразует hex-строку в бинарное число типа uint32_t
//
uint32_t hex2bin(const char *buf, uint8_t len)
{
uint8_t i, j, jk, k;
uint8_t mas[8] = {0x30}, bt[2] = {0};
uint32_t dword, ret = 0;

	if (!len || !buf) return ret;
	if (len > 8) len = 8;
	k = 8 - len;
	memcpy(&mas[k], buf, len);

	k = j = 0;
	while (k < 4) {
		jk = j + 2;
		for (i = j; i < jk; i++) {
		     if ((mas[i] >= 0x30) && (mas[i] <= 0x39)) bt[i&1] = mas[i] - 0x30;
		     else if ((mas[i] >= 0x61) && (mas[i] <= 0x66)) bt[i&1] = mas[i] - 0x57;//a,b,c,d,e,f
		     else if ((mas[i] >= 0x41) && (mas[i] <= 0x46)) bt[i&1] = mas[i] - 0x37;//A,B,C,D,E,F
	    }
		dword = (bt[0] << 4) | (bt[1] & 0xf);
	    ret |= (dword << 8*(4 - k - 1));
	    k++;
	    j += 2;
	}

	return ret;
}
//------------------------------------------------------------------------------
#ifdef SET_SYS_TMR
/*
void Scr1_Timer_Init(void)
{
    hscr1_timer.Instance = SCR1_TIMER;

    hscr1_timer.ClockSource = SCR1_TIMER_CLKSRC_INTERNAL; // Источник тактирования
    hscr1_timer.Divider = 0;                              // Делитель частоты 10-битное число

    HAL_SCR1_Timer_Init(&hscr1_timer);
}
*/
#endif
//---------------------------------------------------------
uint32_t get_varta()
{
	//return varta;
#ifdef SET_SYS_TMR
	return HAL_Time_SCR1TIM_Millis();
#else
	return HAL_Time_TIM16_Millis();
#endif
}
void set_varta(uint32_t val)
{
	varta = val;
}
uint32_t HAL_Micros()
{
#ifdef SET_SYS_TMR
	return HAL_Time_SCR1TIM_Micros();
#else
	return HAL_Time_TIM16_Micros();
#endif
}
uint32_t HAL_Millis()
{
#ifdef SET_SYS_TMR
	return HAL_Time_SCR1TIM_Millis();
#else
	return HAL_Time_TIM16_Millis();
#endif
}
void HAL_DelayUs(uint32_t time_us)
{
#ifdef SET_SYS_TMR
	HAL_Time_SCR1TIM_DelayUs(time_us);
#else
	HAL_Time_TIM16_DelayUs(time_us);
#endif
}
void HAL_DelayMs(uint32_t time_ms)
{
#ifdef SET_SYS_TMR
	HAL_Time_SCR1TIM_DelayMs(time_ms);
#else
	HAL_Time_TIM16_DelayMs(time_ms);
#endif
}
//
uint32_t get_tmr(uint32_t t)
{
	//varta = HAL_Millis();
	return (HAL_Millis() + t);
}
int check_tmr(uint32_t t)
{
	//varta = HAL_Millis();
	return ((HAL_Millis() >= t) ? 1 : 0);
}
//
uint32_t get_tmr_sec(uint32_t t)
{
	return (seconda + t);
}
int check_tmr_sec(uint32_t t)
{
	return ((seconda >= t) ? 1 : 0);
}
//------------------------------------------------------------------------------
char *calcTime(const uint8_t all, char *st)
{
	if (all) {
		RTC_DateTypeDef dat = HAL_RTC_GetDate(&hrtc);
		sprintf(st, "%02u.%02u.%u ", dat.Day, dat.Month, (uint16_t)(dat.Year));// + 1900));
	} else {
		st[0] = '\0';
	}
	RTC_TimeTypeDef tim = HAL_RTC_GetTime(&hrtc);
    sprintf(st+strlen(st), "%02u:%02u:%02u", tim.Hours, tim.Minutes, tim.Seconds);

    return st;
}
//------------------------------------------------------------------------------
int itTime(char *st)
{
RTC_DateTypeDef dat = HAL_RTC_GetDate(&hrtc);
RTC_TimeTypeDef tim = HAL_RTC_GetTime(&hrtc);

    return sprintf(st, "%02u.%02u %02u:%02u:%02u", dat.Day, dat.Month, tim.Hours, tim.Minutes, tim.Seconds);
}
//------------------------------------------------------------------------------
void Report(const uint8_t addTime, const char *fmt, ...)
{
size_t len = BUFF_SIZE;
int dl = 0;

	if (addTime) {
        calcTime(1, buff);
        strcat(buff, " | ");
        dl = strlen(buff);
    }

	va_list args;
	va_start(args, fmt);
	    vsnprintf(buff + dl, len - dl, fmt, args);
	va_end(args);

	if (dma == HAL_OK) {
		uint32_t lens = (speed / 10000) + 1;
		dl = strlen(buff);
		lens *= dl;
		HAL_DMA_Start(&hdma_ch0, (void *)buff, (void *)&UART_0->TXDATA, dl - 1);
		while (HAL_DMA_Wait(&hdma_ch0, lens));
	} else {
		HAL_USART_Print(logPort, buff, USART_TIMEOUT_DEFAULT);
	}
}
//------------------------------------------------------------------------------
void setRTC(uint32_t epoch)
{
RTC_TimeTypeDef sTime = {0};
RTC_DateTypeDef sDate = {0};
struct tm ts;
time_t ep = (time_t)epoch;

	gmtime_r(&ep, &ts);

	sDate.Century = 20;
	sDate.Month   = ts.tm_mon + 1;
	sDate.Day     = ts.tm_mday;
	sDate.Year    = ts.tm_year - 100;
	sTime.Dow     = ts.tm_wday + 1;
	sTime.Hours   = ts.tm_hour + tZone;
	sTime.Minutes = ts.tm_min;
	sTime.Seconds = ts.tm_sec;

	__HAL_PCC_RTC_CLK_ENABLE();

    hrtc.Instance = RTC;
    HAL_RTC_Disable(&hrtc);
    	HAL_RTC_SetTime(&hrtc, &sTime);
    	HAL_RTC_SetDate(&hrtc, &sDate);
    HAL_RTC_Enable(&hrtc);
}
//------------------------------------------------------------------------------
uint32_t getRTC(void)
{
struct tm ts;
RTC_DateTypeDef sDate = HAL_RTC_GetDate(&hrtc);
RTC_TimeTypeDef sTime = HAL_RTC_GetTime(&hrtc);

	ts.tm_mon = sDate.Month - 1;
	ts.tm_mday = sDate.Day;
	ts.tm_year = (int)sDate.Year + 2000; ts.tm_year -= 1900;
	ts.tm_wday = sTime.Dow - 1;
	ts.tm_hour = sTime.Hours - tZone;
	ts.tm_min = sTime.Minutes;
	ts.tm_sec = sTime.Seconds;

	return (uint32_t)mktime(&ts);
}
//------------------------------------------------------------------------------
bool initEvt (s_recq_t *q)
{
    q->put = q->get = 0;
    q->lock = 0;
    for (uint8_t i = 0; i < MAX_QREC; i++) {
        q->rec[i].id = i;
        q->rec[i].evt = noneEvt;
        q->rec[i].param = 0;
    }

    return true;
}
//
int8_t putEvt (evt_t ev, uint32_t par, s_recq_t *q)
{
int8_t ret = -1;

	q->lock = 1;
    if (q->rec[q->put].evt == noneEvt) {
        q->rec[q->put].evt = ev;
        q->rec[q->put].param = par;
        ret = q->rec[q->put].id;
        q->put++;
        if (q->put >= MAX_QREC) q->put = 0;
    }
    q->lock = 0;

    return ret;
}
//
evt_t getEvt (s_recq_t *q, uint32_t *param)
{
evt_t ret = -1;

	if (!q->lock) {
		//DISABLE_INTERRUPTS();
		q->lock = 1;
		if (q->rec[q->get].evt != noneEvt) {
			ret = q->rec[q->get].evt;
			*param = q->rec[q->get].param;
			q->rec[q->get].evt = noneEvt;
			q->rec[q->get].param = 0;
		}

		if (ret >= 0) {
			q->get++;
			if (q->get >= MAX_QREC) q->get = 0;
		}
		q->lock = 0;
		//ENABLE_INTERRUPTS();
	}

    return ret;
}
//------------------------------------------------------------------------------
void floatPart (float val, s_float_t *part)
{
    part->cel = (uint32_t)val;
    part->dro = (val - part->cel) * 1000000;
}
//------------------------------------------------------------------------------
#ifdef SET_AIR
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
