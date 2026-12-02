
#include "st7789.h"

#ifdef SET_ST7789

//-----------------------------------------------------------------------------------------

bool with_dma = true;
const uint32_t waits = 5000;
//uint8_t rx_buff[ST7789_WIDTH << 1] = {0};
//uint8_t *rx_tmp = &rx_buff[0];
uint8_t ips_on = 0;
//-----------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------
static void ST7789_WriteCommand(uint8_t cmd)
{
uint8_t byte;

	ST7789_DC_Clr();
	if (HAL_SPI_Exchange(spiPORT, &cmd, &byte, 1, waits) != HAL_OK) devError |= devSPI;
	HAL_DelayUs(500);
}
//-----------------------------------------------------------------------------------------
static void ST7789_WriteSmallData(uint8_t data)
{
uint8_t byte;

	ST7789_DC_Set();
	if (HAL_SPI_Exchange(spiPORT, &data, &byte, 1, waits) != HAL_OK) devError |= devSPI;
	HAL_DelayUs(500);
}
//-----------------------------------------------------------------------------------------
static void ST7789_WriteData(uint8_t *buff, size_t buff_size)
{
	ST7789_DC_Set();

	while (buff_size > 0) {
		uint16_t blk_size = buff_size > 65535 ? 65535 : buff_size;
		if (with_dma) {
			//HAL_SPI_Exchange(spiPORT, buff, rx_tmp, blk_size, waits);
			HAL_DMA_Start(&hdma_ch1, (void *)buff, (void *)&spi.Instance->TXDATA, blk_size - 1);
			while (HAL_DMA_Wait(&hdma_ch1, DMA_TIMEOUT_DEFAULT));
//			while (!HAL_DMA_GetChannelReadyStatus(&hdma_ch1));
		} else {
			//for (int i = 0; i < blk_size; i++) ST7789_WriteSmallData(*(buff + i));
			if (HAL_SPI_Exchange(spiPORT, buff, NULL, blk_size, waits) != HAL_OK) devError |= devSPI;
		}
		buff += blk_size;
		buff_size -= blk_size;
	}
}
//-----------------------------------------------------------------------------------------
static void ST7789_WriteDataLine(uint8_t *buff, size_t line_size)
{
	ST7789_DC_Set();

	if (with_dma) {
		//HAL_SPI_Exchange(spiPORT, buff, NULL, line_size, waits);
		HAL_DMA_Start(&hdma_ch1, (void *)buff, (void *)&spi.Instance->TXDATA, line_size - 1);
		while (HAL_DMA_Wait(&hdma_ch1, DMA_TIMEOUT_DEFAULT));
		////while (!HAL_DMA_GetChannelReadyStatus(&hdma_ch1));
	} else {
		if (HAL_SPI_Exchange(spiPORT, buff, NULL, line_size, waits) != HAL_OK) devError |= devSPI;
		//for (int i = 0; i < line_size; i++) ST7789_WriteSmallData(*(buff + i));
	}
}
//-----------------------------------------------------------------------------------------
void ipsOn(uint8_t act)
{
	if (act) {
		ST7789_WriteCommand(ST7789_DISPON);
		ips_on = 1;
	} else {
		ST7789_WriteCommand(ST7789_DISPOFF);
		ips_on = 0;
	}
}
//-----------------------------------------------------------------------------------------
void ST7789_SetRotation(uint8_t m)
{
	ST7789_WriteCommand(ST7789_MADCTL);	// MADCTL
	switch (m) {
	case 0:
		ST7789_WriteSmallData(ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_RGB);
		break;
	case 1:
		ST7789_WriteSmallData(ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_RGB);
		break;
	case 2:
		ST7789_WriteSmallData(ST7789_MADCTL_RGB);
		break;
	case 3:
		ST7789_WriteSmallData(ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_RGB);
		break;
	default:
		break;
	}
}
//-----------------------------------------------------------------------------------------
static void ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	uint16_t x_start = x0 + X_SHIFT, x_end = x1 + X_SHIFT;
	uint16_t y_start = y0 + Y_SHIFT, y_end = y1 + Y_SHIFT;

	/* Column Address set */
	ST7789_WriteCommand(ST7789_CASET); 
	{
		uint8_t data[] = {x_start >> 8, x_start & 0xFF, x_end >> 8, x_end & 0xFF};
		for (int i = 0; i < sizeof(data); i++) ST7789_WriteSmallData(data[i]);
	}

	/* Row Address set */
	ST7789_WriteCommand(ST7789_RASET);
	{
		uint8_t data[] = {y_start >> 8, y_start & 0xFF, y_end >> 8, y_end & 0xFF};
		for (int i = 0; i < sizeof(data); i++) ST7789_WriteSmallData(data[i]);
	}
	/* Write to RAM */
	ST7789_WriteCommand(ST7789_RAMWR);

}
//-----------------------------------------------------------------------------------------
void ST7789_Reset()
{
	HAL_DelayMs(50);
    ST7789_RST_Clr();
    HAL_DelayMs(10);
    ST7789_RST_Set();
    HAL_DelayMs(50);
}
//-----------------------------------------------------------------------------------------
void ST7789_Init(uint16_t bkColor)
{

for (int8_t i = 0; i < 2; i++) {

	ST7789_Reset();


    ST7789_WriteCommand(ST7789_COLMOD);		//	Set color mode
    ST7789_WriteSmallData(ST7789_COLOR_MODE_16bit);//
  	ST7789_WriteCommand(0xB2);				//	Porch control
	{
		uint8_t data[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
		for (int i = 0; i < sizeof(data); i++) ST7789_WriteSmallData(data[i]);
	}

	ST7789_SetRotation(ST7789_ROTATION);	//	MADCTL (Display Rotation)
	
	/* Internal LCD Voltage generator settings */
    ST7789_WriteCommand(0xB7);				//	Gate Control
    ST7789_WriteSmallData(0x35);			//	Default value
    ST7789_WriteCommand(0xBB);				//	VCOM setting
    ST7789_WriteSmallData(0x19);			//	0.725v (default 0.75v for 0x20)
    ST7789_WriteCommand(0xC0);				//	LCMCTRL	
    ST7789_WriteSmallData(0x2C);			//	Default value
    ST7789_WriteCommand(0xC2);				//	VDV and VRH command Enable
    ST7789_WriteSmallData(0x01);			//	Default value
    ST7789_WriteSmallData(0xff);            //	Default value
    ST7789_WriteCommand(0xC3);				//	VRH set
    ST7789_WriteSmallData(0x12);			//	+-4.45v (defalut +-4.1v for 0x0B)
    ST7789_WriteCommand(0xC4);				//	VDV set
    ST7789_WriteSmallData(0x20);			//	Default value
    ST7789_WriteCommand(0xC6);				//	Frame rate control in normal mode
    ST7789_WriteSmallData(0x0F);			//	Default value (60HZ)
    ST7789_WriteCommand(0xD0);				//	Power control
    ST7789_WriteSmallData(0xA4);			//	Default value
    ST7789_WriteSmallData(0xA1);			//	Default value
	/**************** Division line ****************/


	ST7789_WriteCommand(0xE0);
	{
		uint8_t data[] = {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23};
		for (int i = 0; i < sizeof(data); i++) ST7789_WriteSmallData(data[i]);
	}

    ST7789_WriteCommand(0xE1);
	{
		uint8_t data[] = {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23};
		for (int i = 0; i < sizeof(data); i++) ST7789_WriteSmallData(data[i]);
	}
  	uint8_t cmds[] = {ST7789_INVON, ST7789_SLPOUT, ST7789_NORON, ST7789_DISPOFF};
  	for (int i = 0; i < sizeof(cmds); i++) ST7789_WriteCommand(cmds[i]);

}


	ST7789_Fill_Color(bkColor);				//	Fill with Black
	//ST7789_Fill(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, bkColor);

	HAL_DelayMs(20);
}
//-----------------------------------------------------------------------------------------
void ST7789_Fill_Color(uint16_t color)
{
	ST7789_SetAddressWindow(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1);


	uint8_t data[ST7789_WIDTH << 1] = {0};
	uint16_t i = 0, j, bk = HTONS(color);
	for (j = 0; j < ST7789_WIDTH; j++) {
		*(uint16_t *)(data + i) = bk;
		i += 2;
	}
	for (j = 0; j < ST7789_HEIGHT; j++) {
		ST7789_WriteDataLine(data, sizeof(data));
		//HAL_SPI_Exchange(spiPORT, data, rx_tmp, sizeof(data), waits << 2);
		HAL_DelayMs(1);
	}

	HAL_DelayMs(20);
}
//-----------------------------------------------------------------------------------------
void ST7789_Fill(uint16_t xSta, uint16_t ySta, uint16_t xEnd, uint16_t yEnd, uint16_t color)
{
	if ((xEnd < 0) || (xEnd >= ST7789_WIDTH) ||
		 (yEnd < 0) || (yEnd >= ST7789_HEIGHT))	return;

	ST7789_SetAddressWindow(xSta, ySta, xEnd, yEnd);

	uint8_t data[] = {color >> 8, color & 0xFF};
	for (uint16_t i = ySta; i <= yEnd; i++) {
		for (uint16_t j = xSta; j <= xEnd; j++) {
			ST7789_WriteData(data, sizeof(data));
		}
	}
	HAL_DelayMs(25);
}
//-----------------------------------------------------------------------------------------
uint16_t getY(uint8_t line, uint8_t h)
{
	if (line > (ST7789_HEIGHT / h)) return ST7789_HEIGHT;

	return ((h * line) + 6);
}
//-----------------------------------------------------------------------------------------
void clrLine(uint8_t line, uint8_t h, uint16_t bk)
{
	uint16_t y = getY(line, h);
	ST7789_SetAddressWindow(0, y, ST7789_WIDTH - 1, y + h - 1);

	uint8_t data[ST7789_WIDTH << 1] = {0};
	uint16_t i = 0, j, bkcolor = HTONS(bk);
	for (j = 0; j < ST7789_WIDTH; j++) {
		*(uint16_t *)(data + i) = bkcolor;
		i += 2;
	}

	for (j = 0; j < ST7789_HEIGHT; j++) {
		ST7789_WriteDataLine(data, sizeof(data));
		//HAL_SPI_Exchange(spiPORT, data, rx_tmp, sizeof(data), waits << 2);
	}
	HAL_DelayMs(25);
}
//-----------------------------------------------------------------------------------------
void clrLines(uint8_t sline, uint8_t eline, uint8_t h, uint16_t bk)
{
	//ST7789_Fill(0, getY(sline, h), ST7789_WIDTH - 1, getY(eline, h) + h - 1, bk);
	//
	uint16_t sy = getY(sline, h);
	uint16_t ey = getY(eline, h) + h - 2;
	ST7789_SetAddressWindow(0, sy, ST7789_WIDTH - 1, ey);

	uint8_t data[ST7789_WIDTH << 1] = {0};
	uint16_t i = 0, j, bkcolor = HTONS(bk);
	for (j = 0; j < ST7789_WIDTH; j++) {
		*(uint16_t *)(data + i) = bkcolor;
		i += 2;
	}
	for (uint16_t i = sy; i <= ey; i++) ST7789_WriteDataLine(data, sizeof(data));
	//

	HAL_DelayMs(25);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
	if ((x < 0) || (x >= ST7789_WIDTH) ||
		 (y < 0) || (y >= ST7789_HEIGHT)) return;

	ST7789_SetAddressWindow(x, y, x, y);
	uint8_t data[] = {color >> 8, color & 0xFF};

	ST7789_WriteData(data, sizeof(data));
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawPixel_4px(uint16_t x, uint16_t y, uint16_t color)
{
	if ((x <= 0) || (x > ST7789_WIDTH) || (y <= 0) || (y > ST7789_HEIGHT))	return;

	ST7789_Fill(x - 1, y - 1, x + 1, y + 1, color);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
	uint16_t swap;
    uint16_t steep = ABS(y1 - y0) > ABS(x1 - x0);

    if (steep) {
		swap = x0;
		x0 = y0;
		y0 = swap;

		swap = x1;
		x1 = y1;
		y1 = swap;
        //_swap_int16_t(x0, y0);
        //_swap_int16_t(x1, y1);
    }

    if (x0 > x1) {
		swap = x0;
		x0 = x1;
		x1 = swap;

		swap = y0;
		y0 = y1;
		y1 = swap;
        //_swap_int16_t(x0, x1);
        //_swap_int16_t(y0, y1);
    }

    int16_t dx, dy;
    dx = x1 - x0;
    dy = ABS(y1 - y0);

    int16_t err = dx / 2;
    int16_t ystep;

    if (y0 < y1) {
        ystep = 1;
    } else {
        ystep = -1;
    }

    for (; x0<=x1; x0++) {
        if (steep) {
            ST7789_DrawPixel(y0, x0, color);
        } else {
            ST7789_DrawPixel(x0, y0, color);
        }
        err -= dy;
        if (err < 0) {
            y0 += ystep;
            err += dx;
        }
    }
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawRectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
	ST7789_DrawLine(x1, y1, x2, y1, color);
	ST7789_DrawLine(x1, y1, x1, y2, color);
	ST7789_DrawLine(x1, y2, x2, y2, color);
	ST7789_DrawLine(x2, y1, x2, y2, color);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawCircle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color)
{
	int16_t f = 1 - r;
	int16_t ddF_x = 1;
	int16_t ddF_y = -2 * r;
	int16_t x = 0;
	int16_t y = r;

	ST7789_DrawPixel(x0, y0 + r, color);
	ST7789_DrawPixel(x0, y0 - r, color);
	ST7789_DrawPixel(x0 + r, y0, color);
	ST7789_DrawPixel(x0 - r, y0, color);

	while (x < y) {
		if (f >= 0) {
			y--;
			ddF_y += 2;
			f += ddF_y;
		}
		x++;
		ddF_x += 2;
		f += ddF_x;

		ST7789_DrawPixel(x0 + x, y0 + y, color);
		ST7789_DrawPixel(x0 - x, y0 + y, color);
		ST7789_DrawPixel(x0 + x, y0 - y, color);
		ST7789_DrawPixel(x0 - x, y0 - y, color);

		ST7789_DrawPixel(x0 + y, y0 + x, color);
		ST7789_DrawPixel(x0 - y, y0 + x, color);
		ST7789_DrawPixel(x0 + y, y0 - x, color);
		ST7789_DrawPixel(x0 - y, y0 - x, color);
	}
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data)
{
	if ((x >= ST7789_WIDTH) || (y >= ST7789_HEIGHT)) return;
	if ((x + w - 1) >= ST7789_WIDTH) return;
	if ((y + h - 1) >= ST7789_HEIGHT) return;

	ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);
	ST7789_WriteData((uint8_t *)data, sizeof(uint16_t) * w * h);
}
//-----------------------------------------------------------------------------------------
void ST7789_InvertColors(uint8_t invert)
{
	ST7789_WriteCommand(invert ? 0x21 /* INVON */ : 0x20 /* INVOFF */);
}
//-----------------------------------------------------------------------------------------
void ST7789_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor)
{
uint32_t i, b, j;

	ST7789_SetAddressWindow(x, y, x + font.width - 1, y + font.height - 1);
	uint8_t cdata[] = {color >> 8, color & 0xFF};
	uint8_t bdata[] = {bgcolor >> 8, bgcolor & 0xFF};
	uint8_t *uk = NULL;

	for (i = 0; i < font.height; i++) {
		b = font.data[(ch - 32) * font.height + i];
		for (j = 0; j < font.width; j++) {
			if ((b << j) & 0x8000) {
				uk = cdata;
			} else {
				uk = bdata;
			}
			ST7789_WriteData(uk, sizeof(cdata));
			/*HAL_SPI_Transmit_DMA(portOLED, uk, sizeof(cdata));
			while (HAL_SPI_GetState(portOLED) != HAL_SPI_STATE_READY) {
				if (HAL_SPI_GetState(portOLED) == HAL_SPI_STATE_BUSY_TX) break;
			}*/
		}
	}
}
//-----------------------------------------------------------------------------------------
void ST7789_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor)
{
	if (!str) return;

	while (*str) {
		if (x + font.width >= ST7789_WIDTH) {
			x = 0;
			y += font.height;
			if (y + font.height >= ST7789_HEIGHT) break;

			if (*str == ' ') {// skip spaces in the beginning of the new line
				str++;
				continue;
			}
		}
		if (*str != '\n') {
			ST7789_WriteChar(x, y, *str, font, color, bgcolor);
			x += font.width;
		} else {
			x = 0;
			y += font.height;
		}
		str++;
	}
	HAL_DelayMs(25);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
uint8_t i;

	/* Check input parameters */
	if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;

	/* Check width and height */
	if ((x + w) >= ST7789_WIDTH) w = ST7789_WIDTH - x;
	if ((y + h) >= ST7789_HEIGHT) h = ST7789_HEIGHT - y;

	/* Draw lines */
	for (i = 0; i <= h; i++) ST7789_DrawLine(x, y + i, x + w, y + i, color);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color)
{
	ST7789_DrawLine(x1, y1, x2, y2, color);
	ST7789_DrawLine(x2, y2, x3, y3, color);
	ST7789_DrawLine(x3, y3, x1, y1, color);
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawFilledTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color)
{
int16_t deltax = 0, deltay = 0, x = 0, y = 0, xinc1 = 0, xinc2 = 0,
		yinc1 = 0, yinc2 = 0, den = 0, num = 0, numadd = 0, numpixels = 0,
		curpixel = 0;

	deltax = ABS(x2 - x1);
	deltay = ABS(y2 - y1);
	x = x1;
	y = y1;

	if (x2 >= x1) {
		xinc1 = 1;
		xinc2 = 1;
	} else {
		xinc1 = -1;
		xinc2 = -1;
	}

	if (y2 >= y1) {
		yinc1 = 1;
		yinc2 = 1;
	} else {
		yinc1 = -1;
		yinc2 = -1;
	}

	if (deltax >= deltay) {
		xinc1 = 0;
		yinc2 = 0;
		den = deltax;
		num = deltax / 2;
		numadd = deltay;
		numpixels = deltax;
	} else {
		xinc2 = 0;
		yinc1 = 0;
		den = deltay;
		num = deltay / 2;
		numadd = deltax;
		numpixels = deltay;
	}

	for (curpixel = 0; curpixel <= numpixels; curpixel++) {
		ST7789_DrawLine(x, y, x3, y3, color);

		num += numadd;
		if (num >= den) {
			num -= den;
			x += xinc1;
			y += yinc1;
		}
		x += xinc2;
		y += yinc2;
	}
}
//-----------------------------------------------------------------------------------------
void ST7789_DrawFilledCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
	int16_t f = 1 - r;
	int16_t ddF_x = 1;
	int16_t ddF_y = -2 * r;
	int16_t x = 0;
	int16_t y = r;

	ST7789_DrawPixel(x0, y0 + r, color);
	ST7789_DrawPixel(x0, y0 - r, color);
	ST7789_DrawPixel(x0 + r, y0, color);
	ST7789_DrawPixel(x0 - r, y0, color);
	ST7789_DrawLine(x0 - r, y0, x0 + r, y0, color);

	while (x < y) {
		if (f >= 0) {
			y--;
			ddF_y += 2;
			f += ddF_y;
		}
		x++;
		ddF_x += 2;
		f += ddF_x;

		ST7789_DrawLine(x0 - x, y0 + y, x0 + x, y0 + y, color);
		ST7789_DrawLine(x0 + x, y0 - y, x0 - x, y0 - y, color);

		ST7789_DrawLine(x0 + y, y0 + x, x0 - y, y0 + x, color);
		ST7789_DrawLine(x0 + y, y0 - x, x0 - y, y0 - x, color);
	}
}
//-----------------------------------------------------------------------------------------
void ST7789_TearEffect(uint8_t tear)
{
	ST7789_WriteCommand(tear ? 0x35 /* TEON */ : 0x34 /* TEOFF */);
}
//-----------------------------------------------------------------------------------------
char *mkLineCenter(char *str, uint16_t width)
{
char st[32] = {0};

	uint8_t k = strlen(str);
	uint8_t all = ST7789_WIDTH / width;
	if (k <= all) {
		memset(st, 0x20, sizeof(st));
		uint8_t n = (all - k) >> 1;
		strncpy((char *)&st[n], str, k);
		st[all + 1] = '\0';
		strcpy(str, st);
	}
	return str;
}
//-----------------------------------------------------------------------------------------

#endif

