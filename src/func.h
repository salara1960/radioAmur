/*
 * main.h
 *
 *  Created on: Aug 2, 2026
 *      Author: alarm
 */

#ifndef FUNC_H_
#define FUNC_H_

#include <stdio.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include "string.h"
#include "mik32_hal.h"
#include "mik32_hal_timer16.h"
#include "mik32_hal_timer32.h"
#include "mik32_hal_scr1_timer.h"
#include "mik32_hal_pcc.h"
#include "mik32_hal_gpio.h"
#include "mik32_hal_usart.h"
#include "mik32_hal_spi.h"
#include "mik32_hal_irq.h"
#include "mik32_hal_rtc.h"
#include "mik32_hal_i2c.h"
#include "mik32_hal_adc.h"
#include "mik32_hal_dac.h"
#include "mik32_hal_tsens.h"
#include "mik32_hal_dma.h"
#include "mik32_hal_wdt.h"
#include "mik32_hal_eeprom.h"
#include "analog_reg.h"
#include "uart_lib.h"
#include "xprintf.h"

//------------------------------------------------------------------------------

#define SET_DMA_LOG
#define SET_SYS_TMR
#define SET_QUE_SEC
//#define SET_TIMER32
//#define SET_AIR
#define SET_IRQ_RDS
#define SET_MPR121
#define SET_EEPROM_DATA
#define SET_RESTART_WDT
//#define SET_ENCODER_HARD
//#define SET_ENCODER
#define SET_CTRL_MP3
//#define SET_FM_SCAN
#define SET_DCF77
#define SET_BFO



#define FM_MODE 0
#define SD_MODE 1
#define AM_MODE 2
#define MAX_MODE 3

#define CONST_DELIT     10
#define LINE_SIZE       64
#define BUFFER_LENGTH   128
#define BUFF_SIZE       (BUFFER_LENGTH << 2)

#define ST7789_RST_PIN   GPIO_PIN_4   // D16 -> PORT0.4
#define ST7789_DC_PIN    GPIO_PIN_7   // D17 -> PORT0.7
#define ST7789_RST_PORT  GPIO_0
#define ST7789_DC_PORT   GPIO_0

#define HTONS(x) ((uint16_t)((x >> 8) | ((x << 8) & 0xff00)))
#define DISABLE_INTERRUPTS() __asm__ volatile("csrci mstatus, 8")
#define ENABLE_INTERRUPTS()  __asm__ volatile("csrsi mstatus, 8")

/* Частота тактирования ядра (32 МГц по умолчанию) */
#define SYSTEM_FREQ_HZ          32000000UL

#define TIMER_TICK_1MS 32000ULL // 32 000 тактов при частоте 32 МГц = 1 мс
#define get_seconda() (seconda)
#define MK_DROB(fr) ((((fr % CONST_DELIT) % 10) == 0) ? (fr % CONST_DELIT) / 10 : fr % CONST_DELIT)

#ifdef SET_IRQ_RDS
	#define RDS_PIN  GPIO_PIN_10
	#define RDS_PORT GPIO_0
#endif

#ifdef SET_SYS_TMR
	extern SCR1_TIMER_TypeDef hscr1_timer;
#endif

#if defined(SET_TIMER32) || defined(SET_SYS_TMR)
	#define SET_INT_SEC
#endif


#ifdef SET_DCF77
	#define DCF77_PORT  GPIO_0
	#define DCF77_PIN   GPIO_PIN_8
	/* Настройка полярности сигнала:
	 * 0 — активный высокий импульс (100 мс = '0', 200 мс = '1')
	 * 1 — инверсный выход (провал в ноль на 100/200 мс) */
	#define DCF_INVERTED_SIGNAL     1//0

	typedef struct {
	    uint8_t minute;
	    uint8_t hour;
	    uint8_t day;
	    uint8_t weekday;    /* 1 = Пн ... 7 = Вс */
	    uint8_t month;
	    uint8_t year;       /* 00..99 (2000 + year) */
	    bool is_cest;       /* true = летнее время в Европе (UTC+2), false = зимнее (UTC+1) */
	    bool valid;
	} dcf77_time_t;

	extern volatile uint8_t dcf_bits[60];
	extern volatile uint8_t bit_index;
	extern volatile uint32_t last_edge_ms;
	extern volatile uint32_t pulse_start_ms;
	extern volatile bool frame_ready;
	extern volatile uint32_t last_width_ms;
	extern volatile bool new_bit_ready;

	//extern volatile uint32_t raw_dur_ms;
	//extern volatile uint8_t  raw_level;
	//extern volatile bool     raw_event;

	extern volatile uint32_t valid_low_start;
	extern volatile uint32_t last_pulse_start;

	extern dcf77_time_t current_time;
	extern bool dcf_bit;

	//uint32_t getMS();
	bool decode_dcf77_frame(dcf77_time_t *out);

#endif
//------------------------------------------------------------------------------

enum {
	devOK     = 0,
	devSPI    = 1,
	devUART   = 2,
	devDMA    = 4,
	devEEPROM = 8,
	devRF     = 0x10,
	devMEM    = 0x20,
	devKBD    = 0x40
};


typedef struct {
	uint32_t cel;
	uint32_t dro;
} s_float_t;

//------------------------------------------------------------------------------
extern volatile uint16_t devError;

extern volatile uint32_t varta;
extern const uint32_t speed;
extern char buff[BUFF_SIZE];
extern char tps[LINE_SIZE];

extern USART_HandleTypeDef husart;
extern USART_HandleTypeDef *logPort;
extern USART_HandleTypeDef *prt;
extern char rx_buf[BUFFER_LENGTH];
extern char buf[BUFFER_LENGTH];
extern volatile uint8_t rx_pointer;

extern RTC_HandleTypeDef hrtc;
extern volatile uint32_t seconda;
extern volatile uint32_t lseconda;

extern uint32_t epoch;
extern uint8_t tZone;

extern I2C_HandleTypeDef hi2c;
extern I2C_HandleTypeDef *portRADIO;

extern ADC_HandleTypeDef hadc;
extern TSENS_HandleTypeDef htsens;
extern HAL_StatusTypeDef sens;
extern uint32_t temp, ltemp;

extern RTC_TimeTypeDef CurrentTime;
extern RTC_TimeTypeDef LastTime;

extern HAL_StatusTypeDef dma;
extern DMA_InitTypeDef hdma;
extern DMA_ChannelHandleTypeDef hdma_ch0;

extern bool keyPlayStop;


#define MAX_QREC 8
//
typedef int evt_t;
enum {
		noneEvt = -1,
		rstEvt,
		cmdEvt,
		airEvt,
		secEvt,
		//adcEvt, //start adc temp channel
		air_rstEvt,
		muteEvt,
		rfrEvt,
		rdsEvt,
		prnEvt,
		mp3Evt,
		rfEvt,
		keyEvt,
		encEvt,
		scrEvt,
		pushEvt,
		kbdEvt,
		prevEvt,
		nextEvt,
		volEvt,
		menuEvt,
		mdoneEvt,
		rssiEvt,
		amEvt,
		bfoEvt,
		errEvt,
};
enum {
	menuNone = -1,
	menuFreq,
	menuStep,
	menuExit
};

enum {
	idxResh = 0x23,
	idxStar = 0x2a,
	idx0 = 0x30,
	idx1,
	idx2,
	idx3,
	idx4,
	idx5,
	idx6,
	idx7,
	idx8,
	idx9
};
//
#pragma pack(push,1)
typedef struct que_rec_t {
	int8_t id;
	evt_t evt;
	uint32_t param;
} que_rec_t;
#pragma pack(pop)

#pragma pack(push,1)
typedef struct s_recq_t {
	volatile uint8_t lock;
	//uint8_t cnt;
	volatile uint8_t put;
	volatile uint8_t get;
	que_rec_t rec[MAX_QREC];
} s_recq_t;
#pragma pack(pop)
//



extern s_recq_t que;
extern bool queFlag;
extern evt_t evt;

#define RDS_PORT_LED    GPIO_0
#define RDS_PIN_LED     GPIO_PIN_0
#ifdef SET_IRQ_RDS
	extern uint32_t cnt_in;
#endif

extern SPI_HandleTypeDef spi;
extern SPI_HandleTypeDef *spiPORT;
extern DMA_ChannelHandleTypeDef hdma_ch1;

//------------------------------------------------------------------------------
bool initEvt(s_recq_t *q);
int8_t putEvt(evt_t ev, uint32_t par, s_recq_t *q);
evt_t getEvt(s_recq_t *q, uint32_t *par);
uint32_t get_varta();
void set_varta(uint32_t val);
uint32_t get_tmr(uint32_t t);
int check_tmr(uint32_t t);
//uint32_t get_seconda();
uint32_t get_tmr_sec(uint32_t t);
int check_tmr_sec(uint32_t t);
char *calcTime(const uint8_t all, char *st);
int itTime(char *st);
void Report(const uint8_t addTime, const char *fmt, ...);
void setRTC(uint32_t epoch);
uint32_t getRTC(void);
void floatPart (float val, s_float_t *part);
#ifdef SET_TIMER32
	void Timer32_1_Init(void)
#endif


#endif /* FUNC_H_ */
