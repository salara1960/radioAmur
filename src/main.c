/*
"Стрекочущу кузнецу
 В зленем блате сущу,
 Ядовиту червецу
 По злакам ползущу..."
 	 В.К.Тредиаковский
*/


#include "func.h"
#include "bk1088.h"
#include "st7789.h"
#include "mpr121.h"
#include "eeprom.h"
#include "enc.h"

/*
${cross_prefix}${cross_objcopy} -O binary "${BuildArtifactFileBaseName}.elf" "${BuildArtifactFileBaseName}.bin" && ls -la | grep "${BuildArtifactFileBaseName}.*"

burn_mik32.sh radioAmur.hex

*/

//------------------------------------------------------------------------------

const char *uname = "MIK32 + BK1088"; //"K1948BK018 BK1088";

//------------------------------------------------------------------------------

bool key_enable = true;
int8_t enc_acc = 0;     // Накопительный счётчик импульсов (-4 .. +4)
volatile uint32_t btn_press_time  = 0;
volatile uint8_t  btn_is_pressed  = 0;

#ifdef SET_RESTART_WDT
	WDT_HandleTypeDef hwdt;
	HAL_StatusTypeDef ini_wdt = HAL_OK;
#endif

#ifdef SET_IRQ_RDS
	bool rds_enable = false;
	uint8_t cnt_rds = 0, last_cnt_rds = 0;
#endif

const int8_t max_item = 3;
int8_t item = menuNone;
const char *all_item[] = {"Freq", "Step", "Exit"};

//------------------------------------------------------------------------------

void DMA_CH1_Init(DMA_InitTypeDef *hdma);

//------------------------------------------------------------------------------
void SystemClock_Config(void)
{
    PCC_InitTypeDef PCC_OscInit = {0};

    PCC_OscInit.OscillatorEnable = PCC_OSCILLATORTYPE_ALL;
    PCC_OscInit.FreqMon.OscillatorSystem = PCC_OSCILLATORTYPE_OSC32M;
    PCC_OscInit.FreqMon.ForceOscSys = PCC_FORCE_OSC_SYS_UNFIXED;
    PCC_OscInit.FreqMon.Force32KClk = PCC_FREQ_MONITOR_SOURCE_OSC32K;
    PCC_OscInit.AHBDivider = 0;
    PCC_OscInit.APBMDivider = 0;
    PCC_OscInit.APBPDivider = 0;
    PCC_OscInit.HSI32MCalibrationValue = 128;
    PCC_OscInit.LSI32KCalibrationValue = 8;
    PCC_OscInit.RTCClockSelection = PCC_RTC_CLOCK_SOURCE_AUTO;
    PCC_OscInit.RTCClockCPUSelection = PCC_CPU_RTC_CLOCK_SOURCE_OSC32K;

    HAL_PCC_Config(&PCC_OscInit);
}
//------------------------------------------------------------------------------
void GPIO_Init()
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_PCC_GPIO_0_CLK_ENABLE();
    __HAL_PCC_GPIO_1_CLK_ENABLE();
    __HAL_PCC_GPIO_2_CLK_ENABLE();
    __HAL_PCC_EPIC_CLK_ENABLE();
    __HAL_PCC_GPIO_IRQ_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_7; // p2.7 - sec led
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_OUTPUT;
    GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;
    HAL_GPIO_Init(GPIO_2, &GPIO_InitStruct);

#ifdef SET_CTRL_MP3
    initCtrlPins();
#endif

#ifdef SET_ENCODER
    GPIO_InitStruct.Pin  = ENC_CLK_PIN | ENC_DT_PIN;//GPIO_PIN_0 | GPIO_PIN_8;
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_INPUT;
    GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP; // уже стоит триггер Шмидта
    HAL_GPIO_Init(ENC_PORT, &GPIO_InitStruct);
    // прерывание по изменению фронта на D3 (PORT0.0) через свободную линию GPIO_LINE_4
    HAL_GPIO_InitInterruptLine(GPIO_MUX_PORT0_0_LINE_4, GPIO_INT_MODE_CHANGE);
#endif

#ifdef SET_IRQ_RDS
    // RDS from bk1088 (PORT0.10) !!!
    GPIO_InitStruct.Pin = RDS_PIN;
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_INPUT;
    HAL_GPIO_Init(RDS_PORT, &GPIO_InitStruct);
    HAL_GPIO_InitInterruptLine(GPIO_MUX_PORT0_10_LINE_2, GPIO_INT_MODE_FALLING);//GPIO_INT_MODE_CHANGE);
#endif

#ifdef SET_DCF77
    //GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DCF77_PIN;
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_INPUT;
    GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP;
    HAL_GPIO_Init(DCF77_PORT, &GPIO_InitStruct);

    // Настройка линии прерываний GPIO_LINE_0 на PORT 0.8 по обоим фронтам (CHANGE)
    HAL_GPIO_InitInterruptLine(GPIO_MUX_PORT0_8_LINE_0, GPIO_INT_MODE_CHANGE);
#endif

#ifdef SET_MPR121
    irqKBD();
#endif
}
//------------------------------------------------------------------------------
void USART_Init(uint8_t port)
{
	if (!port) {
		logPort = &husart;
		prt = logPort;

		prt->Instance = UART_0;
		prt->transmitting = Enable;
		prt->receiving = Enable;
		prt->frame = Frame_8bit;
		prt->parity_bit_inversion = Disable;
		prt->bit_direction = LSB_First;
		prt->stop_bit = StopBit_1;
		prt->mode = Asynchronous_Mode;
		prt->xck_mode = XCK_Mode3;
		prt->rts_mode = AlwaysEnable_mode;
		prt->dma_tx_request = Enable;// Разрешить активацию DMA по запросу USART0
		prt->channel_mode = Duplex_Mode;
		prt->baudrate = speed;
	} else {
#ifdef SET_AIR
		airPort = &husart1;
		prt = airPort;

		prt->Instance = UART_1;
		prt->transmitting = Enable;
		prt->receiving = Enable;
		prt->frame = Frame_8bit;
		prt->parity_bit_inversion = Disable;
		prt->bit_direction = LSB_First;
		prt->stop_bit = StopBit_1;
		prt->mode = Asynchronous_Mode;
		prt->xck_mode = XCK_Mode3;
		prt->rts_mode = AlwaysEnable_mode;
		prt->dma_tx_request = Disable;// Разрешить активацию DMA по запросу USART0
		prt->channel_mode = Duplex_Mode;
		prt->baudrate = speed;
#endif
	}

	if (HAL_USART_Init(prt) != HAL_OK) devError |= devUART;
}
//------------------------------------------------------------------------------
HAL_StatusTypeDef TSENS_Init()
{
    htsens.Instance = ANALOG_REG;

    htsens.Clock = HAL_TSENS_OSC32K;
    htsens.Frequency = 3000;

    return HAL_TSENS_Init(&htsens);
}
//------------------------------------------------------------------------------
void DMA_CH0_Init(DMA_InitTypeDef *hdma)
{
    hdma_ch0.dma = hdma;

    hdma_ch0.ChannelInit.Channel = DMA_CHANNEL_0;
    hdma_ch0.ChannelInit.Priority = DMA_CHANNEL_PRIORITY_HIGH;

    hdma_ch0.ChannelInit.ReadMode = DMA_CHANNEL_MODE_MEMORY;
    hdma_ch0.ChannelInit.ReadInc = DMA_CHANNEL_INC_ENABLE;
    hdma_ch0.ChannelInit.ReadSize = DMA_CHANNEL_SIZE_BYTE; // data_len должно быть кратно read_size
    hdma_ch0.ChannelInit.ReadBurstSize = 0;                // read_burst_size должно быть кратно read_size
    hdma_ch0.ChannelInit.ReadRequest = DMA_CHANNEL_USART_0_REQUEST;
    hdma_ch0.ChannelInit.ReadAck = DMA_CHANNEL_ACK_DISABLE;

    hdma_ch0.ChannelInit.WriteMode = DMA_CHANNEL_MODE_PERIPHERY;
    hdma_ch0.ChannelInit.WriteInc = DMA_CHANNEL_INC_DISABLE;
    hdma_ch0.ChannelInit.WriteSize = DMA_CHANNEL_SIZE_BYTE; // data_len должно быть кратно write_size
    hdma_ch0.ChannelInit.WriteBurstSize = 0;                // write_burst_size должно быть кратно read_size
    hdma_ch0.ChannelInit.WriteRequest = DMA_CHANNEL_USART_0_REQUEST;
    hdma_ch0.ChannelInit.WriteAck = DMA_CHANNEL_ACK_ENABLE;
}
//------------------------------------------------------------------------------
HAL_StatusTypeDef DMA_Init(void)
{
HAL_StatusTypeDef ret = HAL_OK;

    hdma.Instance = DMA_CONFIG;
    hdma.CurrentValue = DMA_CURRENT_VALUE_ENABLE;
    ret = HAL_DMA_Init(&hdma);
    if (!ret) {
    	DMA_CH0_Init(&hdma);
    	DMA_CH1_Init(&hdma);
    } else {
    	devError |= devDMA;
    }

    return ret;
}
//------------------------------------------------------------------------------
void DMA_CH1_Init(DMA_InitTypeDef *hdma)
{
    hdma_ch1.dma = hdma;

    /* Настройки канала */
    hdma_ch1.ChannelInit.Channel = DMA_CHANNEL_1;
    hdma_ch1.ChannelInit.Priority = DMA_CHANNEL_PRIORITY_VERY_HIGH;

    hdma_ch1.ChannelInit.ReadMode = DMA_CHANNEL_MODE_MEMORY;
    hdma_ch1.ChannelInit.ReadInc = DMA_CHANNEL_INC_ENABLE;
    hdma_ch1.ChannelInit.ReadSize = DMA_CHANNEL_SIZE_BYTE; /* data_len должно быть кратно read_size */
    hdma_ch1.ChannelInit.ReadBurstSize = 0;                /* read_burst_size должно быть кратно read_size */
    hdma_ch1.ChannelInit.ReadRequest = DMA_CHANNEL_SPI_1_REQUEST;
    hdma_ch1.ChannelInit.ReadAck = DMA_CHANNEL_ACK_DISABLE;

    hdma_ch1.ChannelInit.WriteMode = DMA_CHANNEL_MODE_PERIPHERY;
    hdma_ch1.ChannelInit.WriteInc = DMA_CHANNEL_INC_DISABLE;
    hdma_ch1.ChannelInit.WriteSize = DMA_CHANNEL_SIZE_BYTE; /* data_len должно быть кратно write_size */
    hdma_ch1.ChannelInit.WriteBurstSize = 0;                /* write_burst_size должно быть кратно read_size */
    hdma_ch1.ChannelInit.WriteRequest = DMA_CHANNEL_SPI_1_REQUEST;
    hdma_ch1.ChannelInit.WriteAck = DMA_CHANNEL_ACK_DISABLE;
}
//
HAL_StatusTypeDef SPI_InitPort(void)
{
	__HAL_PCC_GPIO_0_CLK_ENABLE();
	__HAL_PCC_GPIO_1_CLK_ENABLE();
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	// Настраиваем только три пина: 0 (MISO), 1 (MOSI), 2 (CLK)
	GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_2; // Из библиотеки mik32_hal_gpio.h
	GPIO_InitStruct.Mode = HAL_GPIO_MODE_SERIAL;   // Режим альтернативной функции
	GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP;       // Без подтяжки (или настройте под ведомого)
	HAL_GPIO_Init(GPIO_1, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = ST7789_RST_PIN | ST7789_DC_PIN;
    GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_OUTPUT;
    GPIO_InitStruct.Pull = HAL_GPIO_PULL_UP;
    HAL_GPIO_Init(GPIO_0, &GPIO_InitStruct);

    HAL_GPIO_WritePin(ST7789_RST_PORT, ST7789_RST_PIN, GPIO_PIN_HIGH);
    HAL_GPIO_WritePin(ST7789_DC_PORT, ST7789_DC_PIN, GPIO_PIN_HIGH);

	spi.Instance = SPI_1;

    /* Режим SPI */
    spi.Init.SPI_Mode = HAL_SPI_MODE_MASTER;

    /* Настройки mode = 3 */
    spi.Init.CLKPhase = SPI_PHASE_ON;
    spi.Init.CLKPolarity = SPI_POLARITY_HIGH;
    spi.Init.ThresholdTX = SPI_THRESHOLD_DEFAULT;

    /* Настройки для ведущего */
    spi.Init.BaudRateDiv = SPI_BAUDRATE_DIV4; //_DIV4 - 8MHz
    spi.Init.Decoder = SPI_DECODER_NONE;
    spi.Init.ManualCS = SPI_MANUALCS_ON;
    spi.Init.ChipSelect = SPI_CS_NONE;

    HAL_StatusTypeDef ret = HAL_SPI_Init(&spi);
    if (ret != HAL_OK) devError |= devSPI;

#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)
    reinitKey();
#endif

    return ret;
}
//------------------------------------------------------------------------------
/*void softReset()
{
	DISABLE_INTERRUPTS();
	void (*boot_reset_vector)(void) = (void (*)(void))0x80000000;
	boot_reset_vector();
	while (1) {
		__asm__ volatile("nop");
	}
	//
	write_csr(mtvec, 0x80000000); // Задать адрес входа в прерывание как 0x800000C0
    asm volatile("la ra, 0x80000000\n\t"
                 "jalr ra");
    while (1);
	//
}
*/
#ifdef SET_RESTART_WDT
	//
	HAL_StatusTypeDef InitWDT()
	{
		bool ret = false;

		hwdt.Instance = WDT;
		hwdt.Init.Clock = HAL_WDT_OSC32M;//HAL_WDT_OSC32K;
		hwdt.Init.ReloadMs = 250;
		ret = HAL_WDT_Init(&hwdt, 1000);//WDT_TIMEOUT_DEFAULT);
		if (ret != HAL_OK) {
			Report(1, "HAL_WDT_Init error -> 'restart' function not support !\n");
		} else {
			Report(1, "HAL_WDT_Init OK -> 'restart' function support\n");
		}

		return ret;
	}
	//
	void softReset(void)
	{
		if (ini_wdt == HAL_OK) HAL_WDT_Start(&hwdt, WDT_TIMEOUT_DEFAULT);
	}
#else
	void softReset(void)
	{
		// 1. Блокируем прерывания ядра, чтобы ресет прошел атомарно
		//__asm__ volatile("csrci mstatus, 8");

		// 2. Вместо прыжка на 0x80000000, прыгаем на абсолютный нуль (Аппаратный ROM-загрузчик чипа)
		__asm__ volatile (
						"csrci mstatus, 8\n\t"
						"li t0, 0x00000000\n\t"  // Загружаем адрес начала ROM
						"li sp, 0x00084000\n\t"  // Сбрасываем указатель стека на всякий случай
						"jr t0\n\t"              // Прыгаем в загрузчик
		);

		//
		while (1) {
			__asm__ volatile("nop");
		}
	}
#endif
//------------------------------------------------------------------------------
#ifdef SET_SYS_TMR
	//--------------------------------------------------------------------------
	static inline uint64_t SCR1_GetTime64(void)
	{
		uint32_t hi, lo;

		do {
			hi = SCR1_TIMER->MTIMEH;
			lo = SCR1_TIMER->MTIME;
		} while (hi != SCR1_TIMER->MTIMEH);

		return ((uint64_t)hi << 32) | lo;
	}
	//--------------------------------------------------------------------------
	// Вспомогательная функция безопасной записи 64-битного порога MTIMECMP
	static inline void SCR1_SetCompare64(uint64_t cmp)
	{
		// Сначала ставим максимум в старшее слово, чтобы избежать ложного срабатывания при обновлении
		SCR1_TIMER->MTIMECMPH = 0xFFFFFFFF;
		SCR1_TIMER->MTIMECMP  = (uint32_t)(cmp & 0xFFFFFFFF);
		SCR1_TIMER->MTIMECMPH = (uint32_t)(cmp >> 32);
	}
	//--------------------------------------------------------------------------
	void SCR1_Timer_1ms_Init(void)
	{
		HAL_SCR1_Timer_Init(HAL_SCR1_TIMER_CLKSRC_INTERNAL, 0);//HAL_SCR1_TIMER_CLK_HCLK, 0); // Тактирование от HCLK (32 МГц), делитель 1

		// Устанавливаем первое срабатывание через 1 мс от текущего значения счетчика
		uint64_t now = SCR1_GetTime64();
		SCR1_SetCompare64(now + TIMER_TICK_1MS);

		// Разрешаем прерывание машинного таймера (бит MTIE в регистре mie)
		set_csr(mie, MIE_MTIE);
		HAL_IRQ_EnableInterrupts();
	}
	//--------------------------------------------------------------------------
#endif
//------------------------------------------------------------------------------
int main()
{
    SystemClock_Config();

    queFlag = initEvt(&que);

    GPIO_Init();
#ifdef SET_SYS_TMR
    SCR1_Timer_1ms_Init();//HAL_Time_SCR1TIM_Init();
#endif

    dma = DMA_Init();

    bool enc_clr = true;
#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)
    int32_t enc_val = 0;
    uint32_t cnt_key = 0;
	#ifdef SET_ENCODER_HARD
    	uint16_t enc_last = 0xFFFF;
    	uint16_t enc_cur = 0;
    	//
		Timer16_1_Encoder_Init();
	#endif
#endif

#ifdef SET_TIMER32
    Timer32_1_Init();
#endif

    USART_Init(0);
    uint32_t lmask = HAL_EPIC_UART_0_MASK;
#ifdef SET_AIR
    USART_Init(1);
    lmask |= HAL_EPIC_UART_1_MASK;
#endif
#ifdef SET_ENCODER_HARD
    lmask |= HAL_EPIC_TIMER16_1_MASK;
#endif
#ifdef SET_TIMER32
    lmask |= HAL_EPIC_TIMER32_1_MASK;
    HAL_Timer32_Value_Clear(&htimer32_1);
    HAL_Timer32_InterruptMask_Set(&htimer32_1, TIMER32_INT_OVERFLOW_M);
    HAL_Timer32_Start(&htimer32_1);
#endif

    HAL_EPIC_MaskLevelSet(lmask);
#if defined(SET_IRQ_RDS) || defined(SET_ENCODER) || defined(SET_MPR121) || defined(SET_DCF77)
    HAL_EPIC_MaskEdgeSet(HAL_EPIC_GPIO_IRQ_MASK);
#endif
    HAL_IRQ_EnableInterrupts();
    HAL_USART_RXNE_EnableInterrupt(logPort);
#ifdef SET_AIR
    HAL_USART_RXNE_EnableInterrupt(airPort);
#endif


#ifdef SET_ENCODER_HARD
    HAL_Timer16_Counter_Start_IT(&htimer16_1, ENCODER_MAX_COUNT);
    HAL_Timer16_SetInterruptMask(&htimer16_1, TIMER16_INT_ARRM_M |
                                                  TIMER16_INT_UP_M   |
                                                  TIMER16_INT_DOWN_M);
#endif
    //--------------------------------------------------------------

    setRTC(epoch);
    LastTime = HAL_RTC_GetTime(&hrtc);

    sens = TSENS_Init();
    if (sens == HAL_OK) {
    	temp = ltemp = HAL_TSENS_SingleStart(&htsens, 0).value;
    }


    char stz[32] = {0};
    Report(0, "\n");
    Report(1, "Start:\n\tLED on PIN2.7\n\tused RTC\n\tused TSENS\n\tused USART0");
    if (!dma) Report(0, " with DMA_CH0");
#ifdef SET_AIR
    Report(0, "\n\tused USART1 for AirDevice");
#endif
    if (queFlag) Report(0, "\n\twith queue event (deep %u)", MAX_QREC);
    Report(0, "\n\tIPS display ST7789 present on SPI port");
#ifdef SET_BK1088
    Report(0, "\n\tRadio chip BK1088 present on software I2C port");
#endif
#ifdef SET_TIMER32
    Report(0, "\n\tStart Timer32_1 OK (period 1 ms)");
#endif
#ifdef SET_EEPROM_DATA
    Report(0, "\n\tUse EEPROM page #%u (%u bytes) for starting data", edata_page, sizeof(eeprom_t));
#endif
#ifdef SET_DCF77
    Report(0, "\n\tDCF77 (RC8000) receiver started on PORT 0.8");
#endif
    Report(0, "\n");


#ifdef SET_EEPROM_DATA
    EEPROM_Init();

    if (!edataEmpty()) { // page not empty -> restore radio data from EEPROM
    	if (edataPOP(&freq, &dev_mode, &volume, &space, &band)) {
    		prnEdata();
    		save_freq = freq;
    		save_space = space;
    		save_band = band;
    	}
    }
#endif

#ifdef SET_RESTART_WDT
    ini_wdt = InitWDT();
#endif

#ifdef SET_MPR121
    HAL_StatusTypeDef err = HAL_OK;
    if ((err = _I2C_Init()) == HAL_OK) {
    	Report(1, "I2C1 port for KBD init OK\n");
    	//--------------------------------------------------------------
    	//     Init i2c device
    	kbdPresent = KBD_getAddr(&kbdAddr);
    	if (kbdPresent) {
    		kbdInitOk = kbdInit();
    		if (kbdInitOk) {
    			kbdEnable = true;
    			Report(1, "KBD MPR121 init OK (addr=0x%X)\n", kbdAddr);
    		} else Report(1, "KBD MPR121 init Error\n");
    	} else Report(1, "Error: KBD_getAddr() == %s\n", kbdPresent ? "true" : "false");
    	//--------------------------------------------------------------
    } else Report(1, "I2C1 port for KBD init Error - #%d\n", err);
    if (kbdEnable) {
    	uint8_t dat[2] = {0};
    	kbdReadRegs(TS1, dat, 2);
    }
#endif


    char screen[32] = {0};
    uint16_t last_line = 0;
    const FontDef *tFont = &Font_16x26;
    const FontDef *fFont = &Font_16x28;
    if (SPI_InitPort() == HAL_OK) {
    	Report(1, "Init SPI port for ST7789 OK\n");
    	ST7789_Init(WHITE);
    	last_line = (ST7789_HEIGHT / tFont->height) - 1;
    	ST7789_Fill(0, 0, ST7789_WIDTH - 1, tFont->height + 2, BLACK);
    	clrLine(last_line, tFont->height, BLACK);
    	int dl = sprintf(screen, "MIK32 + BK1088");
    	uint16_t x = (ST7789_WIDTH - (dl * tFont->width)) >> 1;
    	ST7789_WriteString(x, getY(last_line, tFont->height), screen, *tFont, CYAN, BLACK);
    	ipsOn(1);
    } else {
    	Report(1, "Error while init SPI port\n");
    }

    /**/
    while (HAL_USART_RXNE_ReadFlag(logPort)) {
    	HAL_USART_ReadByte(logPort);
    	HAL_DelayUs(250);
    }
    /**/

#ifdef SET_CTRL_MP3
    HAL_DelayMs(500);
    startPlayStop(START_STOP_PULSE);
    keyPlayStop = false;
    HAL_DelayMs(START_STOP_PULSE);
    stopPulse(who);
    tmr_ctrl = 0;
    HAL_DelayMs(500);
    //
    uint16_t tmp_freq = freq;
    char str_freq[32] = {0};
    char *uk_freq = NULL;
    uint16_t menuX = 0;
    char str_menu[23] = {0};
    bool set_enter = false;
#endif


    Soft_I2C_Init();
    Report(1, "Soft I2C for BK1088 init OK\n");

#ifdef SET_FM_SCAN
    uint8_t scan_flag = 0;
#endif
    uint8_t reg = 1;
    uint16_t radio_id = 0;
    bool on_mute = false;

#ifdef SET_IRQ_RDS
    	uint16_t pack[4] = {0};
#endif
    if (BK1088_PowerUp()) {
    	BK1088_ReadRegister_BitBang(reg, &radio_id);
    	Report(1, "Radio chip ID : 0x%04X -> '%s'\n", radio_id, (radio_id == 0x1080) ? "BK1088" : "Unknown");
    	HAL_DelayMs(50);
    	if (BK1088_Radio_Init(band, volume, space)) {
    		//rdsOnOff(rds_on);
#ifdef SET_IRQ_RDS
    		if (checkRDS()) {
    			readRDS(&pack[0]);
    		} else {
    			Report(1, "RDS not set !\n");
    		}
#endif
    		HAL_DelayMs(100);
    		switch (dev_mode) {
    			case FM_MODE:
    				putEvt(rfEvt, 0, &que);
    			break;
    			case AM_MODE:
    				putEvt(amEvt, 0, &que);
    			break;
    			case SD_MODE:
    				putEvt(mp3Evt, 0, &que);
    			break;
    		}
#ifdef SET_IRQ_RDS
    		rds_enable = true;
#endif
    	}
    }


    //--------------------------------------------------------------


#ifdef SET_AIR
    //sprintf(stz, "AT+RESET\r\n");
    //airSend(stz);
    uint32_t tmr_air = get_tmr(25);
#endif

    if (sens == HAL_OK) HAL_TSENS_ContinuousStart(&htsens);

    char *uki = NULL, *uk = NULL;
    uint32_t param = 0;
    bool rst_big = false, rstFlag = false;

    //
    memset(rx_buf, 0, BUFFER_LENGTH);
    rx_pointer = 0;
    char stk[32] = {0};
    //


    while (1) {

    	if (queFlag) {

#ifdef SET_DCF77
    		if (new_bit_ready) {
    			new_bit_ready = false;
    			if (bit_index > 0) {
    				if (dcf_bit) Report(1, "Bit %02d = %d (%lu ms)\n", bit_index - 1, dcf_bits[bit_index - 1], last_width_ms);
    			}
    		}
    		if (frame_ready) {// Обработка завершённого минутного кадра
    			frame_ready = false;
    			if (decode_dcf77_frame(&current_time)) {
    				Report(1, "[SYNC OK] Current Time (UTC+2): %02d:%02d:00  %02d.%02d.20%02d\n",
    					current_time.hour,
						current_time.minute,
						current_time.day,
						current_time.month,
						current_time.year);
    				//
    				int dln = sprintf(tps, "%02d:%02d %02d.%02d.%02d",
    						current_time.hour,
							current_time.minute,
							current_time.day,
							current_time.month,
							current_time.year);
    				uint16_t x = (ST7789_WIDTH - (dln * tFont->width)) >> 1;
    				ST7789_WriteString(x, 1, screen, *tFont, GREEN, WHITE);
    				//
    			} else {
    				Report(1, "[SYNC ERR] Parity or frame error, waiting next minute...\n");
    			}
    		}

#endif

#ifndef SET_QUE_SEC
    		if (!rstFlag) {
    			CurrentTime = HAL_RTC_GetTime(&hrtc);
    			if (CurrentTime.Seconds != LastTime.Seconds) {
    				//seconda++;
    				LastTime = CurrentTime;
    				int dln = itTime(screen);
    				uint16_t x = (ST7789_WIDTH - (dln * tFont->width)) >> 1;
    				ST7789_WriteString(x, 1, screen, *tFont, YELLOW, BLACK);
    				if (dev_mode != SD_MODE) putEvt(rssiEvt, 0, &que);
    				HAL_GPIO_TogglePin(GPIO_2, GPIO_PIN_7);
    			}
    		}
#endif


#ifdef SET_AIR
    		if (tmr_air) {
    			if (check_tmr(tmr_air)) {
    				tmr_air = 0;
    				putEvt(air_rstEvt, 0, &que);
    			}
    		}
#endif

    		evt = getEvt(&que, &param);

    		switch (evt) {
    			case secEvt:
#ifdef SET_QUE_SEC
    				if (!rstFlag) {
    					int dln = itTime(screen);
    					uint16_t x = (ST7789_WIDTH - (dln * tFont->width)) >> 1;
    					ST7789_WriteString(x, 1, screen, *tFont, YELLOW, BLACK);
    					if (dev_mode != SD_MODE) {
    						putEvt(rssiEvt, 0, &que);
    					}
    					HAL_GPIO_TogglePin(GPIO_2, GPIO_PIN_7);
    				}
#endif
    			break;
    			case air_rstEvt:
#ifdef SET_AIR
    				sprintf(stz, "AT+RESET\r\n");
    				airSend(stz);
#endif
    			break;
    			case cmdEvt:
    				uki = NULL;
#ifdef SET_AIR
    				if ((uki = strstr(buf, "at"))) {
    					strcat(uki, "\r\n");
    					airSend(uki);
    				} else
#endif
#ifdef SET_EEPROM_DATA
    				if (strstr(buf, "eeprom?")) {
    					prnEdata();
    				} else
#endif
#ifdef SET_DCF77
    				if (strstr(buf, "dcf")) {
    					if (dcf_bit) dcf_bit = false; else dcf_bit = true;
    					Report(1, "DCF_DEBUG %s\n", dcf_bit ? "ON" : "OFF");
    				} else
#endif
    				if ((uki = strstr(buf, "am="))) {//am=2:730.10
    					uki += 3;
    					if (strlen(uki) >= 5) {
    						amspace = 1;
    						uk = strchr(uki, '.');
    						if (uk) {
    							amspace = atol(uk + 1);
    							*uk = '\0';
    						}
    						uk = strchr(uki, ':');
    						if (uk) {
    							amfreq = atol(uk + 1);
    							*uk = '\0';
    						}
    						amband = atol(uki);
    						to_mode = AM_MODE;
    						putEvt(amEvt, 0, &que);
    					}
    				} else if (strstr(buf, "get")) {
    					putEvt(rfrEvt, 0, &que);
    				} else if (strstr(buf, "epoch")) {
    					if ((uki = strchr(buf, '='))) {
    						uki++;
    						if (strlen(uki) >= 10) {
    							epoch = atol(uki);
    							//set_varta(epoch);
    							setRTC(epoch);
    							calcTime(1, stz);
    							Report(1, "%s - %s\n", buf, stz);
#ifdef SET_EEPROM_DATA
    							//if (epoch > edata->epoch)
    								putEvt(pushEvt, 0, &que);
#endif
    						}
    					} else if ((uki = strchr(buf, '?'))) {
    						calcTime(1, stz);
    						Report(1, "%s - %s\n", buf, stz);
    					}
    				} else if ( (strstr(buf, "restart")) || (strstr(buf, "RESTART")) ) {
    					rstFlag = true;
    					if (strstr(buf, "RESTART")) rst_big = true; else rst_big = false;
    					putEvt(rstEvt, 0, &que);
    				} else if (strstr(buf, "cpu?")) {
    					temp = ltemp= HAL_TSENS_GetTemperature(&htsens);
    					Report(1, "%s - %lu.%02lu Deg.C\n", buf, temp / CONST_DELIT, MK_DROB(temp));
					} else if (strstr(buf, "time?")) {
						uint32_t ep = getRTC();
						if (ctime_r((const time_t *)&ep, stk)) {
							if ((uk = strchr(stk, '\n'))) *uk = '\0';
						}
    					Report(1, "%s - epoch:%lu '%s' ; sec:%lu ; msec:%lu\n", buf, ep, stk, seconda, get_tmr(0));
    				}
#ifdef SET_CTRL_MP3
    				else if (strstr(buf, "play")) {
    					//if (!keyPlayStop) {
    						Report(1, "%s mp3\n", buf);
    						tmr_ctrl = startPlayStop(START_STOP_PULSE);
    						keyPlayStop = true;
    						if (dev_mode == SD_MODE) {
    							strcpy(tps, "Play...");
    							mkLineCenter(tps, fFont->width);
    							ST7789_WriteString(0, getY(4, fFont->height), tps, *tFont, BLUE, WHITE);
    						}
    					//}
    				} else if (strstr(buf, "stop")) {
    					//if (keyPlayStop) {
    						Report(1, "%s mp3\n", buf);
    						tmr_ctrl = startPlayStop(START_STOP_PULSE);
    						keyPlayStop = false;
    						if (dev_mode == SD_MODE) {
    							strcpy(tps, "Pause...");
    							mkLineCenter(tps, fFont->width);
    							ST7789_WriteString(0, getY(4, fFont->height), tps, *tFont, BLUE, WHITE);
    						}
    					//}
    				}
#endif
    				else if (strstr(buf, "mp3")) {
    					to_mode = SD_MODE;
    					putEvt(mp3Evt, 0, &que);
    				} else if (strstr(buf, "fm")) {
    					to_mode = FM_MODE;
    					putEvt(rfEvt, 0, &que);
    				} else if ((uki = strstr(buf, "status"))) {
    					if (readStatus()) prnReg(STATUS2_REG);
    				} else if ((uki = strstr(buf, "rreg="))) {
    					uki += 5;
    					long rg = atol(uki);
    					if (rg < MAX_REGS) prnReg(rg);
    				} else if ((uki = strstr(buf, "wreg="))) {
    					uki += 5;
    					uk = strchr(uki, ':');
    					if (uk) {
    						uint16_t val = atol(uk + 1);
    						*uk = '\0';
    						long rg = atol(uki);
    						if (rg < MAX_REGS) {
    							if (BK1088_WriteRegister_BitBang(rg, val))
    								Report(1, "Write: Reg=%u Value=0x%04X\n", rg, val);
    						}
    					}
    				} else if ((uki = strstr(buf, "freq="))) {
    					if (dev_mode != SD_MODE) {
    						uki += 5;
    						uint16_t fr = atol(uki);
    						if (dev_mode == FM_MODE) {
    							if (BK1088_SetFrequencyFM(fr, false)) {
    								Report(1, "Set freq:%u.%u MHz\n", fr / CONST_DELIT, MK_DROB(fr));
    								putEvt(rfrEvt, 0, &que);
    							}
    						} else if (dev_mode == AM_MODE) {
    							if (BK1088_SetFrequencyAM(fr, false)) {
    								Report(1, "Set freq:%u KHz\n", fr);
    								putEvt(rfrEvt, 0, &que);
    							}
    						}
    					}
    				} else if (strstr(buf, "freq?")) {
    					if (dev_mode != SD_MODE) putEvt(rfrEvt, 0, &que);
    				} else if (strstr(buf, "rssi?")) {
    					if (dev_mode != SD_MODE) putEvt(rfrEvt, 0, &que);
    				}
#ifdef SET_FM_SCAN
    				else if ((uki = strstr(buf, "scan"))) {
    					if (!scan_flag && (dev_mode != SD_MODE)) {
    						scan_flag = true;
    						if (item == menuNone) {
    							clrLine(last_line, tFont->height, BLACK);
    							sprintf(tps, "Start scan..");
    							mkLineCenter(tps, tFont->width);//uint16_t x = (ST7789_WIDTH - (dlin * tFont->width)) >> 1;
    							ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, CYAN, BLACK);
    						}

    						//BK1088_ScanBand();
    						uint32_t cur_freq = BK1088E_Seek_FM(64100, 64000, 108000, 100, 1);
    						cur_freq /= 100;
    						Report(1, "Found station -> freq=%lu.%lu MHz\n", cur_freq / CONST_DELIT,MK_DROB(cur_freq));

    						if (item == menuNone) {
    							clrLine(last_line, tFont->height, BLACK);
    							sprintf(tps, "Stop scan");
    							mkLineCenter(tps, tFont->width);//x = (ST7789_WIDTH - (dlin * tFont->width)) >> 1;
    							ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, CYAN, BLACK);
    						}
    					}
    				}
#endif
    				else if ((uki = strstr(buf, "vol="))) {
    					uki += 4;
    					volume = atol(uki);
    					putEvt(volEvt, 0, &que);
    				} else if (strstr(buf, "vol?")) {
    					volume = getVolume(false);
    					Report(1, "Current VOLUME %u dBuV\n", volume);
    				} else if ( (uki = strstr(buf, "step=")) || (uki = strstr(buf, "STEP="))) {
    					if (dev_mode != SD_MODE) {
    						uki += 5;
    						uint8_t vol = atol(uki);
    						if (setSpaceFormKHZ(vol, (strstr(buf, "STEP=")) ? true : false)) Report(1, "Set step(space) to %u\n", vol);
    						putEvt(rfrEvt, 0, &que);
    					}
    				} else if (strstr(buf, "step?")) {
    					space = getStep(false);
    					Report(1, "Current STEP (space) '%s' (%u)\n", spaceKHz(space), space);
    				} else if ( (uki = strstr(buf, "band=")) || (uki = strstr(buf, "BAND="))) {
    					if (dev_mode != SD_MODE) {
    						uki += 5;
    						uint8_t vol = atol(uki);
    						if (setBand(vol, (strstr(buf, "BAND=")) ? true : false)) Report(1, "Set band to %u\n", vol);
    						putEvt(rfrEvt, 0, &que);
    					}
    				} else if (strstr(buf, "band?")) {
    					band = getBand(false);
    					Report(1, "Current BAND '%s' (%u)\n", bandName(band, dev_mode), band);
    				} else if ((uki = strstr(buf, "mute="))) {
    					uki += 5;
    					if (strstr(uki, "on")) on_mute = true; else on_mute = false;
    					putEvt(muteEvt, 0, &que);
    				} else if (strstr(buf, "next")) {
    					putEvt(nextEvt, 0, &que);
    				} else if (strstr(buf, "prev")) {
    					putEvt(prevEvt, 0, &que);
    				}
#ifdef SET_BFO
    				else if ((uki = strstr(buf, "bfo"))) {
    					if (dev_mode == AM_MODE) {
    						uint32_t bf = 0;
    						if ((uk = strchr(uki, '='))) {//bfo freq in Hz : 45500, 125000
    							bf = atol(uk + 1);
    							if (bf) {
    								bfo_top = (SYSTEM_FREQ_HZ / bf) - 1;
    							} else {
    								bfo_top = 0;
    							}
    							MIK32_BFO_SetTop(bfo_top);
    						} else if (strchr(uki, '+')) {
    							BFO_StepUp();
    						} else if (strchr(uki, '-')) {
    							BFO_StepDown();
    						}
    						//
    						bf = SYSTEM_FREQ_HZ / (bfo_top + 1);
    						sprintf(tps, "BFO:%lu Hz\n", bf);
    						mkLineCenter(tps, tFont->width);
    						ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    						//
    					}
    				}
#endif
#ifdef SET_EEPROM_DATA
    				else if (strstr(buf, "push")) {
    					putEvt(pushEvt, 0, &que);
    				} else if (strstr(buf, "pop")) {
    					uint16_t fr;
    					uint8_t vo, sp, ba;
    					if (edataPOP(&fr, &dev_mode, &vo, &sp, &ba)) {
    						prnEdata();
    						bool yes = false;
    						if (fr != freq){
    							if (BK1088_SetFrequencyFM(fr, false)) {
    								Report(1, "Set freq:%u.%u\n", fr / CONST_DELIT, MK_DROB(fr));
    								yes = true;
    							}
    						}
    						if (vo != volume) {
    							if (setVolume(vo, false)) Report(1, "Set volume to %u\n", vo);
    							yes = true;
    						}
    						if (sp != space) {
    							if (setStep(sp, false)) Report(1, "Set step(space) to %u\n", sp);
    							yes = true;
    						}
    						if (ba != band) {
    							if (setBand(ba, false)) Report(1, "Set band to %u\n", ba);
    							yes = true;
    						}
    						if (yes) putEvt(rfrEvt, 0, &que);
    					} else Report(1, "Error get EDATA area from EEPROM\n");
    				}
#endif
    				else {
    					Report(1, "Unknown cmd: '%s'\n", buf);
    				}
    				buf[0] = 0;
    			break;
    			case muteEvt:
    				if (mute(on_mute)) {
    					sprintf(tps, "Mute %s", on_mute ? "ON" : "OFF");
    					Report(1, "%s\n", tps);
    					if (enc_clr) {
    						enc_clr = false;
    						clrLine(last_line, tFont->height, BLACK);
    					}
    					mkLineCenter(tps, tFont->width);
    					ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    				}
    			break;
    			case volEvt:
    			{
    				if (setVolume(volume, false)) Report(1, "Set volume to %u\n", volume);
    				uint32_t prm = 0;
    				if (dev_mode == SD_MODE) prm = 1;
    				putEvt(rfrEvt, prm, &que);
    			}
    			break;
    			case nextEvt:
    				if (dev_mode != SD_MODE) {
    					uint16_t fr = freq;
    					if (++fr <= max_freq) {
    						uint8_t rt = 0;
    						switch (dev_mode) {
    							case FM_MODE:
    								rt = BK1088_SetFrequencyFM(fr, false);
    								if (rt) Report(1, "Set freq:%u.%u MHz\n", fr / CONST_DELIT, MK_DROB(fr));
    							break;
    							case AM_MODE:
    								rt = BK1088_SetFrequencyAM(fr, false);
    								if (rt) Report(1, "Set freq:%u KHz\n", fr);
    							break;
    						}
    						if (rt) putEvt(rfrEvt, 0, &que);
    					}
    				} else if (dev_mode == SD_MODE) {
#ifdef SET_CTRL_MP3
    					if (!tmr_ctrl)
    						tmr_ctrl = PlayNext(START_STOP_PULSE);
#endif
    				}
    			break;
    			case prevEvt:
    				if (dev_mode != SD_MODE) {
    					uint16_t fr = freq;
    					if (--fr >= min_freq) {
    						uint8_t rt = 0;
    						switch (dev_mode) {
    							case FM_MODE:
    								rt = BK1088_SetFrequencyFM(fr, false);
    								if (rt) Report(1, "Set freq:%u.%u MHz\n", fr / CONST_DELIT, MK_DROB(fr));
    							break;
    							case AM_MODE:
    								rt = BK1088_SetFrequencyAM(fr, false);
    								if (rt) Report(1, "Set freq:%u KHz\n", fr);
    							break;
    						}
    						if (rt) putEvt(rfrEvt, 0, &que);
    					}
    				} else if (dev_mode == SD_MODE) {
#ifdef SET_CTRL_MP3
    					if (!tmr_ctrl)
    						tmr_ctrl = PlayPrev(START_STOP_PULSE);
#endif
    				}
    			break;
    			case rfrEvt:
    				//if (!param) putEvt(prnEvt, param, &que);

    				if (dev_mode != SD_MODE) {
    					freq = getFreq(&rssi);
    					getAnyData(&band, &space, &volume);
    					//
    					switch (dev_mode) {
    						case FM_MODE:
    							sprintf(tps, "%u.%u MHz", freq / CONST_DELIT, MK_DROB(freq));
    						break;
    						case AM_MODE:
    							sprintf(tps, "%u KHz", freq);
    						break;
    					}
    					mkLineCenter(tps, fFont->width);
    					ST7789_WriteString(0, getY(2, fFont->height), tps, *tFont, MAGENTA, WHITE);
    					//
    					sprintf(tps, "%s:%s", typeName[dev_mode], bandName(band, dev_mode));
    					mkLineCenter(tps, tFont->width);
    					ST7789_WriteString(0, getY(last_line - 4, tFont->height), tps, *tFont, BLUE, WHITE);
    					//
    					if (rssi != last_rssi) last_rssi = rssi;
    					sprintf(tps, "Rssi:%u dBuV", rssi);
    					mkLineCenter(tps, tFont->width);
    					ST7789_WriteString(0, getY(last_line - 3, tFont->height), tps, *tFont, BLUE, WHITE);
    					//
    					sprintf(tps, "Space:%s", spaceKHz(space));
    					mkLineCenter(tps, tFont->width);
    					ST7789_WriteString(0, getY(last_line - 2, tFont->height), tps, *tFont, BLUE, WHITE);
    				}
    				if (volume != last_volume) last_volume = volume;
    				sprintf(tps, "Volume:%u", volume);
    				mkLineCenter(tps, tFont->width);
    				ST7789_WriteString(0, getY(last_line - 1, tFont->height), tps, *tFont, BLUE, WHITE);
    				//
    				if (!param) putEvt(prnEvt, param, &que);
    			break;
    			case rstEvt:
    				Report(1, "restart...\n");
#ifdef SET_EEPROM_DATA
    				if (rst_big) {
    					rst_big = false;
    					if (edataPush()) prnEdata();
    				}
#endif
    				clrLines(2, last_line - 1, tFont->height, WHITE);//ipsOn(0);
    				strcpy(tps, "Restarting...");
    				mkLineCenter(tps, fFont->width);
    				ST7789_WriteString(0, getY(last_line >> 1, fFont->height), tps, *tFont, RED, WHITE);
#ifdef SET_CTRL_MP3
    				if (!keyPlayStop) {
    					startPlayStop(START_STOP_PULSE);
    					HAL_DelayMs(START_STOP_PULSE);
    					stopPulse(who);
    					keyPlayStop = true;
    				}
#endif
    				softReset();
    			break;
    			case rdsEvt:
#ifdef SET_IRQ_RDS
    				if (readRDS(&pack[0])) {
    					//rds_t *rds = (rds_t *)&pack;
    					static uint32_t rds_count = 0;
    					cnt_rds = rdsCount();
    					rds_count++;
    					if (cnt_rds != last_cnt_rds) {
    						last_cnt_rds = cnt_rds;
    						Report(1, "RDS_PACK[%lu]: cnt=%u 0x%04X 0x%04X 0x%04X 0x%04X\n", rds_count, cnt_rds, pack[0], pack[1], pack[2], pack[3]);
    						if (item == menuNone) {
    							clrLine(last_line, tFont->height, BLACK);
    							sprintf(tps, "RDS[%lu]: %u\n", rds_count, cnt_rds);
    							mkLineCenter(tps, tFont->width);
    							ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    						}
    					}
    					memset(pack, 0, sizeof(pack));
    				}
#endif
    			break;
    			case airEvt:
#ifdef SET_AIR
    				Report(0, "%s", buf_air);
    				//if (strstr(buf_air, "restart")) {
    				//	strcpy(buf, buf_air);
    				//	putEvt(cmdEvt, &que);
    				//}
#endif
    			break;
    			case prnEvt:
    				if (!param) {
    					switch (dev_mode) {
    						case SD_MODE:
    							Report(1, "[%s] Current MODE:'SD_MODE'\n", typeName[dev_mode]);
    						break;
    						case FM_MODE:
    							Report(1, "[%s] Current BAND[%u]:'%s', FREQ:%u.%u MHz, RSSI:%udBuV, VOLUME:%u, SPACE[%u]:'%s'\n",
    								typeName[dev_mode], band, bandName(band, dev_mode),
									freq / CONST_DELIT,  MK_DROB(freq),
									rssi, volume, space, spaceKHz(space));
    						break;
    						case AM_MODE:
    							Report(1, "[%s] Current BAND[%u]:'%s', FREQ:%u KHz, RSSI:%udBuV, VOLUME:%u, SPACE[%u]:'%s'\n",
    								(band != 2) ? typeName[dev_mode] : "SW", band, bandName(band, dev_mode), freq, rssi, volume, space, spaceKHz(space));
    						break;
    					}
    				}
#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)
    				if (!key_enable) key_enable = true;
#endif
    			break;
    			case mp3Evt:
#ifdef SET_BFO
    				if ((dev_mode == AM_MODE) && (amband == 2)) BFO_OnOff(false);
#endif
    				//rds_on = false; rdsOnOff(rds_on);
    				if (!BK1088E_SetLineIn(LINE_IN1)) {
    					Report(1, "Error switch to MP3 mode\n");
    				} else {
    					dev_mode = SD_MODE;
    					save_freq  = freq;
    					save_space = space;
    					save_band  = band;
#ifdef SET_CTRL_MP3
    					if (!keyPlayStop) {
    						tmr_ctrl = startPlayStop(START_STOP_PULSE);
    						keyPlayStop = true;//play
    					}
#endif
    					Report(1, "Switch to MP3 mode OK '%s'\n", keyPlayStop ? "play" : "stop");
    					//
    					strcpy(tps, "MP3 Mode");
    					mkLineCenter(tps, fFont->width);
    					ST7789_WriteString(0, getY(2, fFont->height), tps, *tFont, MAGENTA, WHITE);
    					//
    					clrLines(last_line - 4, last_line - 2, tFont->height, WHITE);
    					strcpy(tps, "Play...");
    					mkLineCenter(tps, fFont->width);
    					ST7789_WriteString(0, getY(4, fFont->height), tps, *tFont, BLUE, WHITE);
    					//
    					putEvt(rfrEvt, 1, &que);
    				}
    			break;
    			case rfEvt://return to radio mode (FM/AM)
#ifdef SET_BFO
    				if ((dev_mode == AM_MODE) && (amband == 2)) BFO_OnOff(false);
#endif
    				//rds_on = true; rdsOnOff(rds_on);
    				if (!BK1088E_SetFMMode()) {
    					Report(1, "Error switch to RADIO mode\n");
    				} else {
#ifdef SET_CTRL_MP3
    					if (dev_mode == SD_MODE) {
    						tmr_ctrl = startPlayStop(START_STOP_PULSE);
    						keyPlayStop = false;//stop
    					}
#endif
    					dev_mode = FM_MODE;
    					freq  = save_freq;
    					space = save_space;
    					band  = save_band;
    					setBandStep(band, space, false);
    					Report(1, "Switch to RADIO mode OK '%s'\n", keyPlayStop ? "play" : "stop");
    					//
    					if (BK1088_SetFrequencyFM(freq, false)) putEvt(rfrEvt, 0, &que);
    				}
    			break;
    			case amEvt:
    			{
    				//rds_on = false; rdsOnOff(rds_on);
    				bool yes = true;
    				if (dev_mode == SD_MODE) {
    					if (!BK1088E_SwitchToRadio()) {
    						Report(1, "Error switch to RADIO mode\n");
    						yes = false;
    					}
    				}
    				if (yes) {
    					if (dev_mode == FM_MODE) {
    						save_freq = freq;
    						save_space = space;
    						save_band = band;
    					}
#ifdef SET_CTRL_MP3
    					if (dev_mode == SD_MODE) {
    						tmr_ctrl = startPlayStop(START_STOP_PULSE);
    						keyPlayStop = false;//stop
    					}
#endif
    					dev_mode = AM_MODE;
    					if (!BK1088E_SetAMMode(amband, amfreq, amspace, volume)) {
    						Report(1, "Error switch to AM mode\n");
    					} else {
    						Report(1, "Switch to AM mode OK (freq=%u KHz)\n", amfreq);
    						//
#ifdef SET_BFO
    						bool todo = false;
    						if (amband == 2) todo = true;
    						BFO_OnOff(todo);
#endif
    						//
    						clrLines(last_line - 6, last_line - 2, tFont->height, WHITE);
    						sprintf(tps, "%u KHz", amfreq);
    						mkLineCenter(tps, fFont->width);
    						ST7789_WriteString(0, getY(2, fFont->height), tps, *tFont, MAGENTA, WHITE);

    						putEvt(rfrEvt, 0, &que);
    					}
    				}
    			}
    			break;
#ifdef SET_ENCODER
    			case keyEvt:
    			case encEvt:
    				if (evt == keyEvt) {
    					cnt_key++;
    					Report(1, "Encoder: Key=%lu time=%lu\n", cnt_key, param);
    					if (param > TMR_RESTART) {// > 4 sec
    						putEvt(rstEvt, 0, &que);
    					} else if (param > TMR_MODE) {// > 1.5 sec
    						if (dev_mode == FM_MODE) putEvt(mp3Evt, 0, &que);
    						                    else putEvt(rfEvt, 0, &que);
    					}
    				} else {
    					if (param) enc_val++;//to right
    						  else enc_val--;//to left
    					Report(1, "Encoder: Val=%lu pin=%lu\n", enc_val, param);
    				}
    				if (enc_clr) {
    					enc_clr = false;
    					clrLine(last_line, tFont->height, BLACK);
    				}
    				sprintf(tps, "Key:%lu Val:%ld", cnt_key, enc_val);
    				mkLineCenter(tps, tFont->width);
    				ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    			break;
#endif
#ifdef SET_ENCODER_HARD
    			case keyEvt:
    				cnt_key++;
    				Report(1, "Encoder: Key=%lu time=%lu\n", cnt_key, param);
    				if (param > TMR_RESTART) {// > 4 sec
    					putEvt(rstEvt, 0, &que);
    				} else if (param > TMR_MODE) {// > 1.5 sec
    					if (dev_mode == FM_MODE) putEvt(mp3Evt, 0, &que);
    										else putEvt(rfEvt, 0, &que);
    				}
    				if (enc_clr) {
    					enc_clr = false;
    					clrLine(last_line, tFont->height, BLACK);
    				}
    				sprintf(tps, "Key:%lu Val:%ld", cnt_key, enc_val);
    				mkLineCenter(tps, tFont->width);
    				ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    			break;
#endif
    			case pushEvt:
#ifdef SET_EEPROM_DATA
    				if (edataPush()) prnEdata();
    				            else Report(1, "Error put EDATA area to EEPROM\n");
#endif
    			break;
    			case kbdEvt:
#ifdef SET_MPR121
    				if (kbdEnable) {
    					kbdCode = kbd_get_touch();
    					if (kbdCode >= 0x23) {
    						kbdPress = kbdCode;
    						switch (kbdCode) {
    							case idxStar://0x2a // '*'
    								switch (item) {
    									case menuNone:
    										to_mode++;
											if (to_mode >= MAX_MODE) to_mode = 0;
    										switch (to_mode) {
    											case FM_MODE:
    												putEvt(rfEvt, 0, &que);
    											break;
    											case SD_MODE:
    												putEvt(mp3Evt, 0, &que);
    											break;
    											case AM_MODE:
    												putEvt(amEvt, 0, &que);
    											break;
    										}
    									break;
    									case menuFreq:
    										if (dev_mode != SD_MODE) {
    											set_enter = false;
    											uk_freq = strchr(str_freq, ':');
    											if (uk_freq) {
    												uk_freq++;
    												if (strlen(uk_freq) > 1) {
    													tmp_freq = atol(uk_freq);
    													if ((tmp_freq <= max_freq) && (tmp_freq >= min_freq)) {
    														uint8_t ok = 0;
    														if (dev_mode == FM_MODE) {
    															if (BK1088_SetFrequencyFM(tmp_freq, false)) {
    																Report(1, "Set freq:%u.%u\n", tmp_freq / CONST_DELIT, MK_DROB(tmp_freq));
    																ok |= 1;
    															}
    														} else if (dev_mode == AM_MODE) {
    															if (BK1088_SetFrequencyAM(tmp_freq, false)) {
    																Report(1, "Set freq:%u\n", tmp_freq);
    																ok |= 1;
    															}
    														}
    														if (ok) {
    															putEvt(rfrEvt, 0, &que);
    															putEvt(mdoneEvt, 0, &que);
    														}
    													}
    												} else {
    													putEvt(mdoneEvt, 0, &que);
    												}
    											}
    										}
    									break;
    									case menuStep:
    										if (dev_mode == FM_MODE) {

    										}
    									break;
    									case menuExit:
    										if (dev_mode == FM_MODE) {
    											putEvt(mdoneEvt, 0, &que);
    										}
    									break;
    								}
    							break;
    							case idxResh://0x23:// '#' -> stop/play
    								if (dev_mode == SD_MODE) {
    									if (!tmr_ctrl) tmr_ctrl = startPlayStop(START_STOP_PULSE);
    									if (keyPlayStop) keyPlayStop = false; else keyPlayStop = true;
    									if (keyPlayStop) {
    										strcpy(tps, "Play...");
    									} else {
    										strcpy(tps, "Pause...");
    									}
    									mkLineCenter(tps, fFont->width);
    									ST7789_WriteString(0, getY(4, fFont->height), tps, *tFont, BLUE, WHITE);
    								} else {//if (dev_mode == FM_MODE) {
    									switch (item) {
    										case menuNone:
    											clrLine(last_line, tFont->height, CYAN);
    											item = menuFreq;
    											set_enter = false;
    											putEvt(menuEvt, 0, &que);
    										break;
    										case menuStep:

    										break;
    										case menuFreq:
    											set_enter = true;
    											clrLine(last_line, tFont->height, CYAN);
    											menuX = sprintf(str_freq, "%s:", all_item[item]);
    											ST7789_WriteString(0, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    										break;
    									}
    								}
    							break;
    							case idx0://0x30:
    								if (!porog_time) porog_time = get_tmr(0);
    								if (dev_mode != SD_MODE) {
    									if (set_enter) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									} else {//mute
    										if (on_mute) on_mute = false; else on_mute = true;
    										putEvt(muteEvt, 0, &que);
    									}
    								} else {
    									if (on_mute) on_mute = false; else on_mute = true;
    									putEvt(muteEvt, 0, &que);
    								}
    							break;
    							case idx1://0x31:// '1' -> in radio mode : prev item | bfo down
    								if (dev_mode != SD_MODE) {
    									if (set_enter) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									} else {
    										if (item != menuNone) {
    											if (item) item--; else item = max_item - 1;//menuExit;
    											putEvt(menuEvt, 0, &que);
    										} else {
#ifdef SET_BFO
    											if (bfo_active) {
    												BFO_StepDown();
    											}
#endif
    										}
    									}
    								}
    							break;
    							case idx2://0x32:// '2' //bfo_up
    								if (dev_mode != SD_MODE) {
    									if (set_enter) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									} else {
#ifdef SET_BFO
    											if (bfo_active) BFO_StepUp();
#endif
    									}
    								}
    							break;
    							case idx3:////0x33:// '3' -> in radio mode : next item
    								if (set_enter) {
    									switch (item) {
    										case menuFreq:
    											menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    											ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    									}
    								} else {
    									if (dev_mode != SD_MODE) {
    										if (item == menuNone) {
    											item++;
    											if (item >= max_item) item = 0;//menuFreq;
    											putEvt(menuEvt, 0, &que);
    										}
    									}
    								}
    							break;
    							case idx4://0x34:// '4' -> prev track
    								if (item == menuNone) {
    									putEvt(prevEvt, 0, &que);
    								} else {
    									if (dev_mode != SD_MODE) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									}
    								}
    							break;
    							case idx5://0x35:
    								if (dev_mode != SD_MODE) {
    									switch (item) {
    										case menuFreq:
    											menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    											ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    										break;
    									}
    								}
    							break;
    							case idx6://0x36:
    								if (item == menuNone) {
    									putEvt(nextEvt, 0, &que);
    								} else {
    									if (dev_mode != SD_MODE) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									}
    								}
    							break;
    							case idx7://0x37:
    								if (item == menuNone) {
    									if (!porog_time) porog_time = get_tmr(0);
    									if (volume) {
    										volume--;
    										if (dev_mode != SD_MODE) putEvt(volEvt, 0, &que);
    									}
    								} else {
    									if (dev_mode != SD_MODE) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									}
    								}
    							break;
    							case idx8://0x38:
    								//if (item != menuNone) {
    									if (dev_mode != SD_MODE) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									}
    								//}
    							break;
    							case idx9://0x39:
    								if (item == menuNone) {
    									if (!porog_time) porog_time = get_tmr(0);
    									if (volume < 31) {
    										volume++;
    										if (dev_mode != SD_MODE) putEvt(volEvt, 0, &que);
    									}
    								} else {
    									if (dev_mode != SD_MODE) {
    										switch (item) {
    											case menuFreq:
    												menuX = sprintf(str_freq+strlen(str_freq), "%c", (char)kbdCode);
    												ST7789_WriteString(menuX, getY(last_line, tFont->height), str_freq, *tFont, BLACK, CYAN);
    											break;
    										}
    									}
    								}
    							break;
    						}
    						//
    						kbdCnt++;
    						sprintf(tps, "%c:%s", (char)kbdCode, keyName(kbdCode));
    						Report(1, "Count=%lu %s\n", kbdCnt, tps);
    						if ((item == menuNone)) {
    							if (enc_clr) {
    								enc_clr = false;
    								clrLine(last_line, tFont->height, BLACK);
    							}
#ifdef SET_BFO
    							if (bfo_active) {
    								if ((kbdCode == idx1) || (kbdCode == idx2)) {
    									uint32_t bfo_freq = SYSTEM_FREQ_HZ / (bfo_top + 1);
    									sprintf(tps, "BFO:%lu Hz\n", bfo_freq);
    								}
    							}
#endif
    							mkLineCenter(tps, tFont->width);
    							ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    						}
    					} else {//отпускание кнопки на клавиатуре
    						//
    						if (porog_time) {
    							uint32_t dur = get_tmr(0) - porog_time;
    							if (dur >= POROG_MAX) {
    								switch (kbdPress) {
    								    case idx0:
    								    	rstFlag = true;
    								    	putEvt(rstEvt, 0, &que);
    								    break;
    								    case idx7:
    								    	if (dev_mode == SD_MODE) {
    								    		if (!tmr_ctrl) tmr_ctrl = PlayPrev(VOLUME_PULSE);
    								    	}
    								    break;
    								    case idx9:
    								    	if (dev_mode == SD_MODE) {
    								    		if (!tmr_ctrl) tmr_ctrl = PlayNext(VOLUME_PULSE);
    								    	}
    								    break;
    								}
    							} else {
    								if (dev_mode == SD_MODE) {
    									switch (kbdPress) {
											case idx7:
											case idx9:
												putEvt(volEvt, 0, &que);
											break;
    									}
    								}
								}
    							porog_time = 0;
    						}
    						//
    					}
    				}
#endif
    			break;
    			case mdoneEvt:
    				item = menuNone;
    				clrLine(last_line, tFont->height, BLACK);
    				int dl = sprintf(str_menu, "MIK32 + BK1088");
    				uint16_t x = (ST7789_WIDTH - (dl * tFont->width)) >> 1;
    				ST7789_WriteString(x, getY(last_line, tFont->height), str_menu, *tFont, CYAN, BLACK);
    				str_freq[0] = '\0';
    				tmp_freq = 0;
    				enc_clr = true;
    			break;
    			case menuEvt:
    				strcpy(str_menu, all_item[item]);
    				mkLineCenter(str_menu, tFont->width);
    				ST7789_WriteString(0, getY(last_line, tFont->height), str_menu, *tFont, BLACK, CYAN);
    			break;
    			case rssiEvt:
    				if (dev_mode != SD_MODE) {
    					rssi = getRssi();
    					if (rssi != last_rssi) putEvt(rfrEvt, 1, &que);
    				}
    			break;
        	}//switch(evt)
    		//
    	}
    	//
    	if (tmr_ctrl) {
    		if (check_tmr(tmr_ctrl)) {
    			tmr_ctrl = 0;
    			stopPulse(who);
    		}
    	}
    	//--------------------------------------------------------------
    	/**/
    	//
    	//HAL_DelayMs(1);
    	//
#ifdef SET_ENCODER_HARD
    	//
    	enc_cur = HAL_Timer16_GetCounterValue(&htimer16_1);
    	if (enc_cur != enc_last) {
    			//Report(1, "CNT: %u | Turns: %ld | Dir: %d\n", enc_cur, encoder_turns, encoder_dir);
    			enc_last = enc_cur;
    			if (enc_clr) {
    				enc_clr = false;
    				clrLine(last_line, tFont->height, BLACK);
    			}
    			sprintf(tps, "Enc:%u Dir:%d", enc_cur, encoder_dir);
    			mkLineCenter(tps, tFont->width);
    			ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, GREEN, BLACK);
    	}
    	//
#endif
    	//--------------------------------------------------------------
    	if (devError) {
    		Report(1, "!!! devError=0x%X !!!\n", devError);
    		sprintf(tps, "Error: 0x%X", devError);
    		mkLineCenter(tps, tFont->width);
    		ST7789_WriteString(0, getY(last_line, tFont->height), tps, *tFont, RED, BLACK);
    		//
#ifdef SET_MPR121
    		if (devError & devKBD) {
    			kbdInitOk = kbdInit();
    			if (kbdInitOk) {
    				uint8_t dat[2] = {0};
    				kbdReadRegs(TS1, dat, 2);
    			}
    		}
#endif
    		//
    	    devError = 0;
    	}
    	//--------------------------------------------------------------
    }
}
//------------------------------------------------------------------------------
void trap_handler()
{
	uint32_t mcause = read_csr(mcause);
	// Обработка прерывания системного таймера SCR1_TIMER (код 7, старший бит 1 -> 0x80000007)
	if (mcause == (0x80000000UL | 7)) {
		varta++;
		if (!(varta % 999)) {
			seconda++;
			//HAL_GPIO_TogglePin(GPIO_2, GPIO_PIN_7);
#ifdef SET_QUE_SEC
			putEvt(secEvt, 0, &que);
#endif
	    }

		// Сдвигаем порог сравнения ровно на 1 мс вперед (без накопления ошибки!)
		uint64_t next_cmp = (((uint64_t)SCR1_TIMER->MTIMECMPH << 32) | SCR1_TIMER->MTIMECMP) + TIMER_TICK_1MS;
		SCR1_SetCompare64(next_cmp);
	}

	if (mcause == (0x80000000UL | 11)) {// Обработка всех остальных внешних прерываний от контроллера EPIC (код 11 -> 0x8000000B)

#ifdef SET_TIMER32
		if (EPIC_CHECK_TIMER32_1()) {
			if (TIMER32_1->INT_FLAGS & TIMER32_INT_OVERFLOW_M) {
				varta++;
				if (!(varta % 999)) {
					seconda++;
					putEvt(secEvt, 0, &que);
				}
				TIMER32_1->INT_CLEAR = TIMER32_INT_OVERFLOW_M;
			}
			HAL_EPIC_Clear(HAL_EPIC_TIMER32_1_MASK);
		}
#endif
#ifdef SET_ENCODER_HARD
		if (EPIC_CHECK_TIMER16_1()) {
			if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_UP)) {
				encoder_dir = 1;
				__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_UP);
			}

			// Счёт вниз (вращение против часовой стрелки)
			if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_DOWN)) {
				encoder_dir = -1;
				__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_DOWN);
			}

			// Достижение верхней/нижней границы (переполнение ARR)
			if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_ARRM)) {
				encoder_turns += encoder_dir;
				__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_ARRM);
			}

			// Сбрасываем запрос в контроллере прерываний EPIC
			HAL_EPIC_Clear(HAL_EPIC_TIMER16_1_MASK);
		}
#endif
		//--------------------------------------------------------------------------
		if (EPIC_CHECK_GPIO_IRQ()) {
			uint32_t lines = GPIO_IRQ->INTERRUPT;
#ifdef SET_DCF77
			// Проверяем срабатывание линии 0 (на неё заведён PORT 0.8)
			if (HAL_GPIO_LineInterruptState(GPIO_LINE_0)) {
				uint32_t now = get_varta();
				GPIO_PinState level = HAL_GPIO_ReadPin(DCF77_PORT, DCF77_PIN);
				if (level == GPIO_PIN_LOW) {
					// Начало провала в 0 (полезный импульс - задний фронт)
					// Если это не микро-дребезг после недавнего фронта
					if (((now - last_edge_ms) > 15) || !valid_low_start) valid_low_start = now;
				} else {
					// Возврат в 1 (передний фронт)
					uint32_t low_width = now - valid_low_start;
					// Если провал длился меньше 15 мс — это дребезг, игнорируем его
					if (low_width >= 15) {
						if ((low_width >= 60) && (low_width <= 270)) {
							if (last_pulse_start) {
								uint32_t gap = valid_low_start - last_pulse_start;
								// Пауза ~1800-2200 мс = маркер новой минуты
								if (gap >= 1750 && gap <= 2250) {
									if (bit_index == 59) frame_ready = true;
									bit_index = 0;
								} else if (gap > 2250) bit_index = 0;
							}
							if (bit_index < 59) {
								dcf_bits[bit_index++] = (low_width >= 145) ? 1 : 0;
								last_width_ms = low_width;
								new_bit_ready = true;
							}
							last_pulse_start = valid_low_start;
						}
						valid_low_start = 0;
					}
				}
				last_edge_ms = now;
			}
#endif
#ifdef SET_MPR121
			if (HAL_GPIO_LineInterruptState(GPIO_LINE_3)) {//D9* - PORT0.3
				if (kbdEnable) putEvt(kbdEvt, 0, &que);
			}
#endif
#ifdef SET_IRQ_RDS
			if (HAL_GPIO_LineInterruptState(GPIO_LINE_2)) {// - PORT0.10
				if (rds_enable && (dev_mode == FM_MODE)) putEvt(rdsEvt, 0, &que);
			}
#endif
#ifdef SET_ENCODER
			if (HAL_GPIO_LineInterruptState(GPIO_LINE_4)) {// Спад на D3 (CLK)
				uint32_t level = HAL_GPIO_ReadPin(ENC_PORT, ENC_CLK_PIN);//PORT0.0
				if (level == GPIO_PIN_HIGH) {
					enc_acc++;
					if (enc_acc >= ENC_PULSES_PER_STEP) {
						enc_acc = 0;
						putEvt(encEvt, level, &que); // 2 импульса вправо -> одно событие
					}
				} else {
					enc_acc--;
					if (enc_acc <= -ENC_PULSES_PER_STEP) {
						enc_acc = 0;
						putEvt(encEvt, level, &que);  // 2 импульса влево -> одно событие
					}
				}
			}
#endif
#if defined(SET_ENCODER) || defined(SET_ENCODER_HARD)
			if (HAL_GPIO_LineInterruptState(GPIO_LINE_0)) {// - PORT1.0
				GPIO_PinState level = HAL_GPIO_ReadPin(BUTTON_KEY_PORT, BUTTON_KEY_PIN);
				if (level == GPIO_PIN_LOW) {
					btn_press_time = get_tmr(0);
					btn_is_pressed = 1;
				} else if (btn_is_pressed) {
					enc_acc = 0;
					btn_is_pressed = 0;
					putEvt(keyEvt, get_tmr(0) - btn_press_time, &que); // Длинное удержание (в логе: 5347 мс)
				}
			}
#endif

			GPIO_IRQ->CLEAR = lines;//HAL_GPIO_ClearInterrupts();
			HAL_EPIC_Clear(HAL_EPIC_GPIO_IRQ_MASK);
		}
	//--------------------------------------------------------------------------
		if (EPIC_CHECK_UART_0()) {
			if (HAL_USART_RXNE_ReadFlag(logPort)) {
				char ch = HAL_USART_ReadByte(logPort);
				switch (ch) {
        			case 127: //backspace
        				if (rx_pointer) rx_pointer--;
        				rx_buf[rx_pointer] = '\0';
        			break;
        			case 10: //'\n'
        				if (strlen(rx_buf) > 2) {
        					rx_buf[rx_pointer] = '\0';
        					strcpy(buf, rx_buf);
        					rx_pointer = 0;
        					putEvt(cmdEvt, 0, &que);
        				} else {
        					rx_pointer = 0;
        					memset(rx_buf, 0, sizeof(rx_buf));
        				}
        			break;
        			default: {
        				rx_buf[rx_pointer++] = ch;
        				if (rx_pointer >= BUFFER_LENGTH) rx_pointer = 0;
        			}
				}
				if ((rx_pointer == 1) && (rx_buf[rx_pointer - 1] == '\n')) {
					rx_pointer = 0;
					memset(rx_buf, 0, sizeof(rx_buf));
				}
				HAL_USART_RXNE_ClearFlag(logPort);
			}
			HAL_EPIC_Clear(HAL_EPIC_UART_0_MASK);
		}
#ifdef SET_AIR
		if (EPIC_CHECK_UART_1()) {
			if (HAL_USART_RXNE_ReadFlag(airPort)) {
				char cha = HAL_USART_ReadByte(airPort);
				switch (cha) {
					case 127: //backspace
						if (rx_uk) rx_uk--;
						rx_air[rx_uk] = '\0';
					break;
					case 10: //'\n'
						rx_air[rx_uk++] = cha;
						if (strlen(rx_air) > 2) {
							if (strstr(rx_air, "OK\r\n")) air_done = true;
							else
							if (strstr(rx_air, "ERR:")) air_done = true;
							if (air_done) {
								rx_air[rx_uk] = '\0';
								strcpy(buf_air, rx_air);
								memset(rx_air, 0, sizeof(rx_air));
								rx_uk = 0;
								air_done = false;
								putEvt(airEvt, 0, &que);
							} else {
								if (rx_uk >= BUFFER_LENGTH) rx_uk = 0;
							}
						} else {
							if (rx_uk >= BUFFER_LENGTH) rx_uk = 0;
						}
					break;
					default: {
						rx_air[rx_uk++] = cha;
						if (rx_uk >= BUFFER_LENGTH) rx_uk = 0;
					}
				}
				HAL_USART_RXNE_ClearFlag(airPort);
			}
			HAL_EPIC_Clear(HAL_EPIC_UART_1_MASK);//0xFFFFFFFF);
		}
#endif

	}
}
//------------------------------------------------------------------------------


