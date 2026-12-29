/*
 * func.c
 *
 *  Created on: Aug 2, 2026
 *      Author: alarm
 */
#include "func.h"

//------------------------------------------------------------------------------
volatile uint16_t devError = devOK;

volatile uint32_t varta = 0;


const uint32_t speed = 115200;
char buff[BUFF_SIZE] = {0};
char tps[LINE_SIZE] = {0};
//static uint32_t prn_lens = DMA_TIMEOUT_DEFAULT;

USART_HandleTypeDef *prt = NULL;
USART_HandleTypeDef husart = {0};
USART_HandleTypeDef *logPort = NULL;
char rx_buf[BUFFER_LENGTH] = {0};
char buf[BUFFER_LENGTH] = {0};
volatile uint8_t rx_pointer = 0;

RTC_HandleTypeDef hrtc;

uint32_t epoch = 1798542199;//1798281599;//1798189699;//1798129140;
//1797938540;//1797849188;//1797670799;//1797586230;//1797516099;//1797416599;//1797235399;
//1797073599;//1796984099;//1796830399;//1796804299;//1796745499;//1796633379;//1796312899;
//1796056999;//1795863299;//1795772699;//1795527199;//1795194099;//1795161899;
//1795020004;//1794933399;//1794826799;//1794762099;//1794565399;//1794504699;
//1794482499;//1794316099;//1794151199;//1793956750;//1793893899;//1793886799;
//1793807220;//1793791925;//1793691399;//1793446199;//1793391055;//1793358199;
//1793090099;//1788266199;//1788211121;//1788169699;//1787914799;//1787653790;
//1787304899;//1786961260;//1786891090;//1786617510;//1786555199;//1786532296;
//1786473599;//1786224488;//1786046799;//1786006580;//1785937399;//1785868388;//1785756099;//1785687199;
uint8_t tZone = 2;
volatile uint32_t seconda = 0;
volatile uint32_t lseconda = 0;


I2C_HandleTypeDef hi2c = {0};
I2C_HandleTypeDef *portRADIO = NULL;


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

SPI_HandleTypeDef spi = {0};
SPI_HandleTypeDef *spiPORT = &spi;
DMA_ChannelHandleTypeDef hdma_ch1;


#ifdef SET_SYS_TMR
	SCR1_TIMER_TypeDef hscr1_timer;
#endif

#ifdef SET_TIMER32
	TIMER32_HandleTypeDef htimer32_1;
#endif


#ifdef SET_DCF77
	volatile uint8_t dcf_bits[60];
	volatile uint8_t bit_index = 0;
	volatile uint32_t last_edge_ms = 0;
	volatile uint32_t pulse_start_ms = 0;
	volatile bool frame_ready = false;
	volatile uint32_t last_width_ms  = 0;
	volatile bool new_bit_ready = false;

	//volatile uint32_t raw_dur_ms = 0;
	//volatile uint8_t  raw_level  = 0;
	//volatile bool     raw_event  = false;

	volatile uint32_t valid_low_start  = 0;
	volatile uint32_t last_pulse_start = 0;

	dcf77_time_t current_time = {0};
	bool dcf_bit = true;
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
#ifdef SET_DCF77
/*
static inline uint32_t millis()
{
	uint32_t ticks = HAL_Time_SCR1TIM_Millis();//uint64_t ticks = HAL_SCR1_Timer_GetTime();

	return (uint32_t)(ticks / (SYSTEM_FREQ_HZ / 1000UL));
}
uint32_t getMS()
{
	return millis();
}
*/
static bool check_parity(const volatile uint8_t *bits, uint8_t start, uint8_t end, uint8_t parity_bit)
{
    uint8_t ones = 0;
    for (uint8_t i = start; i <= end; i++) ones += (bits[i] & 1U);

    return ((ones % 2U) == (parity_bit & 1U));
}
//
// Перевод BCD-формата DCF77 в обычное число
uint8_t decode_bcd(const volatile uint8_t *bits, uint8_t start, uint8_t len)
{
    static const uint8_t weights[8] = {1, 2, 4, 8, 10, 20, 40, 80};
    uint8_t val = 0;
    for (uint8_t i = 0; i < len; i++) {
        if (bits[start + i]) val += weights[i];
    }

    return val;
}
//
// Проверка високосного года
static bool is_leap_year(uint16_t full_year)
{
    return ((full_year % 4U == 0U) && (full_year % 100U != 0U)) || (full_year % 400U == 0U);
}
//
// Пересчёт из европейского времени (CET/CEST) в постоянный UTC+2
static void convert_to_utc2(dcf77_time_t *t)
{
    // Если в Европе уже действует летнее время CEST (UTC+2), сдвиг равен 0.
    // Если действует зимнее время CET (UTC+1), прибавляем +1 час
    if (t->is_cest) return;

    static const uint8_t days_in_month[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    t->hour++;
    if (t->hour >= 24) {
    	t->hour = 0;
    	t->day++;
    	t->weekday = (t->weekday % 7U) + 1U;

    	uint8_t max_days = days_in_month[t->month - 1];
    	if (t->month == 2 && is_leap_year(2000U + t->year)) max_days = 29;

    	if (t->day > max_days) {
    		t->day = 1;
    		t->month++;
    		if (t->month > 12) {
    			t->month = 1;
    			t->year = (t->year + 1U) % 100U;
    		}
    	}
    }
}
//
/* Декодирование полного кадра из 59 бит */
bool decode_dcf77_frame(dcf77_time_t *out)
{
    /* Бит 0 всегда 0, бит 20 (начало времени) всегда 1 */
    if (dcf_bits[0] != 0 || dcf_bits[20] != 1) {
        return false;
    }

    /* Проверка битов чётности: минуты (21..27 + P1=28), часы (29..34 + P2=35), дата (36..57 + P3=58) */
    if (!check_parity(dcf_bits, 21, 27, dcf_bits[28])) return false;
    if (!check_parity(dcf_bits, 29, 34, dcf_bits[35])) return false;
    if (!check_parity(dcf_bits, 36, 57, dcf_bits[58])) return false;

    dcf77_time_t tmp;
    tmp.is_cest = (dcf_bits[17] == 1);
    tmp.minute  = decode_bcd(dcf_bits, 21, 7);
    tmp.hour    = decode_bcd(dcf_bits, 29, 6);
    tmp.day     = decode_bcd(dcf_bits, 36, 6);
    tmp.weekday = decode_bcd(dcf_bits, 42, 3);
    tmp.month   = decode_bcd(dcf_bits, 45, 5);
    tmp.year    = decode_bcd(dcf_bits, 50, 8);

    if (tmp.minute > 59 || tmp.hour > 23 || tmp.day < 1 || tmp.day > 31 || tmp.month < 1 || tmp.month > 12) {
        return false;
    }

    convert_to_utc2(&tmp);
    tmp.valid = true;
    *out = tmp;

    return true;
}
//
#endif
//------------------------------------------------------------------------------
uint32_t get_varta()
{
	return varta;//HAL_Time_SCR1TIM_Millis();
}
//
void set_varta(uint32_t val)
{
	DISABLE_INTERRUPTS();
	varta = val;
	ENABLE_INTERRUPTS();
}
//
void HAL_DelayMs(uint32_t time_ms)
{
	uint32_t ms = get_varta() + time_ms;
	while (1) {
		if (get_varta() >= ms) break;
	}
}
//
uint32_t get_tmr(uint32_t t)
{
	return (get_varta() + t);
}
int check_tmr(uint32_t t)
{
	return ((get_varta() >= t) ? 1 : 0);
}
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

	if (dma == HAL_OK) while (!HAL_DMA_GetChannelReadyStatus(&hdma_ch0));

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
		//prn_lens = speed / 10000;
		dl = strlen(buff);
		//prn_lens *= dl;
		HAL_DMA_Start(&hdma_ch0, (void *)buff, (void *)&UART_0->TXDATA, dl - 1);
		//while (HAL_DMA_Wait(&hdma_ch0, lens));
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
int8_t ret = noneEvt;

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
evt_t ret = noneEvt;

	if (!q->lock) {
		DISABLE_INTERRUPTS();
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
		ENABLE_INTERRUPTS();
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
#ifdef SET_TIMER32
	void Timer32_1_Init(void)
	{

		htimer32_1.Instance = TIMER32_1;

		// При 32 МГц: 32000 тактов = 1 мс
		htimer32_1.Top = 32000 - 1;//-> 1 ms
		htimer32_1.State = TIMER32_STATE_DISABLE;

		// Настройка тактирования и предделителя
		htimer32_1.Clock.Source = TIMER32_SOURCE_PRESCALER;
		htimer32_1.Clock.Prescaler = 0; // Делитель 1

		// Прямой счет и начальная маска прерываний
		htimer32_1.CountMode = TIMER32_COUNTMODE_FORWARD;
		htimer32_1.InterruptMask = 0;

		HAL_Timer32_Init(&htimer32_1);
	}
#endif

