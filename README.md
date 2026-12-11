# Amur radio project

RISC-V K1948BK018 Amur(ELBEAR ACE-NANO board) + ST7789(spi) + BK1088(i2c) + GPD2846A(GPIO) + MPR121(i2c)



# Средства разработки:

```
- Eclipse IDE for Embedded C/C++ - IDE software development environment (https://www.eclipse.org/)
- Toolchain xpack-riscv-none-elf-gcc-15.2.0-1 (https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/)
- Util xpack-openocd-0.12.0-7 (https://github.com/xpack-dev-tools/openocd-xpack/releases/)
- mik32-uploader pack - python scripts for upload firmware file (bin or hex) to flash or eeprom momory on board
- ELJTAG - загрузчик/отладчик для плат микроконтроллеров с MIK32 Amur от компании ELRON.TECH
```


## Состав рабочего оборудования:

```
- ELBEAR ACE-NANO - отладочная плата с микроконтроллером RISC-V K1948BK018 Amur
- IPS Display ST7789 - Модуль дисплея 248x240 (spi)
- BK1088 - радио чип, диапазоны частот FM/SM/AW/LW
- GPD2846A - модуль декодера MP3 файлов на носителях microSD и usbFlash (GPIO)
- MPR121 - модуль клавиатуры (i2c)
- XY-5P5W - усилител мощность 3 Вт + динамик 8Ом
- КТ3102 - 3 биполярных транзистора, формирующих 3 инвертора (c открытым коллектором) для управления модулем GPD2846A
- M-TRON 9614 - генератор частоты 32,768 КГц (для тактирования BK1088)
```


# Функционал:

* ПО построено по модели BARE METAL (без использования ОС).
  События (команды с модуля usart клавиатуры) обслуживаются в основном цикле программы.
* Устройство инициализирует некоторые интерфейсы микроконтроллера :
  - SCR1TIMER - системный таймер.
  - GPIO : подключен сетодиод PORT2.7 - секундный тик; PORT0.10 - входной пин в режиме прерывания от BK1088;
программый порт I2C реализован для управления BK1088 на PORT0.1 - SCL, PORT0.2 - SDA;
PORT0.3 - входной пин в режиме прерывания от MPR121; PORT1.5, PORT1.7, PORT0.9 - управление модулем GPD2846A;
PORT0.4 - сигнал RESET на IPS ST7789, PORT0.7 - DC сигнал на IPS ST7789.
  - USART0 : параметры порта 115200 8N1 - порт для логов и передачи команд утсройству, если подключен комп (usb на плате).
  - I2C1 : обслуживает модуль клавиатуры MPR121.
  - SPI1 : обслуживает дисплей IPS ST7789.
  - RTC : часы реального времени.
  - TSENS - температурный датчик на чипе микроконтроллера.
* Прием команд по последовательному порту (USART0) выполняется в обработчике прерывания.
* Через USART0 можно отправлять команды на устройство, например :


```
epoch=1796219083
02.12.26 15:44:43 | epoch=1796219083 - 02.12.26 15:44:43
02.12.26 15:44:43 | EEPROM: page 63 not empty, epoch=1796219083, freq=903 dev_mode=2 volume=26 space=2 band=0
```


```
epoch?
02.12.26 15:45:23 | epoch? - 02.12.26 15:45:23
```


```
cpu?
02.12.26 15:45:58 | cpu? - 29.35 Deg.C
```



```
restart
02.12.26 15:46:35 | restart...

30.11.26 18:43:26 | Start:
        LED on PIN2.7
        used RTC
        used TSENS
        used USART0 with DMA_CH0
        with queue event (deep 16)
        IPS display ST7789 present on SPI port
        Radio chip BK1088 present on software I2C port
        Use EEPROM page #63 (12 bytes) for starting data
02.12.26 15:44:43 | EEPROM: page 63 not empty, epoch=1796219083, freq=903 dev_mode=2 volume=26 space=2 band=0
02.12.26 15:44:43 | HAL_WDT_Init OK -> 'restart' function support
02.12.26 15:44:43 | I2C1 port for KBD init OK
02.12.26 15:44:43 | KBD MPR121 init OK (addr=0x5A)
02.12.26 15:44:43 | Init SPI port for ST7789 OK
02.12.26 15:44:44 | Soft I2C for BK1088 init OK
02.12.26 15:44:44 | Radio chip ID : 0x1080
02.12.26 15:44:45 | Switch to MP3 mode OK
```


После старта рабочей программы в порт USART0 выдается такое сообщение :


```
30.11.26 18:43:26 | Start:
        LED on PIN2.7
        used RTC
        used TSENS
        used USART0 with DMA_CH0
        with queue event (deep 16)
        IPS display ST7789 present on SPI port
        Radio chip BK1088 present on software I2C port
        Use EEPROM page #63 (12 bytes) for starting data
02.12.26 15:44:43 | EEPROM: page 63 not empty, epoch=1796219083, freq=903 dev_mode=2 volume=26 space=2 band=0
02.12.26 15:44:43 | HAL_WDT_Init OK -> 'restart' function support
02.12.26 15:44:43 | I2C1 port for KBD init OK
02.12.26 15:44:43 | KBD MPR121 init OK (addr=0x5A)
02.12.26 15:44:43 | Init SPI port for ST7789 OK
02.12.26 15:44:44 | Soft I2C for BK1088 init OK
02.12.26 15:44:44 | Radio chip ID : 0x1080
02.12.26 15:44:45 | Switch to MP3 mode OK

```


```
get
02.12.26 15:47:43 | [207796] Current MODE:'SD_MODE'
```

или в режиме radio

```
get
02.12.26 15:49:00 | [292617] Current BAND[0]:'64-108MHz', FREQ:90.3, RSSI:88dBuV, VOLUME:26, SPACE[2]:'100KHz'

```



На IPS дисплее отображается информация о текущем режиме работы.



P.S.

1.В проект добавлен архив eeprom-boot.tar.xz - это загрузчик для записи в EEPROM,
он обеспечивает инициализацию модуля SPI на котором "висит" flash емкостью 8МБ.

2.Сам же проект "зашивается" именно во внешную память размером в 8МБ.

3.Пока в проекте реализован режим radio только в части FM диапвзона частот (64.0-108.0 МГц)

4.Пока в проекте реализован режим mp3 только с управление play/stop функции


* Функционал проекта в процессе пополнения.

