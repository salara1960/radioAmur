/*
 * enc.c
 *
 *  Created on: Dec 19, 2026
 *      Author: alarm
 */

#include "enc.h"

#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)

	#if defined(SET_ENCODER)
		uint16_t last_cnt = 0;
	#elif defined(SET_ENCODER_HARD)
		#define ENCODER_MAX_COUNT 1000

		Timer16_HandleTypeDef htimer16_1;

		volatile int32_t encoder_turns = 0;   // Счётчик полных оборотов (переполнений)
		volatile int8_t  encoder_dir   = 0;   // Направление: +1 (вперёд), -1 (назад)

		void Timer16_1_Encoder_Init(void)
		{
			__HAL_PCC_GPIO_0_CLK_ENABLE();
			__HAL_PCC_TIMER16_1_CLK_ENABLE();

			// Перевод P0.8 (D4 -> IN1) и P0.9 (A4 -> IN2) в альтернативную функцию таймера (функция 2)
			GPIO_InitTypeDef GPIO_InitStruct = {0};
			GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
			GPIO_InitStruct.Mode = HAL_GPIO_MODE_TIMER_SERIAL;
			GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP; // Внутренняя подтяжка к 3.3 В для механического энкодера
			HAL_GPIO_Init(GPIO_0, &GPIO_InitStruct);

			htimer16_1.Instance = TIMER16_1;

			// Тактирование: в режиме энкодера обязательно внутреннее тактирование
			htimer16_1.Clock.Source = TIMER16_SOURCE_INTERNAL_SYSTEM;
			htimer16_1.CountMode = TIMER16_COUNTMODE_INTERNAL;
			htimer16_1.Clock.Prescaler = TIMER16_PRESCALER_1;

			// Выбор активных фронтов (BOTH = режим умножения x4, RISING/FALLING = режим x2)
			htimer16_1.ActiveEdge = TIMER16_ACTIVEEDGE_BOTH;

			// Обновление регистров ARR и CMP сразу после записи
			htimer16_1.Preload = TIMER16_PRELOAD_AFTERWRITE;

			// Программный запуск без внешнего триггера
			htimer16_1.Trigger.Source = TIMER16_TRIGGER_TIM1_GPIO1_9;
			htimer16_1.Trigger.ActiveEdge = TIMER16_TRIGGER_ACTIVEEDGE_SOFTWARE;
			htimer16_1.Trigger.TimeOut = TIMER16_TIMEOUT_DISABLE;

			// Цифровой фильтр дребезга (8 тактов частоты таймера)
			htimer16_1.Filter.ExternalClock = TIMER16_FILTER_8CLOCK;
			htimer16_1.Filter.Trigger = TIMER16_FILTER_NONE;

			// Активация аппаратного режима квадратурного энкодера
			htimer16_1.EncoderMode = TIMER16_ENCODER_ENABLE;

			// Отключение генерации выходного ШИМ-сигнала
			htimer16_1.Waveform.Enable = TIMER16_WAVEFORM_GENERATION_DISABLE;
			htimer16_1.Waveform.Polarity = TIMER16_WAVEFORM_POLARITY_NONINVERTED;

			HAL_Timer16_Init(&htimer16_1);
		}
		//
	#endif


		//
		void reinitKey()
		{
			GPIO_InitTypeDef GPIO_InitStruct = {0};
			GPIO_InitStruct.Pin  = BUTTON_KEY_PIN; // GPIO_PIN_0
			GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_INPUT;
			GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;//UP;
			HAL_GPIO_Init(BUTTON_KEY_PORT, &GPIO_InitStruct); // GPIO_1
			HAL_GPIO_InitInterruptLine(GPIO_MUX_PORT1_0_LINE_0, GPIO_INT_MODE_CHANGE);//FALLING);
		}
		//


#endif

