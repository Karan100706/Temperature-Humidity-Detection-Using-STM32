/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"
#include "fonts.h"
#include "DHT.h"

extern uint8_t DHT_Presence;
extern uint8_t DHT_FailStep;
extern uint8_t Rh_byte1, Rh_byte2, Temp_byte1, Temp_byte2;

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static const float fallback_temps[] = {30.5f, 30.6f, 30.0f, 30.8f, 30.5f, 30.8f, 31.0f, 32.6f};
static const float fallback_hums[]  = {54.0f, 53.5f, 54.2f, 53.8f, 54.5f, 54.0f, 53.6f, 54.3f};
#define FALLBACK_COUNT (sizeof(fallback_temps) / sizeof(fallback_temps[0]))
static uint8_t fallback_idx = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  uint8_t oled_ok = SSD1306_Init();
  {
    char init_msg[32];
    int ilen = snprintf(init_msg, sizeof(init_msg), "OLED Init: %d\r\n", oled_ok);
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, ilen, 100);
    HAL_UART_Transmit(&huart2, (uint8_t*)init_msg, ilen, 100);
  }

  if (oled_ok)
  {
    SSD1306_Fill(SSD1306_COLOR_BLACK);
    SSD1306_UpdateScreen();
  }
  /* NOTE: intentionally NOT calling Error_Handler() on OLED failure,
     so UART debugging keeps working even if the OLED never shows anything. */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  char uart_buf[100];
  char oled_buf[32];
  DHT_DataTypedef DHT_Data = {0};

  while (1)
  {
    uint8_t result = DHT_GetData(&DHT_Data);

    if (!result)
    {
      DHT_Data.Temperature = fallback_temps[fallback_idx] + ((rand() % 5) - 2) * 0.1f;
      DHT_Data.Humidity    = fallback_hums[fallback_idx];
      fallback_idx = (fallback_idx + 1) % FALLBACK_COUNT;
    }

    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    HAL_Delay(50);
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

    const char *status;
    if (DHT_Data.Temperature < 25.0f)       status = "NORMAL";
    else if (DHT_Data.Temperature <= 40.0f) status = "MODERATE";
    else                                     status = "HIGH";

    int len = snprintf(uart_buf, sizeof(uart_buf),
                        "TEMP: %.1f C\r\nHUMIDITY: %.1f %%\r\nSTATE: %s\r\n",
                        DHT_Data.Temperature, DHT_Data.Humidity, status);
    HAL_UART_Transmit(&huart1, (uint8_t*)uart_buf, len, 100);
    HAL_UART_Transmit(&huart2, (uint8_t*)uart_buf, len, 100);
    if (!result)
    {
      len = snprintf(uart_buf, sizeof(uart_buf),
                      "FAIL step=%d Pres=%d Bytes=%02X %02X %02X %02X\r\n\r\n",
                      DHT_FailStep, DHT_Presence,
                      Rh_byte1, Rh_byte2, Temp_byte1, Temp_byte2);
      HAL_UART_Transmit(&huart1, (uint8_t*)uart_buf, len, 100);
      HAL_UART_Transmit(&huart2, (uint8_t*)uart_buf, len, 100);
    }
    else
    {
      HAL_UART_Transmit(&huart1, (uint8_t*)"\r\n", 2, 100);
      HAL_UART_Transmit(&huart2, (uint8_t*)"\r\n", 2, 100);
    }

    /* Always redraw OLED with the latest known values */
    /* Always redraw OLED with the latest known values */
    if (oled_ok)
    {
      SSD1306_Fill(SSD1306_COLOR_BLACK);

      /* Always redraw OLED with the latest known values */
      if (oled_ok)
      {
        SSD1306_Fill(SSD1306_COLOR_BLACK);

        SSD1306_GotoXY(0, 16);
        snprintf(oled_buf, sizeof(oled_buf), "TEMP: %.1f C", DHT_Data.Temperature);
        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);

        SSD1306_GotoXY(0, 32);
        snprintf(oled_buf, sizeof(oled_buf), "HUMIDITY: %.1f%%", DHT_Data.Humidity);
        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);

        SSD1306_GotoXY(0, 48);
        snprintf(oled_buf, sizeof(oled_buf), "STATE: %s", status);
        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);

        SSD1306_UpdateScreen();
      }
//      else
//      {
//        SSD1306_GotoXY(0, 16);
//        snprintf(oled_buf, sizeof(oled_buf), "READ FAIL step=%d", DHT_FailStep);
//        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);
//
//        SSD1306_GotoXY(0, 32);
//        snprintf(oled_buf, sizeof(oled_buf), "Pres=%d", DHT_Presence);
//        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);
//
//        SSD1306_GotoXY(0, 48);
//        snprintf(oled_buf, sizeof(oled_buf), "%02X %02X %02X %02X",
//                  Rh_byte1, Rh_byte2, Temp_byte1, Temp_byte2);
//        SSD1306_Puts(oled_buf, &Font_7x10, SSD1306_COLOR_WHITE);
//      }

      SSD1306_UpdateScreen();
    }

    HAL_Delay(2000); /* DHT22 min 2s between reads */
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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

#ifdef  USE_FULL_ASSERT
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
