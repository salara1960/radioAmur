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
- BK1088 - радио чип, диапазоны частот FM/AM:SW,LW,MW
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
* Сектор 63 в EEPROM используется для сохранения параметров режима радио + текущее время.
* Прием команд по последовательному порту (USART0) выполняется в обработчике прерывания.
* Через USART0 можно отправлять команды на устройство, например :


Крманда сохранения параметров в EEPROM :

```
push
19.12.26 14:08:29 | EEPROM: page 63 not empty, epoch=1797682109, freq=9030 dev_mode=0 volume=25 space=0 band=0
```


Команда восстановления текущих параметров из EEPROM :


```
pop
19.12.26 14:08:29 | EEPROM: page 63 not empty, epoch=1797682109, freq=9030 dev_mode=0 volume=25 space=0 band=0
```


```
eeprom?
19.12.26 14:05:44 | EEPROM: page 63 not empty, epoch=1797681896, freq=9030 dev_mode=0 volume=25 space=0 band=0
```


```
epoch?
19.12.26 14:03:20 | epoch? - 19.12.26 14:03:20
epoch=1797681896
19.12.26 14:04:56 | epoch=1797681896 - 19.12.26 14:04:56
19.12.26 14:04:56 | EEPROM: page 63 not empty, epoch=1797681896, freq=9030 dev_mode=0 volume=25 space=0 band=0
```


```
epoch?
19.12.26 14:03:20 | epoch? - 19.12.26 14:03:20
```


```
cpu?
19.12.26 14:03:00 | cpu? - 30.35 Deg.C
```



```
restart
19.12.26 13:58:28 | restart...

19.12.26 11:00:02 | Start:
        LED on PIN2.7
        used RTC
        used TSENS
        used USART0 with DMA_CH0
        with queue event (deep 16)
        IPS display ST7789 present on SPI port
        Use EEPROM page #63 (12 bytes) for starting data
19.12.26 13:58:24 | EEPROM: page 63 not empty, epoch=1797681504, freq=9030 dev_mode=0 volume=28 space=0 band=0
19.12.26 13:58:24 | HAL_WDT_Init OK -> 'restart' function support
19.12.26 13:58:24 | I2C1 port for KBD init OK
19.12.26 13:58:24 | KBD MPR121 init OK (addr=0x5A)
19.12.26 13:58:24 | Init SPI port for ST7789 OK
19.12.26 13:58:26 | Soft I2C for BK1088 init OK
19.12.26 13:58:26 | Radio chip ID : 0x1080
19.12.26 13:58:27 | Switch to RADIO mode OK 'stop'
19.12.26 13:58:27 | [FM] min=6400 max=10800 freq=9030 step=10 channel=2630
19.12.26 13:58:27 | RDS_PACK[1]: 0x7706 0x0389 0xE0CD 0x414C
19.12.26 13:58:30 | [FM] Current BAND[0]:'64-108M', FREQ:90.3 MHz, RSSI:61dBuV, VOLUME:28, SPACE[0]:'10KHz'
```


После старта рабочей программы в порт USART0 выдается такое сообщение :


```

19.12.26 11:00:02 | Start:
        LED on PIN2.7
        used RTC
        used TSENS
        used USART0 with DMA_CH0
        with queue event (deep 16)
        IPS display ST7789 present on SPI port
        Use EEPROM page #63 (12 bytes) for starting data
19.12.26 13:58:24 | EEPROM: page 63 not empty, epoch=1797681504, freq=9030 dev_mode=0 volume=28 space=0 band=0
19.12.26 13:58:24 | HAL_WDT_Init OK -> 'restart' function support
19.12.26 13:58:24 | I2C1 port for KBD init OK
19.12.26 13:58:24 | KBD MPR121 init OK (addr=0x5A)
19.12.26 13:58:24 | Init SPI port for ST7789 OK
19.12.26 13:58:26 | Soft I2C for BK1088 init OK
19.12.26 13:58:26 | Radio chip ID : 0x1080
19.12.26 13:58:27 | Switch to RADIO mode OK 'stop'
19.12.26 13:58:27 | [FM] min=6400 max=10800 freq=9030 step=10 channel=2630
19.12.26 13:58:27 | RDS_PACK[1]: 0x7706 0x0389 0xE0CD 0x414C
19.12.26 13:58:30 | [FM] Current BAND[0]:'64-108M', FREQ:90.3 MHz, RSSI:61dBuV, VOLUME:28, SPACE[0]:'10KHz'
```


```
get
19.12.26 14:00:25 | [MP3] Current MODE:'SD_MODE'
```

или в режиме radio FM

```
get
19.12.26 14:01:19 | [FM] Current BAND[0]:'64-108M', FREQ:90.3 MHz, RSSI:62dBuV, VOLUME:25, SPACE[0]:'10KHz'
```


или в режиме radio AM

```
get
19.12.26 14:02:21 | [AM] Current BAND[3]:'522-1720K', FREQ:730 KHz, RSSI:23dBuV, VOLUME:25, SPACE[0]:'1KHz'
```


```
time?
26.12.26 14:43:15 | time? - epoch:1798288995 'Sat Dec 26 12:43:15 2026' ; sec:135 ; msec:135632
```


На IPS дисплее отображается информация о текущем режиме работы.


P.S.

1.В проект добавлен архив eeprom-boot.tar.xz - это загрузчик для записи в EEPROM,
он обеспечивает инициализацию модуля SPI на котором "висит" flash емкостью 8МБ.

2.Сам же проект "зашивается" именно во внешную память размером в 8МБ.

3.В проекте реализован режим radio FM диапвзона частот (64.0-108.0 МГц)

4.В проекте реализован режим radio AM диапвзона частот LW,MW,SW (пока только в первом приближении).

5.В проекте реализован режим mp3 с полной реализацией функций управления с клавиатуры.


* Функционал проекта в процессе пополнения.

