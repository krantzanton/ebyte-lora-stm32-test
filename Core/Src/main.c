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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_tx;

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
void DMATransferComplete(DMA_HandleTypeDef *hmda);
static void lora_send_can_like(uint16_t can_id, const uint8_t *data,
                               uint8_t dlc);

static uint8_t lora_checksum(const uint8_t *data, uint8_t len);
static void lora_send_dma(const uint8_t *data, uint16_t len);
static void wait_lora_ready(void);
static void set_le_signal(uint8_t *data, uint8_t start_bit, uint8_t length,
                          uint32_t raw);
static void send_test_gnss_status(void);

static void send_test_vehicle_status(void);
static void send_test_steeringwheel_diagnostics(void);
static void send_test_pack_voltage_current(void);
static void send_test_ntc0(void);
/* USER CODE END PFP */

/* Private user code
 * ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU
   * Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the
   * Systick.
   */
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
  MX_USART2_UART_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_DMA_RegisterCallback(&hdma_usart1_tx, HAL_DMA_XFER_CPLT_CB_ID,
                           &DMATransferComplete);

  HAL_GPIO_WritePin(lora_m0_GPIO_Port, lora_m0_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(lora_m1_GPIO_Port, lora_m1_Pin, GPIO_PIN_RESET);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    send_test_gnss_status();
    HAL_Delay(20);

    send_test_vehicle_status();
    HAL_Delay(20);

    send_test_steeringwheel_diagnostics();
    HAL_Delay(20);

    send_test_ntc0();
    HAL_Delay(20);

    send_test_pack_voltage_current();
    HAL_Delay(20);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
   */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void) {

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */
}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void) {

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */
}

/**
 * Enable DMA controller clock
 */
static void MX_DMA_Init(void) {

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin | lora_m1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(lora_m0_GPIO_Port, lora_m0_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin lora_m1_Pin */
  GPIO_InitStruct.Pin = LD2_Pin | lora_m1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : lora_aux_Pin */
  GPIO_InitStruct.Pin = lora_aux_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(lora_aux_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : lora_m0_Pin */
  GPIO_InitStruct.Pin = lora_m0_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(lora_m0_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

static void wait_lora_ready(void) {
  while (HAL_GPIO_ReadPin(lora_aux_GPIO_Port, lora_aux_Pin) == GPIO_PIN_RESET) {
  }
}

static volatile uint8_t lora_dma_busy = 0;

static uint8_t lora_tx_buf[128];

static void lora_send_dma(const uint8_t *data, uint16_t len) {
  if (lora_dma_busy) {
    return;
  }

  if (len == 0 || len > sizeof(lora_tx_buf)) {
    return;
  }

  memcpy(lora_tx_buf, data, len);

  lora_dma_busy = 1;

  huart1.Instance->CR3 |= USART_CR3_DMAT;

  wait_lora_ready();
  HAL_StatusTypeDef st =
      HAL_DMA_Start_IT(&hdma_usart1_tx, (uint32_t)lora_tx_buf,
                       (uint32_t)&huart1.Instance->DR, len);

  if (st != HAL_OK) {
    huart1.Instance->CR3 &= ~USART_CR3_DMAT;
    lora_dma_busy = 0;
  }
}

void DMATransferComplete(DMA_HandleTypeDef *hdma) {
  if (hdma == &hdma_usart1_tx) {
    huart1.Instance->CR3 &= ~USART_CR3_DMAT;
    lora_dma_busy = 0;
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
  }
}

static uint8_t lora_checksum(const uint8_t *data, uint8_t len) {
  uint8_t check = 0;

  for (uint8_t i = 0; i < len; i++) {
    check ^= data[i];
  }

  return check;
}

static void lora_send_can_like(uint16_t can_id, const uint8_t *data,
                               uint8_t dlc) {
  if (dlc > 8) {
    dlc = 8;
  }

  uint8_t pkt[12];
  uint8_t idx = 0;

  // CAN ID, little-endian like the C++ cast likely did on Teensy/ARM
  pkt[idx++] = (uint8_t)(can_id & 0xFF);
  pkt[idx++] = (uint8_t)((can_id >> 8) & 0xFF);

  // Data length
  pkt[idx++] = dlc;

  // Payload
  memcpy(&pkt[idx], data, dlc);
  idx += dlc;

  // Checksum over ID + DLC + payload
  uint8_t checksum = lora_checksum(pkt, idx);
  pkt[idx++] = checksum;

  lora_send_dma(pkt, idx);
}

static void set_le_signal(uint8_t *data, uint8_t start_bit, uint8_t length,
                          uint32_t raw) {
  for (uint8_t i = 0; i < length; i++) {
    uint8_t bit_val = (raw >> i) & 1u;
    uint8_t bit_pos = start_bit + i;
    uint8_t byte_index = bit_pos / 8;
    uint8_t bit_index = bit_pos % 8;

    if (bit_val) {
      data[byte_index] |= (uint8_t)(1u << bit_index);
    } else {
      data[byte_index] &= (uint8_t)~(1u << bit_index);
    }
  }
}

static void send_test_gnss_status(void) {
  uint8_t data[1] = {0};

  // GnssStatus, ID 0x001
  // FixType:    start 0, len 3
  // Satellites: start 3, len 5
  set_le_signal(data, 0, 3, 3);  // FixType = 3
  set_le_signal(data, 3, 5, 12); // Satellites = 12

  lora_send_can_like(0x001, data, 1);
}

static void send_test_vehicle_status(void) {
  uint8_t data[2] = {0};

  // VehicleStatus, ID 0x644
  // vehicle_speed: start 0, len 12, scale 0.0390625, offset -10
  //
  // physical = raw * 0.0390625 - 10
  // For 40 km/h:
  // raw = (40 + 10) / 0.0390625 = 1280 = 0x500
  set_le_signal(data, 0, 12, 1280);

  lora_send_can_like(0x644, data, 2);
}

static void send_test_steeringwheel_diagnostics(void) {
  uint8_t data[1] = {0};

  // SteeringWheelDiagnostics, ID 0x641
  // bit 2 = lost_comm_mppt2
  // bit 4 = lost_comm_bms
  set_le_signal(data, 2, 1, 1);
  set_le_signal(data, 4, 1, 1);

  lora_send_can_like(0x641, data, 1);
}

static void send_test_ntc0(void) {
  uint8_t data[2] = {0};

  // NTC0, ID 0x300
  // Temperature: start 0, len 16, scale 0.01
  //
  // 25.34 degC -> raw = 2534 = 0x09E6
  set_le_signal(data, 0, 16, 2534);

  lora_send_can_like(0x300, data, 2);
}

static void send_test_pack_voltage_current(void) {
  uint8_t data[8] = {0};

  // PackVoltageCurrent, ID 0x6FA
  //
  // Voltage: start 0,  len 32, unsigned, mV
  // Current: start 32, len 32, signed,   mA

  uint32_t voltage_raw = 120000;       // 120000 mV = 120 V
  int32_t current_raw_signed = -15000; // -15000 mA = -15 A
  uint32_t current_raw = (uint32_t)current_raw_signed;

  set_le_signal(data, 0, 32, voltage_raw);
  set_le_signal(data, 32, 32, current_raw);

  lora_send_can_like(0x6FA, data, 8);
}

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state
   */
  __disable_irq();
  while (1) {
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
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n",
     file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
