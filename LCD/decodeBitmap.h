#include <stdint.h>
#ifndef DECODE_BITMAP_H
#define DECODE_BITMAP_H

#include "LCD_BMP.h"

#define LCD_BUFFER_SIZE     128*128
#define COLOR_TABLE_OFFSET  54

typedef enum {
    IDLE,
    colorXPixels,
    colorOnePixel,
    EndOfLineDefault,
    EndOfFILeDefault,
    XPixelDefaut
}StatesRLE;

void decodeBitmapLCD(const char* bmpBuffer, uint16_t* imageBuffer, uint16_t sizeOfImgBuffer);

uint32_t DrawBmp(BMP_STRUCT * bmpHeader, uint32_t posX, uint32_t posY, uint16_t * displayBuffer);

uint32_t DrawRLE8Bmp(BMP_STRUCT * bmpHeader, uint32_t posX, uint32_t posY, uint16_t * displayBuffer);

void colorSomePixels(uint16_t * displayBuffer, uint16_t nbrOfPix, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX, uint16_t sizeY);

void colorLine(uint16_t * displayBuffer, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX);

void finishFile(uint16_t * displayBuffer, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX, uint16_t sizeY);

#endif // DECODE_BITMAP_H