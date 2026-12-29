/*
 * bk1088.h
 *
 *  Created on: Oct 29, 2026
 *      Author: alarm
 */

#ifndef BK1088_H_
#define BK1088_H_

#include "func.h"

/*
#define FM_MODE 0
#define SD_MODE 1
#define AM_MODE 2
#define MAX_MODE 3
*/

#define LINE_IN1 0
#define LINE_IN2 1

#define SCL_PIN   GPIO_PIN_1//GPIO_PIN_1 - D5 -> PORT0.1  //D3 - PORT0.0
#define SDA_PIN   GPIO_PIN_2//GPIO_PIN_2 - D6 -> PORT0.2  //D4 - PORT0.8
#define BK1088_I2C_ADDR 0x80

#define DEVICE_ID_REG       0
#define CHIP_ID_REG         1
#define POWER_CONF_REG      2
#define CHANNEL_REG         3
#define SYS_CONF1_REG       4
#define SYS_CONF2_REG       5
#define SYS_CONF3_REG       6
#define TEST1_REG           7
#define TEST2_REG           8
#define STATUS1_REG         9
#define STATUS2_REG      0x0A
#define READ_CHANNEL_REG 0x0B
#define RDS1_REG         0x0C
#define RDS2_REG         0x0D
#define RDS3_REG         0x0E
#define RDS4_REG         0x0F
#define BOOT_CONF1_REG   0x10
#define BOOT_CONF2_REG   0x11
#define BOOT_CONF3_REG   0x12
#define BOOT_CONF4_REG   0x13
#define BOOT_CONF5_REG   0x14
#define BOOT_CONF6_REG   0x15
#define BOOT_CONF7_REG   0x16
#define BOOT_CONF8_REG   0x17
#define BOOT_CONF9_REG   0x18
#define BOOT_CONF10_REG  0x19
#define BOOT_CONF11_REG  0x1A
#define ANALOG_CONF1     0x1B
#define ANALOG_CONF2_0   0x1C
#define ANALOG_CONF2_1   0x1D
#define MAX_REGS         ANALOG_CONF2_1 + 1

#define MAX_VOLUME       0x1F

#define STC_MASK       0x4000
#define RSSI_MASK      0x007F

#define DEF_FM_FREQ       903
#define DEF_AM_FREQ       730


//------------------------------------------------------------------------------
// Чтобы выдать 0: пишем "1" в регистр DIRECTION_OUT. Пин мгновенно прижимается к земле.
#define SCL_LOW()  do { GPIO_0->DIRECTION_OUT = SCL_PIN; } while(0)
#define SDA_LOW()  do { GPIO_0->DIRECTION_OUT = SDA_PIN; } while(0)

// Чтобы выдать 1 (отпустить): пишем "1" в регистр DIRECTION_IN. Пин уходит в Hi-Z на вход.
#define SCL_HIGH() do { GPIO_0->DIRECTION_IN = SCL_PIN;  } while(0)
#define SDA_HIGH() do { GPIO_0->DIRECTION_IN = SDA_PIN;  } while(0)

// Чтение состояния линии данных SDA
#define SDA_READ() ((GPIO_0->STATE & SDA_PIN) ? 1 : 0)
//------------------------------------------------------------------------------
/*
typedef union
{
    struct
    {
        uint8_t lowByte;
        uint8_t highByte;
    } bit;
    uint16_t deviceId;
} bk_reg0;
typedef union
{
    struct
    {
        uint8_t lowByte;
        uint8_t highByte;
    } bit;
    uint16_t chipId;
} bk_reg1;
typedef union
{
    struct
    {
        uint8_t ENABLE : 1;  //!< Powerup Enable;
        uint8_t SNR_REF : 5; //!< Output SNR adjustment. Read SNR = SNR (calculated)
        uint8_t DISABLE : 1; //!< Powerup Disable;
        uint8_t SKAFCRL : 1; //!< Seek with AFC Rail; 0 = During seeking, the channel is valid no matter whether AFCRL is high or low; 1 = During seeking, the channel is invalid if AFCRL is high.
        uint8_t SEEK : 1;    //!< 0 = Disable (default); 1 = Enable;
        uint8_t SEEKUP : 1;  //!< Seek Direction; 0 = Seek down (default); 1 = Seek up.
        uint8_t SKMODE : 1;  //!< Seek Mode; 0 = Wrap at the upper or lower band limit and continue seeking (default); 1 = Stop seeking at the upper or lower band limit.
        uint8_t STEREO : 1;  //!< Stereo; 0 = Normal operation; 1 = Force stereo; MONO and STEREO cannot be set to 1 simultaneously.
        uint8_t MONO : 1;    //!< Mono; 0 = Normal operation; 1 = Force mono.
        uint8_t MUTER : 1;   //!< Mute R channel; 0 = R channel normal operation; 1 = R channel mute.
        uint8_t MUTEL : 1;   //!< Mute L channel; 0 = L channel normal operation; 1 = L channel mute.
        uint8_t DSMUTE : 1;  //!< Softmute Disable; 0 = Softmute enable (default); 1 = Softmute disable.
    } bit;
    uint16_t word;
} bk_reg02;
*/
#pragma pack(push,1)
typedef union
{
	struct
	{
		uint8_t ENABLE : 1;  //!< Powerup Enable;
		uint8_t SNR_REF : 5; //!< Output SNR adjustment. Read SNR = SNR (calculated)
		uint8_t DISABLE : 1; //!< Powerup Disable;
		uint8_t SKAFCRL : 1; //!< Seek with AFC Rail; 0 = During seeking, the channel is valid no matter whether AFCRL is high or low; 1 = During seeking, the channel is invalid if AFCRL is high.
		uint8_t SEEK : 1;    //!< 0 = Disable (default); 1 = Enable;
		uint8_t SEEKUP : 1;  //!< Seek Direction; 0 = Seek down (default); 1 = Seek up.
		uint8_t SKMODE : 1;  //!< Seek Mode; 0 = Wrap at the upper or lower band limit and continue seeking (default); 1 = Stop seeking at the upper or lower band limit.
		uint8_t STEREO : 1;  //!< Stereo; 0 = Normal operation; 1 = Force stereo; MONO and STEREO cannot be set to 1 simultaneously.
		uint8_t MONO : 1;    //!< Mono; 0 = Normal operation; 1 = Force mono.
		uint8_t MUTER : 1;   //!< Mute R channel; 0 = R channel normal operation; 1 = R channel mute.
		uint8_t MUTEL : 1;   //!< Mute L channel; 0 = L channel normal operation; 1 = L channel mute.
		uint8_t DSMUTE : 1;  //!< Softmute Disable; 0 = Softmute enable (default); 1 = Softmute disable.
	} bit;
	uint16_t word;
} bk_reg2;
#pragma pack(pop)

#pragma pack(push,1)
typedef union
{
	struct
	{
		uint16_t CHAN : 15; //!< Channel Select;  The tuned Frequency = Band + CHAN * SPACE.
		uint16_t TUNE : 1;  //!< Tune. 0 = Disable (default); 1 = Enable.
	} bit;
	uint16_t word;
} bk_reg3;
#pragma pack(pop)

#pragma pack(push,1)
typedef union
{
	struct
	{
		uint16_t GPIO1 : 2;   //!< Not used / RESERVED General Purpose I/O 1; 00 = High impedance (default); 01 = CLK38MHz; 10 = Low; 11 = High.
		uint16_t GPIO2 : 2;   //!< General Purpose I/O 2. 00 = High impedance (default); 01 = STC/RDS interrupt; 10 = Low; 11 = High.
		uint16_t GPIO3 : 2;   //!< General Purpose I/O 2. 00 = High impedance (default); 01 = Mono/Stereo indicator (ST); 10 = Low; 11 = High.
		uint16_t BLNDADJ : 3;   //!< Stereo/Mono Blend Level Adjustment. Sets the RSSI range for stereo/mono blend. See table above.
		uint16_t TCPILOT : 2; //!< The Time Used to Cal The Strength of Pilot
		uint16_t DE : 1;      //!< De-emphasis; 0 = 75 μs. Used in USA (default); 1 = 50 μs. Used in Europe, Australia, Japan.
		uint16_t RDSEN : 1;   //!< RDS Enable; 0 = Disable (default); 1 = Enable.
		uint16_t AFCINV : 1;  //!< AFC Invert; 0 = Normal AFC into mixer; 1 = Reverse AFC into mixer.
		uint16_t STCIEN : 1;  //!< Seek/Tune Complete Interrupt Enable; 0 = Disable Interrupt (default); 1 = Enable Interrupt. See details above.
		uint16_t RDSIEN : 1;  //!< RDS Interrupt Enable; 0 = Disable Interrupt (default); 1 = Enable Interrupt. See details above.
	} bit;
	uint16_t word;
} bk_reg4;
#pragma pack(pop)

#pragma pack(push,1)
typedef union
{
	struct
	{
		uint16_t VOLUME : 5; //!< 0x00 is the lowest and 0x1F is highest (0dBFS). 2dB each
		uint16_t SPACE  : 2; //!< Channel Spacing; See AM and FM Channel Space table above.
		uint16_t BAND   : 2; //!< Band Select. See AM and Fm Band table above.
		uint16_t SEEKTH : 7; //!< RSSI Seek Threshold. 0x00 = min RSSI (default); 0x7F = max RSSI.
	} bit;
	uint16_t word;
} bk_reg5;
#pragma pack(pop)

#pragma pack(push,1)
typedef union
{
	struct
	{
		uint16_t SKCNT : 4;  //!< See details above.
		uint16_t SKSNR : 7;  //!< Seek SNR Threshold. Required channel SNR for a valid seek channel
		uint16_t CLKSEL : 1; //!< Clock Select. 0 = External clock input; 1= Internal oscillator input.
		uint16_t SMUTEA : 2; //!< Softmute Attenuation; See table above.
		uint16_t SMUTER : 2; //!< Softmute Attack/Recover Rate; See table above
	} bit;
	uint16_t word;
} bk_reg6;
#pragma pack(pop)

#pragma pack(push,1)
typedef union
{
	struct
	{
		uint16_t FMGAIN : 3;  // The gain of Frequency demodulated.
		uint16_t STGAIN : 5;  // Stereo L/R Gain Adjustment, sighed value
		uint16_t IMPTH : 2;   // Threshold of Impulse Detect.
		uint16_t BPDE : 1;    // De-emphasis Bypass : 0 = Normal operation, 1 = Bypass de-emphasis
		uint16_t IMPEN : 1;   // Impulse Remove Enable : 0 = Disable, 1 = Enable
		uint16_t SIQ : 1;     // IF I/Q Signal switch. 0 = Normal operation, 1 = Reversed I/Q signal
		uint16_t MODE : 1;    // Receiver Mode Select, 0 = FM receiver, 1 = AM receiver
		uint16_t SWITCH : 1;  // Бит 14 (0x4000): включает сквозной режим Line-In (1 = Line-In включен, 0 = радио).
		uint16_t LINE_IN : 1; // 0 — активны LIN1 / RIN1 (выводы 20 и 19, итоговое слово 0x4900);
							  // 1 — активны LIN2 / RIN2 (выводы 18 и 17, итоговое слово 0xC900).
	} bit;
	uint16_t word;
} bk_reg7;
#pragma pack(pop)


typedef union
{
	struct
	{
		uint16_t RSSI  : 7;   //!< RSSI (Received Signal Strength Indicator).
		uint16_t ST    : 1;   //!< Stereo Indicator; 0 = Mono; 1 = Stereo.
		uint16_t CNTIMP: 4;   //!< Impulse Number
		uint16_t AFCRL : 1;   //!< AFC Rail; 0 = AFC not railed; 1 = AFC railed.
		uint16_t SF_BL : 1;   //!< Seek Fail/Band Limit; 0 = Seek successful; 1 = Seek failure/Band limit reached.
		uint16_t STC   : 1;   //!< Seek/Tune Complete; 0 = Not complete (default); 1 = Complete.
		uint16_t RDSR  : 1;   //!< RDS Ready; 0 = No RDS group ready (default); 1 = New RDS group ready. Keep high for 40ms after new RDS is received
	} bit;
	uint16_t word;
} bk_reg10;

typedef struct
{
	uint16_t word;
} bk_reg_t;



//
#pragma pack(push,1)
typedef struct
{
	//RDSA - 0x0C
	uint16_t station_code;//код радиостанции
	//RDSB - 0x0D
	uint16_t addr:3;  // Зависит от группы
					  // В группах 0A/0B это Address [2:0] — позиция символов (0..3) для склейки имени PS в RDSD.
					  // В группах 2A это Address [3:0] (вместе с битом 4) — позиция символов (0..15) для радиотекста в RDSC/RDSD.
	uint16_t flgMS:1; // Зависит от группы
	                  // В группах 0A/0B это флаг MS (Music/Speech): 1 — музыка, 0 — речь.
	uint16_t flgTA:1; // Зависит от группы
	                  // В группах версии 0A/0B это флаг TA (Traffic Announcement) — прямо сейчас идет дорожная сводка.
	                  // В группах версии 2A это Text Toggle Bit — флаг смены радиотекста.
	uint16_t pty:5;   // Тип программы (0..31). Жанр вещания станции.
	                  // • Для «Маяка» там будет 02 (Current Affairs) или 03 (Information).
	                  // • Для DFM там обычно 04 (Sport) или 05 (Education) / 09 (Pop Music) в зависимости от настроек.
	uint16_t tp:1;    // (Traffic Program)
	uint16_t ver:1;   // 0 (Версия A) — Текст/данные будут в RDSC и RDSD
	                  // 1 (Версия B) — Регистр RDSC содержит копию PI-кода из RDSA
	                  // Данные только в RDSD.
	uint16_t type:4;  // 0—Передача имени станции (PS)
	                  // 2—Передача радиотекста (RT)
	                  // 4—Время и дата (CT)
	//RDSC - 0x0E | Содержимое полностью зависит от бита Version (бит 11 регистра RDSB).
	// Для Группы 0A (Имя станции PS): Содержит коды альтернативных частот (AF). Для базового вывода текста не нужен.
	// Для Группы 2A (Радиотекст RT): Содержит два ASCII-символа строки текста
	uint16_t left_sym:8;
	uint16_t rigth_sym:8;
	//RDSD - 0x0F
	// Для Группы 0A / 0B (Имя станции PS — например, MAYAK___ или _DFM____):
	// Содержит ровно два символа названия станции.
	// Куда их положить в итоговый массив из 8 символов, определяет поле Address [2:0] из регистра RDSB:
	//  • Если Address = 000 (0) -> биты 15:8 — 1-й символ, биты 7:0 — 2-й символ.
	//  • Если Address = 001 (1) -> биты 15:8 — 3-й символ, биты 7:0 — 4-й символ.
	//  • Если Address = 010 (2) -> биты 15:8 — 5-й символ, биты 7:0 — 6-й символ.
	//  • Если Address = 011 (3) -> биты 15:8 — 7-й символ, биты 7:0 — 8-й символ.
	//  • Для Группы 2A (Радиотекст RT — название трека):
	// Содержит еще два ASCII-символа строки (следующие за символами из RDSC).
	//  • Биты 15:8 — Символ 3 (левый)
	//	• Биты 7:0 — Символ 4 (правый)
	// Позиция этой четверки символов (из RDSC и RDSD) в итоговой строке из 64 байт определяется 4-битным смещением из регистра RDSB.
	uint8_t sym[2];
} rds_t;
#pragma pack(pop)


//
/*
#define BK_MODE_FM 0
#define BK_MODE_AM 1

#pragma pack(push,1)
typedef struct
{
  uint8_t  mode; // Bande mode.
  char    *name;
  uint32_t minimum_frequency; // Minimum frequency to the band (KHz)
  uint32_t maximum_frequency; // Maximum frequency to the band (KHz)
  uint32_t default_frequency; // default frequency (KHz)
  uint16_t step;               // step used (KHz)
  uint8_t band_space;           // AM: (0=1KHz; 1 = 5KHz; 2=9KHz; 3 = 10KHz) | FM: Not used here.
} tabBand;
#pragma pack(pop)

tabBand band[] = {
  {BK_MODE_FM, (char *) "FM", 640, 1080, 983, 10, 2},  // 100kHz - Band space
  {BK_MODE_AM, (char *) "MW1", 520, 1710, 810, 10, 3},    // 10 kHz
  {BK_MODE_AM, (char *) "MW2", 522, 1710, 810,  1, 2},    // MW/AM - Europe - 9kHz
  {BK_MODE_AM, (char *) "60m", 4700, 5600, 4885, 5, 1},   // Always 5 kHz
  {BK_MODE_AM, (char *) "49m", 5700, 6400, 6100, 5, 1},
  {BK_MODE_AM, (char *) "41m", 6800, 8200, 7205, 5, 1},
  {BK_MODE_AM, (char *) "31m", 9200, 10500, 9600, 5, 1},
  {BK_MODE_AM, (char *) "25m", 11400, 12200, 11940, 5, 1},
  {BK_MODE_AM, (char *) "22m", 13400, 14300, 13600, 5, 1},
  {BK_MODE_AM, (char *) "19m", 15000, 16100, 15300, 5, 1},
  {BK_MODE_AM, (char *) "16m", 17400, 17900, 17600, 5, 1},
  {BK_MODE_AM, (char *) "13m", 21400, 21900, 21525, 5, 1}
};
*/
//
//
//------------------------------------------------------------------------------
extern uint8_t dev_mode;
extern uint8_t to_mode;

extern uint8_t volume, last_volume;
extern uint8_t band;
extern uint8_t save_band;
extern uint8_t space;
extern uint8_t save_space;
extern uint16_t freq;
extern uint16_t amfreq;
extern uint8_t amband;
extern uint8_t amspace;
extern uint16_t save_freq;
extern uint8_t rssi, last_rssi;

extern const char *typeName[];
extern char errFunc[80];
extern uint16_t min_freq, max_freq;
extern uint8_t rds_done;
extern uint8_t rds_buf[8];
extern bool rds_on;

#ifdef SET_BFO
	//extern TIMER32_HandleTypeDef htimer32_bfo;
	//extern TIMER32_CHANNEL_HandleTypeDef htimer32_ch_bfo;
	extern uint8_t bfo_initialized;
	extern uint8_t bfo_active;
	extern uint32_t bfo_top;
	extern bool bfo_ebanle;
#endif
//------------------------------------------------------------------------------
extern void Report(const uint8_t addTime, const char *fmt, ...);

const char *spaceKHz(uint8_t space);
const char *bandName(uint8_t band, uint8_t type);
uint8_t setSpaceFormKHZ(uint8_t space_khz, bool dbg);
void Soft_I2C_Init(void);
uint8_t BK1088_PowerUp(void);
uint8_t BK1088_ReadRegister_BitBang(uint8_t reg, uint16_t *val);
uint8_t BK1088_WriteRegister_BitBang(uint8_t reg, uint16_t val);
uint8_t BK1088_Radio_Init(uint8_t band, uint8_t volume, uint8_t space);
uint8_t BK1088_SetFrequencyFM(uint16_t freq, bool dbg);
#ifdef SET_FM_SCAN
	void BK1088_ScanBand(void);
	uint32_t BK1088E_Seek_FM(uint32_t start_freq, uint32_t min_freq, uint32_t max_freq, uint32_t step, uint8_t seek_up);
#endif
uint8_t setVolume(uint8_t vol, bool dbg);
uint8_t getVolume(bool dbg);
uint8_t setStep(uint8_t vol, bool dbg);
uint8_t getStep(bool dbg);
uint8_t setBand(uint8_t vol, bool dbg);
uint8_t getBand(bool dbg);
uint8_t setBandStep(uint8_t band, uint8_t step, bool dbg);
void getAnyData(uint8_t *band, uint8_t *space, uint8_t *volume);
uint16_t getFreq(uint8_t *rssi);
uint8_t getRssi();//GPIO_PinState *stereo);
uint8_t mute(bool mt);
#ifdef SET_IRQ_RDS
	uint8_t readRDS(uint16_t *pack);
#endif
bk_reg10 *getStatusReg();
uint8_t readStatus();
void prnReg(uint8_t reg);
uint8_t setGPIO3(uint8_t val);
uint8_t rdsOnOff(bool on);
bool checkRDS();
uint8_t rdsCount();

uint8_t BK1088E_SetLineIn(uint8_t line_in);
uint8_t BK1088E_SetFMMode(void);//FM,AM

uint8_t BK1088E_SwitchToRadio(void);
uint8_t BK1088E_SetAMMode(uint8_t band, uint16_t freq_khz, uint8_t step_khz, uint8_t vol);
uint8_t BK1088_SetFrequencyAM(uint16_t freq, bool dbg);

#ifdef SET_BFO
	void MIK32_BFO_SetTop(uint32_t top);
	void MIK32_BFO_SetFreq(uint32_t freq_hz);
	void BFO_OnOff(bool todo);
	void BFO_StepUp();
	void BFO_StepDown();
#endif
//------------------------------------------------------------------------------


#endif /* BK1088_H_ */
