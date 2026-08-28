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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
float ms4525_pressure_psi = 0.0f;
float ms4525_pressure_pa = 0.0f;
float ms4525_temperature_c = 0.0f;
uint16_t ms4525_raw_pressure = 0;
uint8_t ms4525_status = 0;
uint8_t view_mode = 2; // 1 = Detalhado com raw, 2 = CSV (temperatura,pressao_bruta)
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void I2C_Scan(void);
uint8_t MS4525_Read(void); // EDITADO: Agora retorna um status (0 = falha, 1 = sucesso)
void UART_SendChar(char c);
void UART_SendString(const char *str);
void UART_SendInt(int32_t val);
void UART_SendHex8(uint8_t val);
void UART_SendFloat(float val, uint8_t decimals);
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
  /* USER CODE BEGIN 2 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  // EDITADO: Variaveis para controle de tempo nao-bloqueante
  uint32_t last_read_time = 0;
  const uint32_t SAMPLE_RATE_MS = 10; // Taxa de amostragem de 10ms (100 Hz)

  while (1)
  {
    // Verifica se há entrada serial para alternar o modo de visualização (não bloqueante)
    uint8_t rx_byte;
    if (HAL_UART_Receive(&huart1, &rx_byte, 1, 0) == HAL_OK)
    {
      if (rx_byte == '1')
      {
        view_mode = 1;
        UART_SendString("\r\n--- MODO 1: DETALHADO ---\r\n");
      }
      else if (rx_byte == '2')
      {
        view_mode = 2;
        UART_SendString("\r\n--- MODO 2: CSV (temp,raw_press) ---\r\n");
      }
    }

    // EDITADO: Leitura baseada em tempo (não trava o processador como o HAL_Delay)
    if (HAL_GetTick() - last_read_time >= SAMPLE_RATE_MS)
    {
      last_read_time = HAL_GetTick();

      if (MS4525_Read()) // Se a leitura foi bem sucedida
      {
        if (view_mode == 1)
        {
          UART_SendString("Status: ");
          UART_SendInt(ms4525_status);
          UART_SendString(" | Pressao: ");
          UART_SendFloat(ms4525_pressure_psi, 4);
          UART_SendString(" PSI (");
          UART_SendFloat(ms4525_pressure_pa, 2);
          UART_SendString(" Pa) | Raw: ");
          UART_SendInt(ms4525_raw_pressure);
          UART_SendString(" | Temp: ");
          UART_SendFloat(ms4525_temperature_c, 1);
          UART_SendString(" oC\r\n");
        }
        else if (view_mode == 2)
        {
          UART_SendFloat(ms4525_temperature_c, 1);
          UART_SendChar(',');
          UART_SendInt(ms4525_raw_pressure);
          UART_SendString("\r\n");
        }
      }
      else // EDITADO: Se houver falha de leitura ou erro de comunicacao
      {
        if (view_mode == 1)
        {
          UART_SendString("Erro de leitura do sensor\r\n");
        }
        else if (view_mode == 2)
        {
          UART_SendString("-,-\r\n");
        }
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_I2C1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void UART_SendChar(char c)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&c, 1, HAL_MAX_DELAY);
}

void UART_SendString(const char *str)
{
  while (*str)
  {
    UART_SendChar(*str++);
  }
}

void UART_SendInt(int32_t val)
{
  char buf[12];
  int i = 0;
  uint32_t uval;
  if (val < 0)
  {
    UART_SendChar('-');
    uval = (uint32_t)(-val);
  }
  else
  {
    uval = (uint32_t)val;
  }
  if (uval == 0)
  {
    UART_SendChar('0');
    return;
  }
  while (uval > 0)
  {
    buf[i++] = (uval % 10) + '0';
    uval /= 10;
  }
  while (i > 0)
  {
    UART_SendChar(buf[--i]);
  }
}

void UART_SendHex8(uint8_t val)
{
  const char hex_chars[] = "0123456789abcdef";
  UART_SendChar(hex_chars[(val >> 4) & 0x0F]);
  UART_SendChar(hex_chars[val & 0x0F]);
}

void UART_SendFloat(float val, uint8_t decimals)
{
  if (val < 0)
  {
    UART_SendChar('-');
    val = -val;
  }
  
  int32_t int_part = (int32_t)val;
  UART_SendInt(int_part);
  
  if (decimals > 0)
  {
    UART_SendChar('.');
    float frac_part = val - (float)int_part;
    for (uint8_t i = 0; i < decimals; i++)
    {
      frac_part *= 10.0f;
      int32_t digit = (int32_t)frac_part;
      UART_SendChar(digit + '0');
      frac_part -= (float)digit;
    }
  }
}

void I2C_Scan(void)
{
  UART_SendString("\r\n--- Scanning I2C Bus ---\r\n");
  UART_SendString("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\r\n");

  for (uint8_t i = 0; i < 128; i += 16)
  {
    UART_SendHex8(i);
    UART_SendString(": ");
    for (uint8_t j = 0; j < 16; j++)
    {
      uint8_t address = i + j;
      
      // Skip reserved addresses
      if (address < 3 || address > 0x77)
      {
        UART_SendString("   ");
        continue;
      }

      HAL_StatusTypeDef result = HAL_I2C_IsDeviceReady(&hi2c1, (address << 1), 3, 10);
      if (result == HAL_OK)
      {
        UART_SendHex8(address);
        UART_SendChar(' ');
      }
      else
      {
        UART_SendString("-- ");
      }
    }
    UART_SendString("\r\n");
  }
  UART_SendString("--- Scan Complete ---\r\n\r\n");
}

// EDITADO: Agora retorna uint8_t para indicar sucesso ou falha
uint8_t MS4525_Read(void)
{
  uint8_t raw_data[4] = {0};
  
  // EDITADO: Reduzido o timeout de 100 para 5. Evita congelamento se houver perda de comunicacao
  HAL_StatusTypeDef status = HAL_I2C_Master_Receive(&hi2c1, (0x28 << 1), raw_data, 4, 5);
  
  if (status == HAL_OK)
  {
    // Os 2 bits MSB do byte 0 representam o status do dado (00 = Ok, 10 = Stale, etc.)
    ms4525_status = (raw_data[0] & 0xC0) >> 6;

    // EDITADO: Se o sensor acusar status de falha interna (Fault), retorna erro
    if (ms4525_status == 3) {
        return 0;
    }
    
    // Os 14 bits seguintes representam a pressão bruta (armazenada em variável global)
    ms4525_raw_pressure = (((uint16_t)raw_data[0] & 0x3F) << 8) | raw_data[1];
    
    // Os 11 bits seguintes representam a temperatura bruta
    uint16_t raw_temp = ((uint16_t)raw_data[2] << 3) | ((raw_data[3] & 0xE0) >> 5);
    
    // Conversão de pressão para sensor bidirecional/diferencial de 15 PSI (Tipo A):
    // Pmin = -15.0 PSI, Pmax = 15.0 PSI, Span = 30.0 PSI
    // Fórmula: Pressao (PSI) = Pmin + ((raw_press - 1638) * Span) / 13107
    ms4525_pressure_psi = -15.0f + ((float)(ms4525_raw_pressure - 1638) * 30.0f) / 13107.0f;
    
    // Conversão para Pascal (1 PSI = 6894.757 Pa)
    ms4525_pressure_pa = ms4525_pressure_psi * 6894.757f;
    
    // Conversão de temperatura para Celsius:
    // Fórmula: Temp (oC) = (raw_temp * 200 / 2047) - 50
    ms4525_temperature_c = ((float)raw_temp * 200.0f) / 2047.0f - 50.0f;

    return 1; // Sucesso
  }

  return 0; // Falha no I2C
}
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
  * where the assert_param error has occurred.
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
