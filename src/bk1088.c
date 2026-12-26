/*
 * bk1088.c
 *
 *  Created on: Oct 29, 2026
 *      Author: alarm
 *
 *      FM : частота задается в 10КГц
 *      AM : частота задается в 1КГц
 */
#include "bk1088.h"


uint8_t dev_mode = FM_MODE;
uint8_t to_mode = FM_MODE;

uint8_t volume = 24, last_volume = 0;
uint8_t band = 0;
uint8_t save_band = 0;
uint8_t space = 0;
uint8_t save_space = 0;
uint16_t freq = DEF_FM_FREQ;
uint16_t save_freq = DEF_FM_FREQ;

uint16_t amfreq = DEF_AM_FREQ;
uint8_t amband = 2;//03: MW 522~1710e3
uint8_t amspace = 1;//1KHz
uint8_t rssi = 0, last_rssi = 0;

char errFunc[80] = {0};
uint16_t min_freq = 6400, max_freq = 10800;//for FM band=0
const char *typeName[] = {"FM", "MP3", "AM"};
uint8_t rds_done = false;
uint8_t rds_buf[8] = {0};
bool rds_on = true;

#ifdef SET_BFO
	TIMER32_HandleTypeDef htimer32_bfo;
	TIMER32_CHANNEL_HandleTypeDef htimer32_ch_bfo;
	uint8_t bfo_initialized = 0;
	uint8_t  bfo_active = 0;
	uint32_t bfo_top    = 702; // Стартовое значение (~45.5 кГц)
#endif
//------------------------------------------------------------------------------

static bk_reg2 register2 = {0};
static bk_reg3 register3 = {0};
static bk_reg4 register4 = {0};
static bk_reg5 register5 = {0};
static bk_reg6 register6 = {0};
static bk_reg7 register7 = {0};
static bk_reg_t register8 = {0};
static bk_reg10 register10 = {0};

//------------------------------------------------------------------------------

uint8_t readRDS(uint16_t *pack);
uint8_t getStepKHz(uint8_t step);

//------------------------------------------------------------------------------
const char *spaceKHz(uint8_t space)
{
/*
 AM:
0: 1e3
1: 5e3
2: 9e3
3: 10e3
 */
	if (dev_mode == FM_MODE) {
		switch (space) {
			case 0://10e3
				return "10KHz";
			case 1://50e3
				return "50KHz";
			case 2://100e3
				return "100KHz";
			case 3://200e3
				return "200KHz";
		}
	} else if (dev_mode == AM_MODE) {
		switch (space) {
			case 0://1e3
				return "1KHz";
			case 1://5e3
				return "5KHz";
			case 2://9e3
				return "9KHz";
			case 3://10e3
				return "10KHz";
		}
	}
	return "???";
}
//------------------------------------------------------------------------------
const char *bandName(uint8_t band, uint8_t type)
{
	switch (type) {
		case FM_MODE: //FM
			switch (band) {
				case 0://FULL 64~108e6
					return "64-108M";
				case 1://East Europe 64~76e6
					return "64-76M";
				case 2://Japan 76~91e6
					return "76-91M";
				case 3://Europe 87~108e6
					return "87-108M";
			}
		break;
		case AM_MODE://AM
			switch (band) {
				case 0://LW 153~279e3
					return "153-279K";
				case 1://MW 520~1710e3
					return "520-1710K";
				case 2://SW 2.3~21.85e6
					return "2.3-21.85M";
				case 3://MW 522~1710e3
					return "522-1720K";
			}
		break;
		case SD_MODE://mp3
			return "MP3 mode";
		break;
	}

	return "???";
}
//------------------------------------------------------------------------------
uint8_t setSpaceFormKHZ(uint8_t space_khz, bool dbg)
{
uint8_t space = 255;
uint8_t ret = 0;

	if (dev_mode == FM_MODE) {
		switch (space_khz) {
			case 10://KHz
				space = 0;
			break;
			case 50://KHz
				space = 1;
			break;
			case 100://KHz
				space = 2;
			break;
			case 200://KHz
				space = 3;
			break;
		}
	} else if (dev_mode == AM_MODE) {
		switch (space_khz) {
			case 1://KHz
				space = 0;
			break;
			case 5://KHz
				space = 1;
			break;
			case 9://KHz
				space = 2;
			break;
			case 10://KHz
				space = 3;
			break;
		}
	}
	if (space == 255) return ret;

	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}
	if (space != register5.bit.SPACE) {
		register5.bit.SPACE = space;
		ret = BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word);
		if (!ret) devError |= devRF;
		if (dbg) {
			Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
					register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
		}
	}

	return ret;
}
//------------------------------------------------------------------------------
void Soft_I2C_Init(void)
{
	__HAL_PCC_GPIO_0_CLK_ENABLE(); // Включаем тактирование портов общего назначения

	// Переводим выводы PORT0.1 и PORT0.2 в режим чистого GPIO (сброс альтернативных функций)
	PAD_CONFIG->PORT_0_CFG &= ~((0x3 << 2) | (0x3 << 4));

	// Жестко записываем логический '0' в выходной регистр данных для обеих линий
	GPIO_0->OUTPUT &= ~SCL_PIN;
	GPIO_0->OUTPUT &= ~SDA_PIN;

	// Инициализируем шину в стартовое состояние (ВХОДЫ -> подтянуты внешними резисторами к 1)
	GPIO_0->DIRECTION_IN = SCL_PIN;
	GPIO_0->DIRECTION_IN = SDA_PIN;
}
//------------------------------------------------------------------------------
static inline void i2c_delay(void)
{
	volatile uint32_t count = 7; // ~ 105..110 KHz
	while(count--);
}
//------------------------------------------------------------------------------
void Soft_I2C_Start(void)
{
    SDA_HIGH(); SCL_HIGH(); i2c_delay();
    SDA_LOW();  i2c_delay();
    SCL_LOW();  i2c_delay();
}
//------------------------------------------------------------------------------
void Soft_I2C_Stop(void)
{
    SDA_LOW();  i2c_delay();
    SCL_HIGH(); i2c_delay();
    SDA_HIGH(); i2c_delay();
}
//------------------------------------------------------------------------------
uint8_t Soft_I2C_WriteByte(uint8_t byte)
{
	for (uint8_t i = 0; i < 8; i++) {
		if (byte & 0x80) SDA_HIGH();
					else SDA_LOW();

		byte <<= 1;
		i2c_delay();
		SCL_HIGH();
		i2c_delay();
		SCL_LOW();
		i2c_delay();
	}

	// Фаза проверки ACK: отпускаем линию SDA на вход
	SDA_HIGH();
	i2c_delay();
	SCL_HIGH();
	i2c_delay();

	// Читаем физический уровень. Если чип BK1088 ответил, он прижмет линию к GPIO_PIN_LOW (0)
	uint8_t ack = 0;
	if (SDA_READ() == GPIO_PIN_LOW) ack = 1; // ACK получен!
							   else ack = 0; // NACK, чип не ответил

	SCL_LOW();
	i2c_delay();

	return ack;
}
//------------------------------------------------------------------------------
uint8_t Soft_I2C_ReadByte(uint8_t send_ack)
{
    uint8_t byte = 0;
    SDA_HIGH(); // Убеждаемся, что SDA в режиме входа (Hi-Z)
    i2c_delay();

    for (uint8_t i = 0; i < 8; i++) {
        // 1. Пауза на спаде SCL: ловим момент, когда BK1088 обновил бит по заднему фронту
        i2c_delay();

        // 2. Поднимаем передний фронт SCL
        SCL_HIGH();
        i2c_delay();

        // 3. Вычитываем значение бита из шины
        byte <<= 1;
        if (SDA_READ()) byte |= 0x01;

        // 4. Опускаем SCL в задний фронт
        SCL_LOW();

        // КРИТИЧЕСКОЕ ИСПРАВЛЕНИЕ ДЛЯ СИММЕТРИИ ЧАСТОТЫ:
        // Добавляем второй пустой i2c_delay() на спаде SCL.
        // Он аппаратно компенсирует время, которое в цикле записи тратится на макросы SDA.
        i2c_delay();
    }

    // Формируем ответ ведомому (ACK или NACK)
    if (send_ack) SDA_LOW();
             else SDA_HIGH();

    i2c_delay();
    SCL_HIGH();
    i2c_delay();
    SCL_LOW();
    i2c_delay();

    return byte;
}
//------------------------------------------------------------------------------
uint8_t BK1088_PowerUp(void)
{
	register2.bit.DISABLE = 1;
	register2.bit.DSMUTE = 1;
    Soft_I2C_Start();
    	if (!Soft_I2C_WriteByte(BK1088_I2C_ADDR)) { Soft_I2C_Stop(); return 0; } // Адрес записи
    	if (!Soft_I2C_WriteByte(POWER_CONF_REG << 1)) { Soft_I2C_Stop(); return 0; } // Регистр 0x02
    	if (!Soft_I2C_WriteByte(register2.word >> 8)) { Soft_I2C_Stop(); return 0; } // Старший байт данных (MSB)
    	if (!Soft_I2C_WriteByte(register2.word & 0xff)) { Soft_I2C_Stop(); return 0; } // Младший байт данных (LSB - ENABLE)
    Soft_I2C_Stop();

    HAL_DelayMs(250);

    register2.bit.DISABLE = 0;
    register2.bit.ENABLE = 1;
    register2.bit.STEREO = 1;
    Soft_I2C_Start();
        if (!Soft_I2C_WriteByte(BK1088_I2C_ADDR)) { Soft_I2C_Stop(); return 0; } // Адрес записи
        if (!Soft_I2C_WriteByte(POWER_CONF_REG << 1)) { Soft_I2C_Stop(); return 0; } // Регистр 0x02
        if (!Soft_I2C_WriteByte(register2.word >> 8)) { Soft_I2C_Stop(); return 0; } // Старший байт данных (MSB)
        if (!Soft_I2C_WriteByte(register2.word & 0xff)) { Soft_I2C_Stop(); return 0; } // Младший байт данных (LSB - ENABLE)
    Soft_I2C_Stop();

    HAL_DelayMs(350);

    return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088_ReadRegister_BitBang(uint8_t reg, uint16_t *val)
{
	Soft_I2C_Start();
		if (!Soft_I2C_WriteByte(BK1088_I2C_ADDR)) { Soft_I2C_Stop(); return 0; }
		uint8_t ctrl = (reg << 1) | 0x01;
		if (!Soft_I2C_WriteByte(ctrl)) { Soft_I2C_Stop(); return 0; }
		uint8_t msb = Soft_I2C_ReadByte(1);
		uint8_t lsb = Soft_I2C_ReadByte(0);
	Soft_I2C_Stop();

	*val = ((uint16_t)msb << 8) | lsb;

	return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088_WriteRegister_BitBang(uint8_t reg, uint16_t val)
{
	Soft_I2C_Start();
		if (!Soft_I2C_WriteByte(BK1088_I2C_ADDR)) { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte(reg << 1)) { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte((uint8_t)(val >> 8)))   { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte((uint8_t)(val & 0xFF))) { Soft_I2C_Stop(); return 0; }
	Soft_I2C_Stop();

	return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088_Radio_Init(uint8_t band, uint8_t volume, uint8_t space)
{
    Soft_I2C_Start();
    	if (!Soft_I2C_WriteByte(BK1088_I2C_ADDR)) { Soft_I2C_Stop(); return 0; }
    	// Reg 03h: Временное дефолтное значение частоты при старте (например, нижний край диапазона)
    	register3.bit.CHAN = 0;//: 15; //!< Channel Select;  The tuned Frequency = Band + CHAN * SPACE.
    	register3.bit.TUNE = 0;//: 1;  //!< Tune. 0 = Disable (default); 1 = Enable.
    	if (!Soft_I2C_WriteByte(CHANNEL_REG << 1)) { Soft_I2C_Stop(); return 0; }
    	if (!Soft_I2C_WriteByte(register3.word >> 8)) { Soft_I2C_Stop(); return 0; }
    	if (!Soft_I2C_WriteByte(register3.word & 0xff)) { Soft_I2C_Stop(); return 0; }
    	// Reg 04h:
    	//register4.word = 0x9894;//0x9994;
    	register4.bit.RDSIEN = 1;
    	register4.bit.AFCINV = 1;// !!!!! - ВЖНО
    	register4.bit.RDSEN = 1;
    	register4.bit.DE = 1;
    	register4.bit.BLNDADJ = 3;
    	register4.bit.GPIO3 = 1;//1-Stereo/Mono indicator
    	register4.bit.GPIO2 = 1;//IRQ RDS pin
    	if (!Soft_I2C_WriteByte(register4.word >> 8)) { Soft_I2C_Stop(); return 0; }//bi15=1 - RDS Interrupt Enable
    	if (!Soft_I2C_WriteByte(register4.word & 0xff)) { Soft_I2C_Stop(); return 0; }//bit[3.2] = 01 - RDS Interrupt pin

    	// Reg 05h: Сетка частот (FM диапазон 64-108 МГц, шаг 10 кГц) - 0x3ddf
    	register5.bit.VOLUME = volume;//28;//: 5; // 0x00 is the lowest and 0x1F is highest (0dBFS). 2dB each
    	register5.bit.SPACE = space;//2;//2;//: 2;   // Channel Spacing; See AM and FM Channel Space table above.
    	register5.bit.BAND = band;//0;//3;//: 2;    // Band Select. See AM and Fm Band table above.
    	register5.bit.SEEKTH = 0;//: 7;
    	if (!Soft_I2C_WriteByte(register5.word >> 8)) { Soft_I2C_Stop(); return 0; }//0x0A); // Дефолт для FM
    	if (!Soft_I2C_WriteByte(register5.word & 0xff)) { Soft_I2C_Stop(); return 0; }//0x00); // BAND=00, SPACE=00

    	// Reg 06h: CLK SEL
    	register6.bit.SKCNT = 15;//: 4;  //!< See details above.
    	register6.bit.SKSNR = 30;//: 7;  //!< Seek SNR Threshold. Required channel SNR for a valid seek channel
    	register6.bit.CLKSEL = 0;//: 1; //!< Clock Select. 0 = External clock input; 1= Internal oscillator input.
		register6.bit.SMUTEA = 0;//: 2; //!< Softmute Attenuation; See table above.
		register6.bit.SMUTER = 0;//: 2; //!< Softmute Attack/Recover Rate; See table above
		if (!Soft_I2C_WriteByte(register6.word >> 8)) { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte(register6.word & 0xff)) { Soft_I2C_Stop(); return 0; }

		//Reg07:
		register7.word = 0x0901;
		if (!Soft_I2C_WriteByte(register7.word >> 8)) { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte(register7.word & 0xff)) { Soft_I2C_Stop(); return 0; }

		//Reg08:
		register8.word = 0xac90;
		if (!Soft_I2C_WriteByte(register8.word >> 8)) { Soft_I2C_Stop(); return 0; }
		if (!Soft_I2C_WriteByte(register8.word & 0xff)) { Soft_I2C_Stop(); return 0; }
    Soft_I2C_Stop();

    if (!BK1088_WriteRegister_BitBang(BOOT_CONF2_REG, 0x004A)) return 0;
    if (!BK1088_WriteRegister_BitBang(BOOT_CONF4_REG, 0x3E00)) return 0;
    if (!BK1088_WriteRegister_BitBang(BOOT_CONF10_REG, 0x0080)) return 0;
    if (!BK1088_WriteRegister_BitBang(ANALOG_CONF1, 0x4CA2)) return 0;
    if (!BK1088_WriteRegister_BitBang(ANALOG_CONF2_0, 0x8820)) return 0;
    if (!BK1088_WriteRegister_BitBang(ANALOG_CONF2_1, 0x0200)) return 0;

    // Обязательная пауза, чтобы PLL опорного генератора захватил частоту 32.768 кГц
    HAL_DelayMs(400);

    return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088_SetFrequencyFM(uint16_t freq, bool dbg)
{
	switch (register5.bit.BAND) {
		case 0:
			min_freq = 6400;
			max_freq = 10800;
	    break;
		case 1://East Europe
			min_freq = 6400;
			max_freq = 7600;
		break;
		case 2://Japan
			min_freq = 7600;
			max_freq = 9100;
		break;
		case 3://Europe
			min_freq = 8700;
			max_freq = 10800;
		break;
	}

    // Ограничения для BAND=3 (87.0 - 108.0 МГц)
    if (freq < min_freq || freq > max_freq) {
    	devError |= devRF;
    	return 0;
    }

    // Расчет канала для сетки от 64.0 МГц с шагом 50 кГц
    register3.bit.CHAN = (freq - min_freq) / (getStepKHz(register5.bit.SPACE) / 10);
    register3.bit.TUNE = 1;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) {
    	devError |= devRF;
    	return 0;
    }
    Report(1, "[%s] min=%u max=%u freq=%u step=%u channel=%u\n",
    		typeName[dev_mode], min_freq, max_freq, freq, getStepKHz(register5.bit.SPACE), register3.bit.CHAN);
    //
    uint16_t cnt = 1000;
    uint32_t start = HAL_Millis();
    while (cnt) {
    	HAL_DelayMs(1);
    	if (!BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word)) {
    		devError |= devRF;
    		return 0;
    	}
    	if (register10.bit.STC) break;
    	cnt--;
    }
    if (dbg)
    	Report(1, "Wait fixed freq done, cnt=%u reg10=0x%04X time=%ums\n",
    			  cnt, register10.word, (HAL_Millis() - start) * 10);
    if (!cnt) return 0;

    // ШАГ 2: Сброс бита тюнинга (TUNE = 0, фиксируем частоту)
    register3.bit.TUNE = 0;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(300);

    return 1;
}
//------------------------------------------------------------------------------
#ifdef SET_FM_SCAN
// Автопоиск FM-станции вверх или вниз с вызовом вашей функции установки частоты
// start_freq: текущая частота (в тех же единицах, что принимает ваша функция, например, в кГц: 100000 или в десятках кГц: 10000)
// min_freq, max_freq: границы диапазона в тех же единицах (например, 87500 и 108000)
// step: шаг перестройки (например, 100 для кГц или 10 для десятков кГц)
// seek_up: 1 = поиск вверх, 0 = поиск вниз
uint32_t BK1088E_Seek_FM(uint32_t start_freq, uint32_t min_freq, uint32_t max_freq, uint32_t step, uint8_t seek_up)
{
	uint32_t current_freq = start_freq;
	uint16_t reg02, reg0A, reg0B;
	uint16_t max_steps = (uint16_t)((max_freq - min_freq) / step);

    // Пороги захвата для FM (отсекают шум эфира и гармоники кварца)
    const uint8_t MIN_RSSI = 25; // Минимальный уровень сигнала (дБмкВ)
    const uint8_t MIN_SNR  = 4;  // Минимальное соотношение сигнал/шум (0..15)

    // Приглушаем звук (DMUTE = 1) на время сканирования
    BK1088_ReadRegister_BitBang(0x02, &reg02);
    reg02 |= (1 << 14);
    BK1088_WriteRegister_BitBang(0x02, reg02);

    for (uint16_t i = 0; i < max_steps; i++) {
        // Сдвигаем частоту с циклическим переходом через границы
        if (seek_up) {
            current_freq += step;
            if (current_freq > max_freq) current_freq = min_freq;
        } else {
            if (current_freq <= min_freq) current_freq = max_freq;
            else current_freq -= step;
        }

        // ---> ЗАМЕНИТЕ ЭТУ СТРОКУ НА ВЫЗОВ ВАШЕЙ РАБОЧЕЙ ФУНКЦИИ FM <---
        BK1088_SetFrequencyFM(current_freq / 100, false);//Your_Working_FM_SetFreq(current_freq);

        // Пауза 15-20 мс для стабилизации детектора SNR и АРУ
        // Замените на вашу функцию задержки (например, HAL_Delay(20))
        HAL_DelayMs(20);//for (volatile uint32_t d = 0; d < 40000; d++);

        // Читаем регистры статуса 0x0A и 0x0B
        BK1088_ReadRegister_BitBang(0x0A, &reg0A);
        BK1088_ReadRegister_BitBang(0x0B, &reg0B);

        uint8_t rssi  = reg0A & 0x00FF;
        uint8_t afcrl = (reg0A >> 12) & 0x01;
        uint8_t snr   = (reg0B >> 8) & 0x0F;

        // Проверяем критерии захвата станции
        if ((afcrl == 0) && (rssi >= MIN_RSSI) && (snr >= MIN_SNR)) {
            break; // Станция найдена!
        }
    }

    // Включаем звук обратно (DMUTE = 0)
    reg02 &= ~(1 << 14);
    BK1088_WriteRegister_BitBang(0x02, reg02);

    return current_freq;
}
/**/
void BK1088_ScanBand(void)
{
uint16_t status = 0;
uint16_t read_chan = 0;
uint32_t timeout;
uint16_t freq;
uint8_t rssi;
uint16_t val = 0;
uint16_t actual_channel = 0;

    switch (register5.bit.BAND) {
    	case 0:
    		min_freq = 640;
    		max_freq = 1080;
    	break;
    	case 1://East Europe
    		min_freq = 640;
    		max_freq = 760;
    	break;
    	case 2://Japan
    		min_freq = 760;
    		max_freq = 910;
    	break;
    	case 3://Europe
    		min_freq = 870;
    		max_freq = 1080;
    	break;
    }

    Report(1, "--- ЗАПУСК СКАНИРОВАНИЯ FM ДИАПАЗОНА (%u.%u - %u.%u МГц) ---\n",
    		  min_freq / 10, min_freq % 10, max_freq / 10, max_freq % 10);

    // Шаг 1: Сбрасываем частоту в самое начало диапазона (87.0 МГц, канал 0)
    // Отправляем пакет: Reg02h=0xC001, Reg03h=0x8000 (TUNE=1, CHAN=0), Reg04h=0x0803, Reg05h=0x0A1F
    Soft_I2C_Start();
    	Soft_I2C_WriteByte(BK1088_I2C_ADDR);
    	Soft_I2C_WriteByte(POWER_CONF_REG << 1);
    	Soft_I2C_WriteByte(0x60); //MUTE L_R
    	Soft_I2C_WriteByte(0x01); // Reg 02h
    	Soft_I2C_WriteByte(0x80);
    	Soft_I2C_WriteByte(0x00); // Reg 03h (TUNE=1, CHAN=0)

    	Soft_I2C_WriteByte(0x11);//08);
    	Soft_I2C_WriteByte(0x80);//03); // Reg 04h

    	//Soft_I2C_WriteByte(0x0A); Soft_I2C_WriteByte(0x1F); // Reg 05h
    	uint16_t *value = (uint16_t *)&register5;
    	Soft_I2C_WriteByte((*value) >> 8);//0x0A); // Дефолт для FM
    	Soft_I2C_WriteByte((*value) & 0xff);//0x00); // BAND=3, SPACE=2
    Soft_I2C_Stop();

    HAL_DelayMs(100);

    // Выключаем TUNE, фиксируя начало диапазона
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, actual_channel | 0x8000)) devError |= devRF;

    HAL_DelayMs(50);

    // === ОСНОВНОЙ ЦИКЛ ПОИСКА ===
    while (1) {
        // Шаг 2: Запускаем аппаратный SEEK вверх по частоте (SEEK=1, SEEKUP=1 -> это бит 14 и бит 9)
        // 0x4000 (Bit 14) | 0x0200 (Bit 9) = 0x4200
    	val = 0x6301;
    	if (!BK1088_WriteRegister_BitBang(POWER_CONF_REG, val)) devError |= devRF;
    	//BK1088_WriteRegister_BitBang(CHANNEL_REG, actual_channel);//TUNE=1


        // Шаг 3: Ждем завершения поиска (ждем флаг STC или ошибку SF/BL в регистре статуса)
        timeout = 1000; // Защита от вечного цикла (~2.5 секунды на станцию)
        do {
            HAL_DelayMs(10);
            if (!BK1088_ReadRegister_BitBang(STATUS2_REG, &status)) devError |= devRF;
            timeout--;
        } while (((status & STC_MASK) == 0) && (timeout > 0)); // Ждем строго флаг STC (Bit 14)
        if (!timeout) {
            Report(1, "Сканирование завершено по таймауту\n");
            break;
        }

        // Если уперлись в конец диапазона (Band Limit) или таймаут — выходим из сканирования
        if ((status & (1 << 13)) || (!timeout)) {
            Report(1, "Сканирование завершено (достигнут край диапазона).\n");
            break;
        }

        // Шаг 4: Станция найдена! Считываем реальный канал из регистра 0Bh
        if (!BK1088_ReadRegister_BitBang(READ_CHANNEL_REG, &read_chan)) devError |= devRF;

        // Вытаскиваем RSSI (младшие 7 бит регистра 0x0A)
        rssi = status & 0x007F;
        // Маска для READCHAN (младшие 15 бит регистра 0x0B)
        actual_channel = read_chan & 0x7FFF;
        freq = min_freq + actual_channel;

        // Выводим найденную станцию в консоль
        Report(1, "Найдена станция: CH: %d | Частота: %u KГц | RSSI: %d\n", actual_channel, freq, rssi);

        // Шаг 5: Обязательно сбрасываем бит SEEK, подготавливая чип к следующему шагу
        Soft_I2C_Start();
        	Soft_I2C_WriteByte(BK1088_I2C_ADDR);
        	Soft_I2C_WriteByte(POWER_CONF_REG << 1);
        	Soft_I2C_WriteByte(0x60);
        	Soft_I2C_WriteByte(0x01); // Reg 02h SEEK=0

        	Soft_I2C_WriteByte((uint8_t)(actual_channel >> 8) | 0x80);
        	Soft_I2C_WriteByte((uint8_t)(actual_channel & 0x7FFF)); // Reg 03h (сохраняем канал)
        Soft_I2C_Stop();

        HAL_DelayMs(1000); // Небольшая пауза, чтобы пользователь услышал звук найденной станции
    }

    if (!BK1088_WriteRegister_BitBang(POWER_CONF_REG, 0x8001)) devError |= devRF;
}
#endif
//------------------------------------------------------------------------------
uint8_t setVolume(uint8_t vol, bool dbg)
{
uint8_t ret = 0;

	if (vol > MAX_VOLUME) return ret;

	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}
	if (vol != register5.bit.VOLUME) {
		register5.bit.VOLUME = vol;
		ret = BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word);
		if (!ret) devError |= devRF;
		if (dbg) {
			Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
					register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
		}
	}

	return ret;
}
//------------------------------------------------------------------------------
uint8_t getVolume(bool dbg)
{
	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}

	return (uint8_t)register5.bit.VOLUME;
}
//------------------------------------------------------------------------------
uint8_t setStep(uint8_t vol, bool dbg)
{
uint8_t ret = 0;

	if (vol > 3) return ret;

	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
					register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}

	if (vol != register5.bit.SPACE) {
		register5.bit.SPACE = vol;
		ret = BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word);
		if (!ret) devError |= devRF;
		if (dbg) {
			Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
						register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
		}
	}

	return ret;
}
//------------------------------------------------------------------------------
uint8_t getStep(bool dbg)
{
	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				  register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}
	return (uint8_t)register5.bit.SPACE;
}
//------------------------------------------------------------------------------
uint8_t setBand(uint8_t vol, bool dbg)
{
uint8_t ret = 0;

	if (vol > 3) return ret;

	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
					register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}
	if (vol != register5.bit.BAND) {
		register5.bit.BAND = vol;
		ret = BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word);
		if (!ret) devError |= devRF;
		if (dbg) {
			Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
						register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
		}
	}

	return ret;
}
//------------------------------------------------------------------------------
uint8_t getBand(bool dbg)
{
	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}

	return (uint8_t)register5.bit.BAND;
}
//------------------------------------------------------------------------------
uint8_t setBandStep(uint8_t band, uint8_t step, bool dbg)
{
uint8_t ret = 0;

	if ((band > 3) || (step > 3)) return ret;
	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}

	register5.bit.BAND = band;
	register5.bit.SPACE = step;
	ret = BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word);
	if (!ret) devError |= devRF;
	if (dbg) {
		Report(1, "Reg5 : 0x%04X | VOLUME=%u SPACE=%u BAND=%u SEEKTH=%u\n",
				register5.word, register5.bit.VOLUME, register5.bit.SPACE, register5.bit.BAND, register5.bit.SEEKTH);
	}

	return ret;
}
//------------------------------------------------------------------------------
void getAnyData(uint8_t *band, uint8_t *space, uint8_t *volume)
{
	*band = register5.bit.BAND;
	*space = register5.bit.SPACE;
	*volume = register5.bit.VOLUME;
}
//------------------------------------------------------------------------------
uint8_t getStepKHz(uint8_t step)
{
	if (dev_mode == FM_MODE) {
		switch (step) {
			case 0://10e3
				return 10;
			case 1://50e3
				return 50;
			case 2://100e3
				return 100;
			case 3://200e3
				return 200;
		}
	} else if (dev_mode == AM_MODE) {
		switch (step) {
			case 0://1e3
				return 1;
			case 1://5e3
				return 5;
			case 2://9e3
				return 9;
			case 3://10e3
				return 10;
		}
	}

	return 0;
}
//------------------------------------------------------------------------------
uint16_t convChanToFreq(uint16_t chan)
{
	switch (dev_mode) {
		case FM_MODE:
			return (chan * (getStepKHz(register5.bit.SPACE) / 10)) + min_freq;
		case AM_MODE:
			//return (chan + min_freq);
			return chan * getStepKHz(register5.bit.SPACE) + min_freq;
	}

	return min_freq;
}
//------------------------------------------------------------------------------
uint16_t getFreq(uint8_t *rssi)
{
	if (dev_mode == FM_MODE) {
		switch (register5.bit.BAND) {
			case 0://FULL
			case 1://East Europe
				min_freq = 6400;
			break;
			case 2://Japan
				min_freq = 7600;
			break;
			case 3://Europe
				min_freq = 8700;
			break;
		}
	} else if (dev_mode == AM_MODE) {
		switch (register5.bit.BAND) {
			case 0://LW
				min_freq = 153;	//00: LW 153~279e3
				max_freq = 279;
			break;
			case 1://MW
				min_freq = 520;//01: MW 520~1710e3
				max_freq = 1710;
			break;
			case 2://SW
				min_freq = 2300;//10: SW 2.3~21.85e6
				max_freq = 21850;
			break;
			case 3://MW
				min_freq = 522;//11: MW 522~1710e3
				max_freq = 1710;
			break;
		}
	}
	uint16_t ret = 0;
	uint16_t chan = 0;
	if (BK1088_ReadRegister_BitBang(READ_CHANNEL_REG, &chan)) {

		ret = convChanToFreq(chan & 0x7fff);

		if (BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word))
			*rssi = register10.bit.RSSI;
		else
			devError |= devRF;
	} else devError |= devRF;

	return ret;
}
//------------------------------------------------------------------------------
uint8_t getRssi()
{
uint8_t ret = 0;

	if (BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word))
		ret = register10.bit.RSSI;
	else
		devError |= devRF;

	return ret;
}
//------------------------------------------------------------------------------
uint8_t mute(bool mt)
{
	if (mt) {
		register2.word |= 0x6000;
	} else {
		register2.word &= 0x8fff;
		register2.word |= 0x8000;
	}

	uint8_t ret = BK1088_WriteRegister_BitBang(POWER_CONF_REG, register2.word);
	if (!ret) devError |= devRF;

	return ret;
}
//------------------------------------------------------------------------------
#ifdef SET_IRQ_RDS
uint8_t readRDS(uint16_t *pack)
{
uint8_t reg = RDS1_REG;

	for (uint8_t i = 0; i < 4; i++) {
		if (!BK1088_ReadRegister_BitBang(reg++, (pack + i))) {
			devError |= devRF;
			return 0;
		}
	}

	return 1;
}
#endif
//------------------------------------------------------------------------------
bk_reg10 *getStatusReg()
{
	return &register10;
}
//------------------------------------------------------------------------------
uint8_t readStatus()
{
	if (!BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word)) {
		devError |= devRF;
		return 0;
	}

	return 1;
}
//------------------------------------------------------------------------------
void prnReg(uint8_t reg)
{
	switch (reg) {
		case 2:
			Report(1, "REG%u[0x%04X]\n\tDSMUTE=%u\n\tMUTEL=%u\n\tMUTER=%u\n\tMONO=%u\n\tSTEREO=%u\n\tSKMODE=%u\n\tSEEKUP=%u\n\tSEEK=%u\n\tSKAFCRL=%u\n\tDISABLE=%u\n\tSNR_REF=%u\n\tENABLE=%u\n",
					  reg, register2.word, register2.bit.DSMUTE, register2.bit.MUTEL, register2.bit.MUTER, register2.bit.MONO,
					  register2.bit.STEREO, register2.bit.SKMODE, register2.bit.SEEKUP, register2.bit.SEEK,
					  register2.bit.SKAFCRL, register2.bit.DISABLE,register2.bit.SNR_REF, register2.bit.ENABLE);
		break;
		case 3:
			Report(1, "REG%u[0x%04X]\n\tTUNE=%u\n\tCHAN=%u\n",
					   reg, register3.word, register3.bit.TUNE, register3.bit.CHAN);
		break;
		case 4:
			Report(1, "REG%u[0x%04X]\n\tRDSIEN=%u\n\tSTCIEN=%u\n\tAFCINV=%u\n\tRDSEN=%u\n\tDE=%u\n\tTCPILOT=%u\n\tBLNDADJ=%u\n\tGPIO3=%u\n\tGPIO2=%u\n\tGPIO1=%u\n",
					  reg, register4.word, register4.bit.RDSIEN, register4.bit.STCIEN, register4.bit.AFCINV, register4.bit.RDSEN,
					  register4.bit.DE, register4.bit.TCPILOT, register4.bit.BLNDADJ, register4.bit.GPIO3, register4.bit.GPIO2, register4.bit.GPIO1);
		break;
		case 5:
			Report(1, "REG%u[0x%04X]\n\tSEEKTH=%u\n\tBAND=%u\n\tSPACE=%u\n\tVOLUME=%u\n",
					  reg, register5.word, register5.bit.SEEKTH, register5.bit.BAND, register5.bit.SPACE, register5.bit.VOLUME);
		break;
		case 6:
			Report(1, "REG%u[0x%04X]\n\tSMUTER=%u\n\tSMUTEA=%u\n\tCLKSEL=%u\n\tSKSNR=%u\n\tSKCNT=%u\n",
					  reg, register6.word, register6.bit.SMUTER, register6.bit.SMUTEA, register6.bit.CLKSEL, register6.bit.SKSNR, register6.bit.SKCNT);
		break;
		case 7:
			Report(1, "REG%u[0x%04X]\n\tLINE_IN=%u\n\tSWITCH=%u\n\tMODE=%u\n\tSIQ=%u\n\tIMPEN=%u\n\tBPDE=%u\n\tIMPTH=%u\n\tSTGAIN=%u\n\tFMGAIN=%u\n",
					reg, register7.word, register7.bit.LINE_IN, register7.bit.SWITCH, register7.bit.MODE, register7.bit.SIQ,
					register7.bit.IMPEN, register7.bit.BPDE, register7.bit.IMPTH, register7.bit.STGAIN,register7.bit.FMGAIN);
		break;
		case 10:
			Report(1, "REG%u[0x%04X]\n\tRDSR=%u\n\tSTC=%u\n\tSF_BL=%u\n\tAFCRL=%u\n\tCNTIMP=%u\n\tST=%u\n\tRSSI=%u\n",
					  reg, register10.word, register10.bit.RDSR, register10.bit.STC, register10.bit.SF_BL,
					  register10.bit.AFCRL, register10.bit.CNTIMP, register10.bit.ST, register10.bit.RSSI);
		break;
		default : {
			uint16_t word = 0;
			if (BK1088_ReadRegister_BitBang(reg, &word))
				Report(1, "REG%u=0x%04X\n", reg, word);
			else
				devError |= devRF;
		}

	}

}
//------------------------------------------------------------------------------
uint8_t setGPIO3(uint8_t val)
{
	register4.bit.GPIO3 = val & 3;
	uint8_t ret = BK1088_WriteRegister_BitBang(SYS_CONF1_REG, register4.word);
	if (!ret) devError |= devRF;

	return ret;
}
//------------------------------------------------------------------------------
uint8_t rdsOnOff(bool on)
{
	if (on) {
		register4.bit.RDSIEN = 1;// enable interrupt RDS
		register4.bit.RDSEN = 1;// enable RDS
		register4.bit.GPIO2 = 1;//IRQ RDS pin
	} else {
		register4.bit.RDSIEN = 0;
		register4.bit.RDSEN = 0;
		register4.bit.GPIO2 = 3;
	}

	uint8_t ret = BK1088_WriteRegister_BitBang(SYS_CONF1_REG, register4.word);
	if (!ret) devError |= devRF;

	return ret;
}
//------------------------------------------------------------------------------
bool checkRDS()
{
	if (register4.bit.RDSIEN && register4.bit.RDSEN && (register4.bit.GPIO2 == 1))
		return true;
	else
		return false;
}
//------------------------------------------------------------------------------
uint8_t rdsCount()
{
	return (uint8_t)register10.bit.CNTIMP;
}
//------------------------------------------------------------------------------
/*
 * @brief Переключение аудиовыхода BK1088E на линейные входы LIN1 / RIN1
 * @param volume Уровень громкости от 0 до 31 (0x00 .. 0x1F)
 * @return 1 при успехе, 0 при ошибке обмена по I2C
 *
 *
	Что именно делают биты [15:14] в Reg 0x07 на чипе BK1088E
	Согласно внутренней спецификации FAE Beken для BK1088E:
	Дефолтное значение 0x0900: в двоичном виде это 0000 1001 0000 0000 — биты 15 и 14 равны 00 (штатный режим тюнера, вход Line-In выключен).
	Бит 14 (0x4000): включает сквозной режим Line-In (1 = Line-In включен, 0 = радио). При его установке значение Reg 0x07 меняется с 0x0900 на 0x4900.
	Бит 15 (0x8000): выбирает между первой и второй парой линейных входов:
	• 0 — активны LIN1 / RIN1 (выводы 20 и 19, итоговое слово 0x4900);
	• 1 — активны LIN2 / RIN2 (выводы 18 и 17, итоговое слово 0xC900).
 *
 *
 */
uint8_t BK1088E_SetLineIn(uint8_t line_in)//uint8_t vol)// 0..31
{

    if (!BK1088_ReadRegister_BitBang(TEST1_REG, &register7.word)) {
    	devError |= devRF;
    	return 0;
    }
    register7.bit.SWITCH = 1; // |= (1U << 14);  // Активация входного каскада Line-In
    register7.bit.LINE_IN = (!line_in) ? 0 : 1; //word &= 0x7fff;      // Выбор канала - IN1 (bit15=0)
    if (!BK1088_WriteRegister_BitBang(TEST1_REG, register7.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(250);

    return 1;
}
//------------------------------------------------------------------------------
/*
 * @brief Возврат аудиовыхода BK1088E в режим FM-тюнера
 * @param volume Уровень громкости от 0 до 15 (0x00 .. 0x0F)
 * @return 1 при успехе, 0 при ошибке обмена по I2C
 * Бит 14 (0x4000): включает сквозной режим Line-In (1 = Line-In включен, 0 = радио). При его установке значение Reg 0x07 меняется с 0x0900 на 0x4900.
	Бит 15 (0x8000): выбирает между первой и второй парой линейных входов:
	• 0 — активны LIN1 / RIN1 (выводы 20 и 19, итоговое слово 0x4900);
	• 1 — активны LIN2 / RIN2 (выводы 18 и 17, итоговое слово 0xC900).
 */
uint8_t BK1088E_SetFMMode(void)
{
	//------------------------------------------------------------------
	if (!BK1088_ReadRegister_BitBang(POWER_CONF_REG, &register2.word)) {
		devError |= devRF;
		return 0;
	}
	register2.bit.MONO = 0;
	register2.bit.STEREO = 1;
	if (!BK1088_WriteRegister_BitBang(POWER_CONF_REG, register2.word)) {
		devError |= devRF;
		return 0;
	}
	//------------------------------------------------------------------
    if (!BK1088_ReadRegister_BitBang(TEST1_REG, &register7.word)) {
    	devError |= devRF;
    	return 0;
    }
    register7.bit.MODE = 0; //FM mode !!!
    register7.bit.SWITCH = 0; // |= (1U << 14);  // Активация входного каскада Line-In//register7.word &= ~(1U << 14);
    if (!BK1088_WriteRegister_BitBang(TEST1_REG, register7.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(250);

    return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088E_SwitchToRadio(void)
{
    if (!BK1088_ReadRegister_BitBang(TEST1_REG, &register7.word)) {
    	devError |= devRF;
    	return 0;
    }
    register7.bit.SWITCH = 0; // |= (1U << 14);  // Активация входного каскада Line-In//register7.word &= ~(1U << 14);
    if (!BK1088_WriteRegister_BitBang(TEST1_REG, register7.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(250);

    return 1;
}
//------------------------------------------------------------------------------
// Переключение BK1088E в режим AM (средние волны) и настройка на частоту
// freq_khz: частота в кГц (например, 999 или 1413)
// step_khz: шаг сетки (9 для Европы/РФ, 10 для Америки)
// example - (am=1:730.10)
uint8_t BK1088E_SetAMMode(uint8_t band, uint16_t freq_khz, uint8_t step_khz, uint8_t vol)
{
uint8_t space_bits = 3;//(step_khz == 10) ? 0x03 : 0x01; // 0x01 = 5 кГц, 0x03 = 10 кГц
	switch (step_khz) {
		case 1:
			space_bits = 0;
		break;
		case 5:
			space_bits = 1;
		break;
		case 9:
			space_bits = 2;
		break;
	}
	switch (band) {
		case 0://LW
			min_freq = 153;	//00: LW 153~279e3
			max_freq = 279;
	    break;
		case 1://MW
			min_freq = 520;//01: MW 520~1710e3
			max_freq = 1710;
	    break;
		case 2://SW
			min_freq = 2300;//10: SW 2.3~21.85e6
			max_freq = 21850;
	    break;
		case 3://MW
			min_freq = 522;//11: MW 522~1710e3
			max_freq = 1710;
	    break;
	}
	if (freq_khz < min_freq || freq_khz > max_freq) {
	    	devError |= devRF;
	    	return 0;
	}

	//------------------------------------------------------------------
	if (!BK1088_ReadRegister_BitBang(POWER_CONF_REG, &register2.word)) {
		devError |= devRF;
		return 0;
	}
	register2.bit.MONO = 1;
	register2.bit.STEREO = 0;
	if (!BK1088_WriteRegister_BitBang(POWER_CONF_REG, register2.word)) {
		devError |= devRF;
		return 0;
	}
	//------------------------------------------------------------------

	//---------   включаем режим AM  --------------------
    if (!BK1088_ReadRegister_BitBang(TEST1_REG, &register7.word)) {
    	devError |= devRF;
    	return 0;
    }
    register7.bit.MODE = 1;//AM mode !!! //word |= (1 << 13);
    if (!BK1088_WriteRegister_BitBang(TEST1_REG, register7.word)) {
    	devError |= devRF;
    	return 0;
    }
    //---------------------------------------------------

    //----- Настраиваем диапазон AM и шаг сетки ---------
    // BAND[1:0] (биты 7:6)  = 11 (0x3 -> AM, сигнал берётся с pin 5 AMI)
    // SPACE[1:0] (биты 5:4) = 10 (0x2 -> 9 кГц) или 11 (0x3 -> 10 кГц)
    if (!BK1088_ReadRegister_BitBang(SYS_CONF2_REG, &register5.word)) {
    	devError |= devRF;
    	return 0;
    }
    register5.bit.BAND = band;//01: MW 520~1710e3 //word &= ~((0x03 << 6) | (0x03 << 4));
    register5.bit.SPACE = space_bits;//word |= (0x03 << 6) | (space_bits << 4);
    register5.bit.VOLUME = vol;
    if (!BK1088_WriteRegister_BitBang(SYS_CONF2_REG, register5.word)) {//0x05, reg);
    	devError |= devRF;
    	return 0;
    }
    //-----------------------------------------------------

    //----- Настройка на частоту (16-битный канал) --------
    uint16_t channel = (freq_khz - min_freq) / getStepKHz(register5.bit.SPACE);//register5.bit.SPACE;//step_khz;
Report(1, "[%s] min=%u max=%u freq=%u step=%u channel=%u\n", typeName[dev_mode], min_freq, max_freq, freq_khz, step_khz, channel);
    if (!BK1088_ReadRegister_BitBang(CHANNEL_REG, &register3.word)) {//0x00, &reg);
    	devError |= devRF;
    	return 0;
    }
    register3.bit.CHAN = channel & 0x7fff;
    register3.bit.TUNE = 1;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) { // Запись канала
    	devError |= devRF;
    	return 0;
    }
    HAL_DelayMs(2);
    //
    uint16_t cnt = 1000;
    while (--cnt) {
    	HAL_DelayMs(1);
    	if (!BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word)) {
    		devError |= devRF;
    		return 0;
    	}
    	if (register10.bit.STC) break;
    }
    //
    register3.bit.TUNE = 0;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(300);


    return 1;
}
//------------------------------------------------------------------------------
uint8_t BK1088_SetFrequencyAM(uint16_t freq, bool dbg)
{
	switch (register5.bit.BAND) {
		case 0://LW
			min_freq = 153;	//00: LW 153~279e3
			max_freq = 279;
		break;
		case 1://MW
			min_freq = 520;//01: MW 520~1710e3
			max_freq = 1710;
		break;
		case 2://SW
			min_freq = 2300;//10: SW 2.3~21.85e6
			max_freq = 21850;
		break;
		case 3://MW
			min_freq = 522;//11: MW 522~1710e3
			max_freq = 1710;
		break;
	}

    // Ограничения для BAND=3 (87.0 - 108.0 МГц)
    if (freq < min_freq || freq > max_freq) {
    	devError |= devRF;
    	return 0;
    }

    // Расчет канала
    register3.bit.CHAN = (freq - min_freq) / getStepKHz(register5.bit.SPACE);
    register3.bit.TUNE = 1;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) {
    	devError |= devRF;
    	return 0;
    }
    Report(1, "[%s] min=%u max=%u freq=%u step=%u channel=%u\n",
    		typeName[dev_mode], min_freq, max_freq, freq, getStepKHz(register5.bit.SPACE), register3.bit.CHAN);

    //
    uint16_t cnt = 1000;
    uint32_t start = HAL_Millis();
    while (cnt) {
    	HAL_DelayMs(1);
    	if (!BK1088_ReadRegister_BitBang(STATUS2_REG, &register10.word)) {
    		devError |= devRF;
    		return 0;
    	}
    	if (register10.bit.STC) break;
    	cnt--;
    }
    if (dbg)
    	Report(1, "Wait fixed freq done, cnt=%u reg10=0x%04X time=%ums\n",
    			  cnt, register10.word, (HAL_Millis() - start) * 10);
    if (!cnt) return 0;

    // ШАГ 2: Сброс бита тюнинга (TUNE = 0, фиксируем частоту)
    register3.bit.TUNE = 0;
    if (!BK1088_WriteRegister_BitBang(CHANNEL_REG, register3.word)) {
    	devError |= devRF;
    	return 0;
    }

    HAL_DelayMs(300);

    return 1;
}
//------------------------------------------------------------------------------
/*
// Быстрая смена частоты без Power Down (для режимов SW и AM)
// freq_khz: новая частота в кГц (например, 9505)
// step_khz: текущий шаг сетки (5 для SW; 9 или 10 для AM)
void BK1088E_FastTune_AM_SW(uint16_t freq_khz, uint8_t step_khz)
{
uint16_t reg00, reg0A;
uint16_t channel = freq_khz / step_khz;

    // 1. Сбрасываем бит TUNE (бит 15 в Reg 0x00)
    BK1088_ReadRegister_BitBang(0x00, &reg00);
    reg00 &= ~(1 << 15);
    BK1088_WriteRegister_BitBang(0x00, reg00);

    // 2. Записываем новый 16-битный код канала в Reg 0x03
    BK1088_WriteRegister_BitBang(0x03, channel);

    // 3. Запускаем настройку синтезатора (TUNE = 1)
    reg00 |= (1 << 15);
    BK1088_WriteRegister_BitBang(0x00, reg00);

    // 4. Ждём завершения настройки по флагу STC (бит 14 в Reg 0x0A)
    uint16_t timeout = 200;
    do {
        BK1088_ReadRegister_BitBang(0x0A, &reg0A);
        timeout--;
    } while (((reg0A & (1 << 14)) == 0) && (timeout > 0));

    // 5. Сбрасываем бит TUNE обратно в 0
    reg00 &= ~(1 << 15);
    BK1088_WriteRegister_BitBang(0x00, reg00);
}
*/
//------------------------------------------------------------------------------
#ifdef SET_BFO

	// Установка точного значения регистра TOP для TIMER32_1 (32 МГц)
	// top - значение делителя (частота = 32000000 / (top + 1))
	// При top = 0 — остановка BFO
	void MIK32_BFO_SetTop(uint32_t top) {
	    if (!top) {
	        if (bfo_initialized) {
	            HAL_Timer32_Stop(&htimer32_bfo);
	            HAL_Timer32_Channel_Disable(&htimer32_ch_bfo);
	        }
	        Report(1, "[BFO] Stopped\n");
	        return;
	    }

	    if (!bfo_initialized) {
	        __HAL_PCC_GPIO_0_CLK_ENABLE();
	        GPIO_InitTypeDef GPIO_InitStruct = {0};
	        GPIO_InitStruct.Pin = GPIO_PIN_0; // PORT0_0 (TIMER32_1_CH1)
	        GPIO_InitStruct.Mode = HAL_GPIO_MODE_TIMER_SERIAL;
	        GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;
	        HAL_GPIO_Init(GPIO_0, &GPIO_InitStruct);

	        htimer32_bfo.Instance = TIMER32_1;
	        htimer32_bfo.Top = top;
	        htimer32_bfo.Clock.Source = TIMER32_SOURCE_PRESCALER;
	        htimer32_bfo.Clock.Prescaler = 0; // 32 МГц
	        htimer32_bfo.CountMode = TIMER32_COUNTMODE_FORWARD;
	        HAL_Timer32_Init(&htimer32_bfo);

	        htimer32_ch_bfo.TimerInstance = TIMER32_1;
	        htimer32_ch_bfo.ChannelIndex = TIMER32_CHANNEL_1;
	        htimer32_ch_bfo.PWM_Invert = TIMER32_CHANNEL_NON_INVERTED_PWM;//TIMER32_PWM_NON_INVERTED;
	        htimer32_ch_bfo.Mode = TIMER32_CHANNEL_MODE_PWM;//TIMER32_MODE_PWM;
	        htimer32_ch_bfo.OCR = top / 2;
	        HAL_Timer32_Channel_Init(&htimer32_ch_bfo);

	        HAL_Timer32_Channel_Enable(&htimer32_ch_bfo);
	        HAL_Timer32_Start(&htimer32_bfo);
	        bfo_initialized = 1;
	    } else {
	        // Штатное обновление через стандартные функции mik32-hal:
	        HAL_Timer32_Stop(&htimer32_bfo);
	        htimer32_bfo.Top = top;
	        htimer32_ch_bfo.OCR = top / 2;
	        HAL_Timer32_Top_Set(&htimer32_bfo, top);
	        HAL_Timer32_Channel_OCR_Set(&htimer32_ch_bfo, top / 2);
	        HAL_Timer32_Channel_Enable(&htimer32_ch_bfo);
	        HAL_Timer32_Start(&htimer32_bfo);
	    }

	    uint32_t freq_hz = 32000000UL / (top + 1);
	    Report(1, "[BFO] TOP=%lu -> Freq=%lu Hz (3rd harm=%lu Hz)\n", top, freq_hz, freq_hz * 3);
	}
	//
	void MIK32_BFO_SetFreq(uint32_t freq_hz)
	{
	    if (freq_hz == 0) {
	        MIK32_BFO_SetTop(0);
	        return;
	    }
	    uint32_t top = (32000000UL / freq_hz) - 1;
	    MIK32_BFO_SetTop(top);
	}
	// Вызывается по касанию сенсорной кнопки "BFO ON/OFF" на MPR121
	void BFO_OnOff()
	{
	    bfo_active = !bfo_active;
	    if (bfo_active) {
	        MIK32_BFO_SetTop(bfo_top);
	    } else {
	        MIK32_BFO_SetTop(0);
	    }
	}
	// Вызывается по касанию/удержанию сенсорных кнопок "+" и "-" (когда bfo_active == 1)
	void BFO_StepUp()
	{
	    if (bfo_active && bfo_top > 10) {
	        bfo_top--; // Частота BFO выше
	        MIK32_BFO_SetTop(bfo_top);
	    }
	}
	//
	void BFO_StepDown()
	{
	    if (bfo_active && bfo_top < 2000) {
	        bfo_top++; // Частота BFO ниже
	        MIK32_BFO_SetTop(bfo_top);
	    }
	}


#endif

