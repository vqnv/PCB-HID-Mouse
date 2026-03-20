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
#include "spi.h"
#include "tim.h"
#include "usb_device.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbd_hid.h"
#include "SROM_PMW3389.h"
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
volatile int8_t x_movement = 0;
volatile int8_t y_movement = 0;
volatile int8_t wheel = 0;
volatile uint8_t buttons = 0;
volatile uint8_t report_buffer[4];
extern USBD_HandleTypeDef hUsbDeviceFS;/*PA5 is NCS */ /*PA4 IS MOTION */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define NCS_PORT GPIOA
#define NCS_PIN GPIO_PIN_5
void delay_us(uint32_t us) {
    uint32_t count = us * 48;
    while (count--) __asm__("nop");
}

void pmw_write(uint8_t reg, uint8_t data){
	  uint8_t addr = reg | 0x80;

	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
	  HAL_SPI_Transmit(&hspi2, (uint8_t *)&addr, 1, 100);
	  HAL_SPI_Transmit(&hspi2, &data, 1, 100);
	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

	  delay_us(1);

  }
  uint8_t pmw_read(uint8_t reg){
	  uint8_t addr = reg & 0x7F; // Ensure MSB is 0
	  uint8_t received_data = 0;

  	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

  	  HAL_SPI_Transmit(&hspi2, &addr, 1, 100); // Ask for register

  	    // THE MOST IMPORTANT LINE IN THE DRIVER:
  	  delay_us(160); // Wait for sensor to fetch the data

  	  HAL_SPI_Receive(&hspi2, &received_data, 1, 100); // Read the answer

  	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Stop

  	  delay_us(20); // Short break
  	  return received_data;

    }


  void srom_upload(void){
	  pmw_write(0x13, 0x1D);
	  HAL_Delay(10);
	  pmw_write(0x13, 0x18);
	  delay_us(1);
	  uint8_t burst_cmd = 0x62 | 0x80;
	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
	  HAL_SPI_Transmit(&hspi2,&burst_cmd, 1, 100);
	  for(int i = 0; i < 4094; i++){
		  HAL_SPI_Transmit(&hspi2, (uint8_t*)&srom_data[i], 1, 100);
		  delay_us(15);
	  }
	  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
	  HAL_Delay(10);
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
  MX_USB_DEVICE_Init();
  MX_SPI2_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
    HAL_Delay(50);

    // Reset the SPI Port (Toggle NCS just to be safe)
    HAL_Delay(50);
    srom_upload();


//    if (pmw_read(0x00) != 0x47){
//        while(1);
//    }
//
//    if (pmw_read(0x2A) == 0x00){
//        while(1);
//    }

    pmw_write(0x0F, 0x02); // Enable Sensor
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIOC clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    uint8_t LMB = 0;
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    uint8_t RMB = 0;
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    uint8_t MMB = 0;


    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    uint16_t mouse_wheel_last = (uint16_t)TIM2->CNT;
    uint16_t current_value = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
        {
            // --- FIX 3 START: Manual Burst Mode (No pmw_read) ---
        	LMB = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_7) == GPIO_PIN_RESET);
        	RMB = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12) == GPIO_PIN_RESET);
        	MMB = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET);
            // BUG 2 REMAINS: This | 0x80 makes it a WRITE command, so reading will fail
        	x_movement = 0;
        	y_movement = 0;
            // --- FIX 3 END ---
            buttons = 0;
            if (LMB) {
            	buttons |= 1;
            }
            if (RMB){
            	buttons |= 1 << 1;
            }
            if (MMB){
                buttons |= 1 << 2;
            }
            current_value = TIM2->CNT;
            int16_t mouse_value = (int16_t)(current_value - mouse_wheel_last);
            if (mouse_value >= 4){
                wheel = 1;
                mouse_wheel_last += 4;
                HAL_Delay(50);
            }
            else if (mouse_value <= -4){
                wheel = -1;
                mouse_wheel_last -= 4;
                HAL_Delay(50);
            }
            else {
                wheel = 0;
            }

            //ADD THE WHEEL BUTTON AS WELL U FUCK
            report_buffer[0] = buttons;
            report_buffer[1] = x_movement;
            report_buffer[2] = y_movement;
            report_buffer[3] = wheel;

            USBD_HID_SendReport(&hUsbDeviceFS, (uint8_t*)report_buffer, 4);
            HAL_Delay(1);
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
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
