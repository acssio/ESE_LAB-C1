/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "stm32f7xx_hal.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "LCD_Driver.h"
#include "LCD_GUI.h"
//#include "logo.c"
//#include "angryRle.c"  // compile separement (glob LCD), declare extern plus bas
#include "vrt.h"
#include "smallBmp.h"
#include "decodeBitmap.h"
#include <stdio.h>
#include <stdbool.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BUFFER_SIZE (128*128)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */


/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint16_t buffer[2][BUFFER_SIZE];
extern char logo[];
extern char angryRle[];

extern char f0[];
extern char f1[];
extern char f2[];
extern char f3[];
extern char f4[];
extern char f5[];
extern char f6[];
extern char f7[];

char* pictures[] = {f0,f1,f2,f3,f4,f5,f6,f7};

extern DMA_HandleTypeDef hdma_spi2_tx;

volatile bool bFlagDisplayed = true;
volatile uint32_t spiErr = 0;
volatile uint32_t dmaErr = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int __io_putchar(int ch) {
  HAL_UART_Transmit(&huart1, (uint8_t*) &ch, 1, HAL_MAX_DELAY);
  return ch;
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
  if (hspi->Instance == SPI2) {
    HAL_GPIO_WritePin(nCS_LCD_GPIO_Port, nCS_LCD_Pin, GPIO_PIN_SET);
    bFlagDisplayed = true;
  }
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
  if (hspi->Instance == SPI2) {
    // Keep the cause (DMA: 0x01 TE, 0x02 FE, 0x04 DME) for printing in the main loop
    spiErr = hspi->ErrorCode;
    dmaErr = hdma_spi2_tx.ErrorCode;
    // The HAL does not stop the DMA stream on DME/FE errors: abort it so the
    // stream and the SPI handle both return to READY.
    HAL_SPI_Abort(hspi);
    HAL_GPIO_WritePin(nCS_LCD_GPIO_Port, nCS_LCD_Pin, GPIO_PIN_SET);
    bFlagDisplayed = true;
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  LCD_Init(SCAN_DIR_DFT);
  LCD_Clear(BLACK, buffer[0]);
  LCD_Clear(BLACK, buffer[1]);

  //decodeBitmapLCD(logo,buffer,BUFFER_SIZE);
  BMP_STRUCT* bmpPointer = (BMP_STRUCT*)isometric_pixel_0009;
  DrawBmp(bmpPointer,20,40,buffer[0]);
  //DrawRLE8Bmp(bmpPointer, 0, 0, buffer);
  
  uint32_t lastTick = 0;
  uint32_t fps = 0;
  uint32_t idx = 0;
  int8_t bToggleBuffer = 0;

  uint32_t startPolling = 0;
  uint32_t pollingTime = 0;

  setvbuf(stdout, NULL, _IONBF, 0);
  SCB_EnableICache(); // Enable Instruction cache
  SCB_EnableDCache(); // Enable Data cache

  //HAL_DMA_Init(&hdma_spi2_tx);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    fps ++;
    idx ++;

    // Draw the bitmap
    BMP_STRUCT* bmpPointer = (BMP_STRUCT*)pictures[idx %  8];

    if(bToggleBuffer == 0) bToggleBuffer = 1;
    else bToggleBuffer = 0;

    DrawBmp(bmpPointer,0,0,buffer[bToggleBuffer]); // Draw bitmap in the new buffer
    
    // Whait for the end of the transfer

    startPolling = HAL_GetTick();
    while (!bFlagDisplayed);
    bFlagDisplayed = false;
    pollingTime += (HAL_GetTick()- startPolling);

    // Send the new buffer
    LCD_SetGramScanWay(U2D_L2R);
	  LCD_SetWindows(0,0,128,128);
		HAL_GPIO_WritePin(nCS_LCD_GPIO_Port,nCS_LCD_Pin,GPIO_PIN_RESET);


    if (HAL_SPI_Transmit_DMA(&hspi2, (uint8_t *)buffer[bToggleBuffer], BUFFER_SIZE*2) != HAL_OK) {
      // DMA not started: print the cause, then reset SPI + DMA (the HAL leaves
      // the SPI stuck in BUSY_TX when HAL_DMA_Start_IT fails)
      printf("SPI DMA start failed: state=%d err=0x%lx dma_state=%d dma_err=0x%lx\n\r",
             hspi2.State, hspi2.ErrorCode, hdma_spi2_tx.State, hdma_spi2_tx.ErrorCode);
      HAL_SPI_Abort(&hspi2);
      HAL_GPIO_WritePin(nCS_LCD_GPIO_Port, nCS_LCD_Pin, GPIO_PIN_SET);
      bFlagDisplayed = true;
    }

    if(HAL_GetTick() - lastTick >= 1000){
      printf("FPS : %lu\n\r", fps);
      printf("POLLING Time: %lu\n\r", pollingTime);

      pollingTime = 0;
      fps = 0;
      lastTick = HAL_GetTick();
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 216;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_7) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();

  while (1)
  {
    
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
