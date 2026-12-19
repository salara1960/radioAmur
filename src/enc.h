/*
 * enc.h
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */

#ifndef ENC_H_
#define ENC_H_

#include "func.h"

#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)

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

	#define ENC_PORT        GPIO_0
	#define ENC_CLK_PIN     GPIO_PIN_0
	#define ENC_DT_PIN      GPIO_PIN_8


	#define BUTTON_KEY_PIN  GPIO_PIN_0
	#define BUTTON_KEY_PORT GPIO_1

	#define TMR_RESTART         4000
	#define TMR_MODE            1500
	#define ENC_PULSES_PER_STEP    4  // Количество импульсов на одно событие в очереди
	//#define LONG_PRESS_MS        600 // Порог длительного нажатия (600 мс)


	extern uint16_t last_cnt;


#elif defined(SET_ENCODER_HARD)
	#define BUTTON_KEY_PIN  GPIO_PIN_0
	#define BUTTON_KEY_PORT GPIO_1
	#define TMR_RESTART 4000
	#define TMR_MODE 1500

	#define ENCODER_MAX_COUNT 1000

	extern Timer16_HandleTypeDef htimer16_1;
	extern volatile int32_t encoder_turns;
	extern volatile int8_t  encoder_dir;   // Направление: +1 (вперёд), -1 (назад)

	void Timer16_1_Encoder_Init(void);
#endif


	void reinitKey();


#endif


#endif /* ENC_H_ */
