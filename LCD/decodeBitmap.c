#include "decodeBitmap.h"
#include "LCD_Driver.h"

void decodeBitmapLCD(const char* bmpBuffer, uint16_t* imageBuffer, uint16_t sizeOfImgBuffer){
    BMP_STRUCT* bmpPointer = (BMP_STRUCT*)bmpBuffer;
    
    uint16_t offset = bmpPointer->bfOffBits;
    uint16_t idxBuffer = sizeOfImgBuffer;

    //uint16_t sizeX = bmpPointer->biWidth;
    //uint16_t sizeY = bmpPointer->biHeight;
    //uint16_t bitsPerPixel = bmpPointer->biBitCount;

    for(int idx = offset; idx < bmpPointer->bfSize; idx += 3){
        if(idxBuffer == 0) return;
        imageBuffer[idxBuffer] = RGB2COLOR(bmpBuffer[idx+2],bmpBuffer[idx+1],bmpBuffer[idx]);
        idxBuffer--;
    }
}

uint32_t DrawBmp(BMP_STRUCT * bmpHeader, uint32_t posX, uint32_t posY, uint16_t * displayBuffer){

    uint16_t sizeX = bmpHeader->biWidth;
    uint16_t sizeY = bmpHeader->biHeight;

    if(sizeX > 128 || sizeY > 128) return 1;

    const char* bmpBuffer = (char*)bmpHeader;

    uint16_t readByteIdx = bmpHeader->bfOffBits;

    for(int y = posY; y < sizeY+posY; y++){
        for(int x = posX; x < sizeX+posX; x++){
            displayBuffer[y*128 + x] = RGB2COLOR(bmpBuffer[readByteIdx+2],bmpBuffer[readByteIdx],bmpBuffer[readByteIdx+1]);
            readByteIdx += 3; // Increment to read the next byte
        }
        readByteIdx += readByteIdx % 4;
    }

    return 0;
}


uint32_t DrawRLE8Bmp(BMP_STRUCT * bmpHeader, uint32_t posX, uint32_t posY, uint16_t * displayBuffer){
    StatesRLE stateRLE = IDLE;  // State of the lecture 
    uint16_t colorTable[256];    // Color table of the compression
    uint16_t nbrToColor = 0;

    const uint16_t sizeX = bmpHeader->biWidth;    // Size X of the picutre
    const uint16_t sizeY = bmpHeader->biHeight;   // Size Y of the picture
    const char* bmpBuffer = (char*)bmpHeader; 

    uint16_t x = 0; // axe x writer for picture
    uint16_t y = 0; // axe y writer for picture

    // Read the color table
    for(int i = 0; i < 256; i ++){
        x = 0;
        colorTable[i] = RGB2COLOR(bmpBuffer[(i*4) + COLOR_TABLE_OFFSET + 2],bmpBuffer[(i*4) + COLOR_TABLE_OFFSET +1 ],bmpBuffer[(i*4) + COLOR_TABLE_OFFSET]);
    }

    // Read the table
    for(int reader = bmpHeader->bfOffBits; reader < bmpHeader->bfSize; reader++){
        switch(stateRLE){
            case IDLE :
                //LCD_DrawBuffer(displayBuffer, U2D_L2R);

                if(bmpBuffer[reader] > 0) stateRLE = colorXPixels;
                else{
                    if(bmpBuffer[reader+1] == 0) stateRLE = EndOfLineDefault;
                    else if(bmpBuffer[reader+1] == 1)  stateRLE = EndOfFILeDefault;
                    else if(bmpBuffer[reader+1] == 2)  stateRLE = XPixelDefaut;
                    else {
                        stateRLE = colorOnePixel;
                        nbrToColor = bmpBuffer[reader+1];
                    }
                }
            break;

            case colorXPixels :
                colorSomePixels(displayBuffer, bmpBuffer[reader-1], colorTable[(uint8_t)bmpBuffer[reader]], &x, &y, sizeX, sizeY);
                stateRLE = IDLE;
            break;

            case colorOnePixel :
                if(nbrToColor == 0) {
                    if(reader % 2 == 1) stateRLE = IDLE; // Wait until we passed the padding
                }
                else {
                    colorSomePixels(displayBuffer, 1, colorTable[(uint8_t)bmpBuffer[reader+1]], &x, &y, sizeX, sizeY);
                    nbrToColor --;
                }
            break;

            case EndOfLineDefault :
                colorLine(displayBuffer, colorTable[0], &x, &y, sizeX);
                stateRLE = IDLE;
            break;  

            case EndOfFILeDefault :
                finishFile(displayBuffer, colorTable[0], &x, &y, sizeX, sizeY);
                reader = bmpHeader->bfSize; // End the for loop
            break;

            case XPixelDefaut :
                colorSomePixels(displayBuffer, bmpBuffer[reader+1] + ((uint16_t)bmpBuffer[reader+2] * sizeX) , colorTable[0], &x, &y,  sizeX, sizeY);
                reader += 2; // Reshift reader to align
                stateRLE = IDLE;
            break;


        }

        if(y >= 128) break;
    }

    return 0;
}

void colorSomePixels(uint16_t * displayBuffer, uint16_t nbrOfPix, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX, uint16_t sizeY){
    for(uint16_t i = 0; i < nbrOfPix; i ++){
        displayBuffer[128* (*y) + (*x)] = color;
        (*x) ++;

        if (*x > sizeX) { // Automatically increase Y 
            (*y) ++; 
            (*x) = 0;
        }
    }
}

void colorLine(uint16_t * displayBuffer, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX){
    for(uint16_t i = (*x); i < sizeX; i ++){
        displayBuffer[128*(*y) + i] = color;
    }

    (*y) ++;
    (*x) = 0;
}

void finishFile(uint16_t * displayBuffer, uint16_t color, uint16_t* x, uint16_t* y, uint16_t sizeX, uint16_t sizeY){
    for(int Yidx = *y; Yidx < sizeY; Yidx++){
        for(int Xidx = *x; Xidx < sizeX; Xidx++){
            displayBuffer[Yidx*128 + Xidx] = color;
        }
    }
}