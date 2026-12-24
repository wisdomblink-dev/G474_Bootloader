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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <string.h>

#include "boot_request.h"
#include "boot_flash.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define APP_START_ADDR    0x08010000UL
#define APP_END_ADDR      0x0807F000UL

#define SRAM_START_ADDR   0x20000000UL
#define SRAM_END_ADDR     0x20020000UL

static bool Bootloader_IsAppValid(void)
{
	uint32_t app_msp;
	uint32_t app_reset;

	app_msp   = *(volatile uint32_t *)APP_START_ADDR;
	app_reset = *(volatile uint32_t *)(APP_START_ADDR + 4U);

	/* Check Stack Pointer */
	if ((app_msp <= SRAM_START_ADDR) ||
			(app_msp > SRAM_END_ADDR) ||
			((app_msp & 0x7U) != 0U))
	{
		return false;
	}

	/* Check Thumb state */
	if ((app_reset & 0x1U) == 0U)
	{
		return false;
	}

	/* Check Reset Handler address */
	uint32_t reset_addr = app_reset & ~0x1UL;

	if ((reset_addr < APP_START_ADDR) ||
			(reset_addr >= APP_END_ADDR))
	{
		return false;
	}

	return true;
}


static void Bootloader_JumpToApp(void)
{
	uint32_t app_msp;
	uint32_t app_reset;

	app_msp   = *(volatile uint32_t *)APP_START_ADDR;
	app_reset = *(volatile uint32_t *)(APP_START_ADDR + 4U);

	HAL_UART_DeInit(&huart2);
	HAL_RCC_DeInit();
	HAL_DeInit();

	__disable_irq();

	/* Stop SysTick */
	SysTick->CTRL = 0;
	SysTick->LOAD = 0;
	SysTick->VAL  = 0;

	/* Clear NVIC interrupts */
	uint32_t nvic_banks = (SCnSCB->ICTR & 0xFU) + 1U;

	for (uint32_t i = 0; i < nvic_banks; i++)
	{
		NVIC->ICER[i] = 0xFFFFFFFFU;
		NVIC->ICPR[i] = 0xFFFFFFFFU;
	}

	SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk |
			SCB_ICSR_PENDSVCLR_Msk;

	/* Set Application Vector Table */
	SCB->VTOR = APP_START_ADDR;

	__DSB();
	__ISB();

	/* Jump to Application */
	__asm volatile (
			"msr msp, %0 \n"
			"cpsie i     \n"
			"bx %1       \n"
			:
			: "r"(app_msp), "r"(app_reset)
			  : "memory"
	);

	__builtin_unreachable();
}


static void Bootloader_Log(const char *msg)
{
	HAL_UART_Transmit(&huart2,
			(uint8_t *)msg,
			strlen(msg),
			100);
}

static void BootFlash_Test(void)
{
    const uint32_t address = BL_FLASH_META_START;
    const uint64_t testData = 0x1122334455667788ULL;

    if (BootFlash_ErasePage(address) != HAL_OK)
    {
        Bootloader_Log("[FLASH] Erase Failed\r\n");
        return;
    }

    Bootloader_Log("[FLASH] Erase OK\r\n");

    if (BootFlash_Program64(address, testData) != HAL_OK)
    {
        Bootloader_Log("[FLASH] Write Failed\r\n");
        return;
    }

    Bootloader_Log("[FLASH] Write OK\r\n");

    if (*(volatile uint64_t *)address == testData)
    {
        Bootloader_Log("[FLASH] Verify OK\r\n");
    }
    else
    {
        Bootloader_Log("[FLASH] Verify Failed\r\n");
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
	MX_USART2_UART_Init();
	/* USER CODE BEGIN 2 */
	Bootloader_Log("[BOOT] Bootloader Start\r\n");

	bool updateRequested = false;

	if (!BootRequest_Consume(&updateRequested))
	{
		Bootloader_Log("[BOOT] Request Register Error\r\n");
	}
	else if (updateRequested)
	{
		Bootloader_Log("[BOOT] Entering Update Mode\r\n");
	}
	else if (Bootloader_IsAppValid())
	{
		Bootloader_Log("[BOOT] Application Valid\r\n");
		Bootloader_Log("[BOOT] Jump to Application\r\n");

		Bootloader_JumpToApp();
	}
	else
	{
		Bootloader_Log("[BOOT] Application Invalid\r\n");
	}

	uint8_t rxData;
	uint32_t lastLogTick = HAL_GetTick();


	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		if (HAL_GetTick() - lastLogTick >= 1000U)
		{
			lastLogTick = HAL_GetTick();

			Bootloader_Log("[BOOT] Waiting...\r\n");
		}

		if (HAL_UART_Receive(&huart2, &rxData, 1, 2) == HAL_OK)
		{
			if (rxData == 'R')
			{
				Bootloader_Log("[BOOT] Reset\r\n");

				NVIC_SystemReset();
			}
			else if (rxData == 'T')
			{
			    BootFlash_Test();
			}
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
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
	RCC_OscInitStruct.PLL.PLLN = 85;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
			|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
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
