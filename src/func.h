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


#define CONST_DELIT     100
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

#define TIMER_TICK_1MS 32000ULL // 32 000 тактов при частоте 32 МГц = 1 мс
#define get_seconda() (seconda)
#define MK_DROB(fr) ((((fr % CONST_DELIT) % 10) == 0) ? (fr % CONST_DELIT) / 10 : fr % CONST_DELIT)

#ifdef SET_IRQ_RDS
	#define RDS_PIN  GPIO_PIN_10
	#define RDS_PORT GPIO_0
#endif

#ifdef SET_CTRL_MP3
	#define START_STOP_PULSE 300
	#define VOLUME_PULSE    1600
	#define POROG_MAX       1200

	#define EMPTY_PORT1  GPIO_1
	#define EMPTY_PIN_5  GPIO_PIN_5 // PORT1.5
	#define EMPTY_PIN_7  GPIO_PIN_7 // PORT1.7

	#define EMPTY_PORT0  GPIO_0
	#define EMPTY_PIN_9  GPIO_PIN_9

	enum {
		none_play = -1,
		stop_play,
		next_play,
		prev_play,
	};
#endif

#ifdef SET_ENCODER
	//#define PORT_AS_TIMER    0b10
	//#define TIMER16_0_IN1    0//5
	//#define TIMER16_0_IN2    8//6
	//#define TIMER16_1_IN1    8
	//#define TIMER16_1_IN2    9
	//#define TIMER16_1_OUT    10
	//#define TIMER16_2_IN1    11
	//#define TIMER16_2_IN2    12
	//#define TIMER16_2_OUT    13

	#define ENC_PORT      GPIO_0
	#define ENC_CLK_PIN   GPIO_PIN_0
	#define ENC_DT_PIN    GPIO_PIN_8


	#define BUTTON_KEY_PIN  GPIO_PIN_0
	#define BUTTON_KEY_PORT GPIO_1

	#define TMR_RESTART 4000
	#define TMR_MODE 1500
	#define ENC_PULSES_PER_STEP 4  // Количество импульсов на одно событие в очереди
	//#define LONG_PRESS_MS 600 // Порог длительного нажатия (600 мс)
#elif defined(SET_ENCODER_HARD)
	#define BUTTON_KEY_PIN  GPIO_PIN_0
	#define BUTTON_KEY_PORT GPIO_1
	#define TMR_RESTART 4000
	#define TMR_MODE 1500
#endif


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
#endif

#ifdef SET_SYS_TMR
	extern SCR1_TIMER_TypeDef hscr1_timer;
#endif

#if defined(SET_TIMER32) || defined(SET_SYS_TMR)
	#define SET_INT_SEC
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
extern uint16_t devError;

extern volatile uint32_t varta;
extern const uint32_t speed;
extern char buff[BUFF_SIZE];
extern char tps[LINE_SIZE];

extern USART_HandleTypeDef husart;
extern USART_HandleTypeDef *logPort;
extern USART_HandleTypeDef *prt;
extern char rx_buf[BUFFER_LENGTH];
extern char buf[BUFFER_LENGTH];
extern uint8_t rx_pointer;
#ifdef SET_AIR
	extern USART_HandleTypeDef husart1;
	extern USART_HandleTypeDef *airPort;
	extern char rx_air[BUFFER_LENGTH];
	extern char buf_air[BUFFER_LENGTH];
	extern uint8_t rx_uk;
	extern bool air_done;
#endif


extern RTC_HandleTypeDef hrtc;
extern volatile uint32_t seconda;
extern volatile uint32_t lseconda;

extern uint32_t epoch;
extern uint8_t tZone;

extern I2C_HandleTypeDef hi2c;
#ifdef SET_MPR121
	#define KBD_INT_PIN  GPIO_PIN_3
	#define KBD_INT_PORT GPIO_0

	extern I2C_HandleTypeDef *portKBD;

	extern uint8_t cntKBD;
	extern volatile uint16_t kbdCode;
	extern volatile uint16_t kbdPress;
	extern volatile uint32_t kbdCnt;
	extern uint8_t kbdRdy;

	extern bool kbdPresent;
	extern bool kbdInitOk;
	extern int16_t kbdAddr;
	extern bool kbdEnable;
#endif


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


#define MAX_QREC 16
//
typedef int evt_t;
enum {
		noneEvt = -1,
		rstEvt,
		cmdEvt,
		airEvt,
		secEvt,
		adcEvt, //start adc temp channel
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
#ifdef SET_AIR
	void airSend(char *st);
	char *prnHex(char *st);
	void toUppers(char *st);
#endif

#endif /* FUNC_H_ */
