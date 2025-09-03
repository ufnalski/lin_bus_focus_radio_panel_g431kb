/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ssd1306.h"

// https://github.com/nayuki/QR-Code-generator
// https://www.nayuki.io/page/qr-code-generator-library
#include "qrcodegen.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LIN_SEND_PERIOD 100
#define TX_BUFFER_SIZE 11
#define RX_BUFFER_SIZE_BUTTONS 12

#define BUTTONS_KNOB_RADIO_LIN_MSG_ID 0x10
#define LEDS_RADIO_LIN_MSG_ID 0x11

#define LED_BRIGHTNESS 3 // 0x00 - 0x03
#define LED_VOLUME_ON 1
#define LED_TRIANGLE_PADLOCK_ON 1
#define LED_CD_SLOT_ON 1
#define LED_OK_ARROWS_ON 1
#define LED_ALL_OTHERS_ON 1

#define BLINK_TRIANGLE 1

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
// All the Ford Focus Mk3 2015 radio panel related code put in the main file (main.c)
// - do not do it this way unless it is just a quick Friday night hack
// you are not going to revisit or share with the community ;)
enum FordFocusRadioKnobAndButtons // just a couple of exemplary ones
{
	BUTTON_NONE = 0,
	BUTTON_EJECT,
	BUTTON_CD,
	BUTTON_RADIO,
	BUTTON_OK,
	BUTTON_ARROW_RIGHT,
	KNOB_VOLUME_ADJUST_DOWN,
	KNOB_VOLUME_ADJUST_UP,
	BUTTON_NUMBER_8
};

enum FordFocusKnobTurnStyle
{
	TURN_STYLE_NOT_APPLICABLE = 0,
	TURN_STYLE_SLOW,
	TURN_STYLE_NORMAL,
	TURN_STYLE_FAST,
	TURN_STYLE_PANIC
};

enum FordFocusButtonPressStyle
{
	PRESS_STYLE_NOT_APPLICABLE = 0,
	PRESS_STYLE_SHORT,
	PRESS_STYLE_NORMAL,
	PRESS_STYLE_LONG,
	PRESS_STYLE_VERY_LONG
};

static const char *const button_actions[] = /* memory-expensive formatting :) */
{ [BUTTON_NONE] = "none                                                 ",
		[BUTTON_EJECT] = "eject                                         ",
		[BUTTON_CD] = "CD                                               ",
		[BUTTON_RADIO] = "radio                                         ",
		[BUTTON_OK] = "OK                                               ",
		[BUTTON_ARROW_RIGHT] = "right arrow                             ",
		[KNOB_VOLUME_ADJUST_DOWN ] = "volume down                       ",
		[KNOB_VOLUME_ADJUST_UP ] = "volume up                           ",
		[BUTTON_NUMBER_8 ] = "number 8                                  " };

static const char *const turn_styles[] =
{ [TURN_STYLE_NOT_APPLICABLE] = "not applicable                         ",
		[TURN_STYLE_SLOW] = "slow speed                                 ",
		[TURN_STYLE_NORMAL] = "normal speed                             ",
		[TURN_STYLE_FAST ] = "fast speed                                ",
		[TURN_STYLE_PANIC ] = "panic mode                               " };

static const char *const press_styles[] =
{ [PRESS_STYLE_NOT_APPLICABLE] = "not applicable                        ",
		[PRESS_STYLE_SHORT] = "short press                              ",
		[PRESS_STYLE_NORMAL] = "normal press                            ",
		[PRESS_STYLE_LONG] = "long press                                ",
		[PRESS_STYLE_VERY_LONG ] = "very long press                     " };

enum FordFocusRadioKnobAndButtons button_action_index = BUTTON_NONE;
enum FordFocusKnobTurnStyle turn_style_index = TURN_STYLE_NOT_APPLICABLE;
enum FordFocusButtonPressStyle press_style_index = PRESS_STYLE_NOT_APPLICABLE;

uint8_t txData[TX_BUFFER_SIZE];
uint8_t rxData[RX_BUFFER_SIZE_BUTTONS];
uint8_t turn_knob_flag = 0;

uint32_t LinSendSoftTimer;

uint8_t toggle_variable;
uint32_t SoftTimer500;

volatile uint8_t lin_data_received_flag = 0;

extern DMA_HandleTypeDef hdma_usart1_rx;

uint8_t lcd_line[64];
uint32_t uart_message_length;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
// https://controllerstech.com/stm32-uart-8-lin-protocol-part-1/
// https://controllerstech.com/stm32-uart-9-lin-protocol-part-2/
// https://controllerstech.com/stm32-uart-10-lin-protocol-part-3/
uint8_t Pid_Calc(uint8_t ID);
uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size);

static void showPartDatasheet(void);
static void printQr(const uint8_t qrcode[]);
static void displayQr(const uint8_t qrcode[]);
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
	MX_DMA_Init();
	MX_USART1_UART_Init();
	MX_I2C3_Init();
	/* USER CODE BEGIN 2 */

	LinSendSoftTimer = HAL_GetTick();
	SoftTimer500 = HAL_GetTick();

	/* USER CODE END 2 */

	/* Initialize leds */
	BSP_LED_Init(LED_GREEN);

	/* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
	BspCOMInit.BaudRate = 115200;
	BspCOMInit.WordLength = COM_WORDLENGTH_8B;
	BspCOMInit.StopBits = COM_STOPBITS_1;
	BspCOMInit.Parity = COM_PARITY_NONE;
	BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
	if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
	{
		Error_Handler();
	}

	/* USER CODE BEGIN BSP */

	/* -- Sample board code to send message over COM1 port ---- */
	printf("\r\nWelcome to the LIN bus world!\r\n");

	ssd1306_Init();

	showPartDatasheet();
	HAL_Delay(1000);

	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 0);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(22, 10);
	ssd1306_WriteString("Ford Focus Mk3", Font_6x8, White);
	ssd1306_SetCursor(5, 19);
	ssd1306_WriteString("radio panel (2015)", Font_6x8, White);
	ssd1306_UpdateScreen();

	/* -- Sample board code to switch on leds ---- */
	BSP_LED_On(LED_GREEN);

	/* USER CODE END BSP */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{

		/* -- Sample board code to toggle leds ---- */
		BSP_LED_Toggle(LED_GREEN);

		if (HAL_GetTick() - SoftTimer500 > 500)
		{
			SoftTimer500 = HAL_GetTick();
			toggle_variable ^= 1;
		}

		if (lin_data_received_flag == 1)
		{
			lin_data_received_flag = 0;
			HAL_GPIO_TogglePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin);

			uart_message_length = sprintf((char*) lcd_line,
					"R: %02X %02X %02X %02X %02X %02X %02X %02X (%02X)",
					rxData[3], rxData[4], rxData[5], rxData[6], rxData[7],
					rxData[8], rxData[9], rxData[10], rxData[11]);
			printf((char*) lcd_line);
			printf("\r\n");

			ssd1306_SetCursor(2, 38);
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);

			if (rxData[9] == 0x1F)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_UP;
				turn_style_index = TURN_STYLE_SLOW;
			}
			else if (rxData[9] == 0x20)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_UP;
				turn_style_index = TURN_STYLE_NORMAL;
			}
			else if (rxData[9] == 0x21)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_UP;
				turn_style_index = TURN_STYLE_FAST;
			}
			else if (rxData[9] >= 0x22)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_UP;
				turn_style_index = TURN_STYLE_PANIC;
			}
			else if (rxData[9] == 0x1D)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_DOWN;
				turn_style_index = TURN_STYLE_SLOW;
			}
			else if (rxData[9] == 0x1C)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_DOWN;
				turn_style_index = TURN_STYLE_NORMAL;
			}
			else if (rxData[9] == 0x1B)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_DOWN;
				turn_style_index = TURN_STYLE_FAST;
			}
			else if (rxData[9] <= 0x1A)
			{
				turn_knob_flag = 1;
				button_action_index = KNOB_VOLUME_ADJUST_DOWN;
				turn_style_index = TURN_STYLE_PANIC;
			}
			else if (rxData[3] == 0x34)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_EJECT;

			}
			else if (rxData[3] == 0x15)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_CD;
			}
			else if (rxData[3] == 0x14)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_RADIO;
			}
			else if (rxData[3] == 0x28)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_OK;
			}
			else if (rxData[3] == 0x2A)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_ARROW_RIGHT;
			}
			else if (rxData[3] == 0x08)
			{
				turn_knob_flag = 0;
				button_action_index = BUTTON_NUMBER_8;
			}
			// not to be continued (:
			else

			{
				__NOP();  // keep displaying last action
			}

			// press style detection
			if (rxData[7] == 0x01)
			{
				press_style_index = PRESS_STYLE_SHORT;
			}
			else if (rxData[7] == 0x02)
			{
				press_style_index = PRESS_STYLE_NORMAL;
			}
			else if (rxData[7] == 0x03)
			{
				press_style_index = PRESS_STYLE_LONG;
			}
			else if (rxData[7] == 0x04)
			{
				press_style_index = PRESS_STYLE_VERY_LONG;
			}
			else
			{
				__NOP();  // keep displaying last style
			}

			ssd1306_SetCursor(2, 47);
			sprintf((char*) lcd_line, "A: %s",
					*(button_actions + button_action_index));
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_SetCursor(2, 56);
			if (turn_knob_flag == 1)
			{
				sprintf((char*) lcd_line, "S: %s",
						*(turn_styles + turn_style_index));
			}
			else
			{
				sprintf((char*) lcd_line, "S: %s",
						*(press_styles + press_style_index));
			}
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();
		}

		if (HAL_GetTick() - LinSendSoftTimer > LIN_SEND_PERIOD)
		{
			LinSendSoftTimer = HAL_GetTick();

			txData[0] = 0x55;  // sync field
			txData[1] = Pid_Calc(LEDS_RADIO_LIN_MSG_ID);
			txData[2] = LED_VOLUME_ON
					| ((LED_TRIANGLE_PADLOCK_ON
							&& (!(toggle_variable && BLINK_TRIANGLE))) << 1)
					| (LED_CD_SLOT_ON << 2) | (LED_OK_ARROWS_ON << 3)
					| (LED_ALL_OTHERS_ON << 4);
			txData[3] = 0x00;  // unused?
			txData[4] = LED_BRIGHTNESS;  // brightness 0x00 - 0x03
			txData[5] = Checksum_Calc(0x00, txData + 2, 3); // classic checksum as for LIN 1.3

			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit(&huart1, txData, 6, 10);

			ssd1306_SetCursor(2, 29);
			sprintf((char*) lcd_line, "T: %02X %02X %02X (%02X)", txData[2],
					txData[3], txData[4], txData[5]);
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();

			HAL_Delay(20);
			// ask for buttons
			txData[0] = 0x55; // 9600 or 10400 - not sure which one natively because slave is able to sync to both of them
			txData[1] = Pid_Calc(BUTTONS_KNOB_RADIO_LIN_MSG_ID);

			memset(rxData, 0x00, RX_BUFFER_SIZE_BUTTONS);

			HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxData,
			RX_BUFFER_SIZE_BUTTONS);

			__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);

			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit_DMA(&huart1, txData, 2);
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
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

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
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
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
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
		lin_data_received_flag = 1;
//		HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
	}
}

uint8_t Pid_Calc(uint8_t ID)
{
	if (ID > 0x3F)
		Error_Handler();
	uint8_t IDBuf[6];
	for (int i = 0; i < 6; i++)
	{
		IDBuf[i] = (ID >> i) & 0x01;
	}

	uint8_t P0 = (IDBuf[0] ^ IDBuf[1] ^ IDBuf[2] ^ IDBuf[4]) & 0x01;
	uint8_t P1 = ~((IDBuf[1] ^ IDBuf[3] ^ IDBuf[4] ^ IDBuf[5]) & 0x01);

	ID = ID | (P0 << 6) | (P1 << 7);
	return ID;
}

uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size)
{
	uint8_t buffer[size + 2];
	uint16_t sum = 0;
	buffer[0] = PID;
	for (int i = 0; i < size; i++)
	{
		buffer[i + 1] = data[i];
	}

	for (int i = 0; i < size + 1; i++)
	{
		sum = sum + buffer[i];
		if (sum > 0xff)
			sum = sum - 0xff;
	}

	sum = 0xff - sum;
	return sum;
}

static void showPartDatasheet(void)
{
	//const char *text = "Enjoy your life. There is no second take on it.";
	const char *text = "https://allegro.pl/listing?string=bm5t18k811ba";
	enum qrcodegen_Ecc errCorLvl = qrcodegen_Ecc_LOW;  // Error correction level

	// Make and print the QR Code symbol
	uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
	uint8_t tempBuffer[qrcodegen_BUFFER_LEN_MAX];
	bool ok = qrcodegen_encodeText(text, tempBuffer, qrcode, errCorLvl,
	qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
	if (ok)
	{
		displayQr(qrcode);
		printQr(qrcode);
	}

}

static void printQr(const uint8_t qrcode[])
{
	int size = qrcodegen_getSize(qrcode);
	int border = 4;
	for (int y = -border; y < size + border; y++)
	{
		for (int x = -border; x < size + border; x++)
		{
			printf("%s", qrcodegen_getModule(qrcode, x, y) ? "##" : "  ");
		}
		printf("\r\n");
	}
	printf("\r\n");
}

static void displayQr(const uint8_t qrcode[])
{
	int size = qrcodegen_getSize(qrcode);
	int border = 0;
	ssd1306_Fill(Black);
	for (int y = -border; y < size + border; y++)
	{
		for (int x = -border; x < size + border; x++)
		{
			if (qrcodegen_getModule(qrcode, x, y) == 1)
			{
				ssd1306_DrawPixel(2 * x + 40, 2 * y, White);
				ssd1306_DrawPixel(2 * x + 1 + 40, 2 * y + 1, White);
				ssd1306_DrawPixel(2 * x + 40, 2 * y + 1, White);
				ssd1306_DrawPixel(2 * x + 1 + 40, 2 * y, White);

				//ssd1306_FillRectangle(x, y, x+1, y+1,White);
			}
			//	printf("%s",qrcodegen_getModule(qrcode, x, y) ? "##" : "  ");
		}
		//	printf("\r\n");
	}
//	printf("\r\n");
	ssd1306_UpdateScreen();
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/**
 * @}
 */

/**
 * @}
 */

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
