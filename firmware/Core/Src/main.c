/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Complete Industrial IoT Environment Monitor & Gas Alarm
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h>
#include <string.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "bmp180.h"
#include "dht11.h"
#include "mq_sensor.h"
#include "esp8266.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    ALARM_NORMAL = 0,
    ALARM_ACTIVE,
    ALARM_MUTED
} AlarmState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define THINGSPEAK_API_KEY "YOUR_THINGSPEAK_API_KEY"

// Gas Sensor Alarm Thresholds (0 - 4095)
#define MQ135_THRESHOLD 1500
#define MQ2_THRESHOLD   1500

// Hardware Pin Definitions mapped to Arduino Headers (D3, D4, D5)
#define ALARM_LED_PORT  GPIOE
#define ALARM_LED_PIN   GPIO_PIN_13  // Arduino Header D3 (PE13)

#define BUZZER_PORT     GPIOF
#define BUZZER_PIN      GPIO_PIN_14  // Arduino Header D4 (PF14)

#define MUTE_BTN_PORT   GPIOE
#define MUTE_BTN_PIN    GPIO_PIN_11  // Arduino Header D5 (PE11)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c1;
TIM_HandleTypeDef htim6;
UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */
bmp180_t bmp180;
DHT11_DataTypedef dht;
AlarmState_t alarm_state = ALARM_NORMAL;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM6_Init(void);
static void MX_USART3_UART_Init(void);

/* USER CODE BEGIN PFP */
static uint32_t ADC_ReadChannel(uint32_t channel);
/* USER CODE END PFP */

/* Private user code --------------------------------------------------------- */
/* USER CODE BEGIN 0 */

/**
 * @brief Dynamically switches ADC channel, triggers a conversion, and returns the 12-bit value.
 */
static uint32_t ADC_ReadChannel(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        uint32_t val = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        return val;
    }
    HAL_ADC_Stop(&hadc1);
    return 0;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  MPU_Config();
  HAL_Init();
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_TIM6_Init();
  MX_USART3_UART_Init();

  /* USER CODE BEGIN 2 */
  // 1. Start Microsecond Timer for DHT11
  HAL_TIM_Base_Start(&htim6);

  // 2. Initialize OLED Display
  ssd1306_Init();
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("Booting ESP...", Font_7x10, White);
  ssd1306_UpdateScreen();

  // 3. Wait 3 Seconds for ESP8266 Power-On Boot
  HAL_Delay(3000);

  // 4. Test ESP8266 Connection with 5 Retries
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);

  if (ESP_Init())
  {
      ssd1306_WriteString("ESP8266 OK", Font_7x10, White);
      ssd1306_SetCursor(0, 12);
      ssd1306_WriteString("Connecting WiFi...", Font_7x10, White);
      ssd1306_UpdateScreen();

      // Connect to WiFi
      ESP_ConnectWiFi("YOUR_WIFI_NAME", "YOUR_WIFI_PASSWORD");
      ssd1306_SetCursor(0, 24);
      ssd1306_WriteString("WiFi Connected!", Font_7x10, White);
      ssd1306_UpdateScreen();
      HAL_Delay(2000);
  }
  else
  {
      ssd1306_WriteString("ESP NOT FOUND", Font_7x10, White);
      ssd1306_UpdateScreen();
      HAL_Delay(2000);
  }

  // 5. Initialize BMP180 Sensor
  bmp180.oversampling_setting = standart;
  while (bmp180_init(&hi2c1, &bmp180) != 0)
  {
      ssd1306_Fill(Black);
      ssd1306_SetCursor(0, 0);
      ssd1306_WriteString("BMP180 Error", Font_7x10, White);
      ssd1306_UpdateScreen();
      HAL_Delay(500);
  }

  ssd1306_Fill(Black);
  ssd1306_SetCursor(10, 20);
  ssd1306_WriteString("System Ready", Font_7x10, White);
  ssd1306_UpdateScreen();
  HAL_Delay(1000);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t last_cloud_update = 0;

  while (1)
  {
      uint16_t mq135_raw = 0;
      uint16_t mq2_raw = 0;
      char buffer[32];

      // 1. Read BMP180 (Temperature & Pressure)
      bmp180_get_all(&bmp180);

      // 2. Read DHT11 (Temperature & Humidity)
      uint8_t dht_ok = DHT11_Read(&dht);

      // 3. Read Analog Gas Sensors via Correct Arduino Headers A0 & A1
      mq135_raw = (uint16_t)ADC_ReadChannel(ADC_CHANNEL_3);  // Arduino A0 (PA3)
      mq2_raw   = (uint16_t)ADC_ReadChannel(ADC_CHANNEL_10); // Arduino A1 (PC0)

      // 4. --- ALARM STATE MACHINE LOGIC ---
      uint8_t gas_detected = (mq135_raw > MQ135_THRESHOLD) || (mq2_raw > MQ2_THRESHOLD);

      if (gas_detected)
      {
          // Check if Mute Button (Header D5 / PE11) is pressed (Active LOW)
          if (HAL_GPIO_ReadPin(MUTE_BTN_PORT, MUTE_BTN_PIN) == GPIO_PIN_RESET)
          {
              alarm_state = ALARM_MUTED; // Silence Buzzer
          }
          else if (alarm_state != ALARM_MUTED)
          {
              alarm_state = ALARM_ACTIVE; // Active Alarm
          }

          // Output Control: Turn LED ON (D3 / PE13)
          HAL_GPIO_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, GPIO_PIN_SET);

          // Output Control: Buzzer State (D4 / PF14)
          if (alarm_state == ALARM_ACTIVE)
          {
              HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET); // Buzzer ON
          }
          else // ALARM_MUTED
          {
              HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET); // Buzzer OFF (Muted)
          }
      }
      else
      {
          // Gas Cleared -> Reset Alarm State
          alarm_state = ALARM_NORMAL;
          HAL_GPIO_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, GPIO_PIN_RESET); // LED OFF
          HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);       // Buzzer OFF
      }

      // 5. --- REFRESH OLED DISPLAY ---
      ssd1306_Fill(Black);

      // Row 0: BMP180 Temperature
      int temp_int = (int)bmp180.temperature;
      int temp_dec = (int)((bmp180.temperature - temp_int) * 10);
      if (temp_dec < 0) temp_dec = -temp_dec;
      sprintf(buffer, "T: %d.%d C", temp_int, temp_dec);
      ssd1306_SetCursor(0, 0);
      ssd1306_WriteString(buffer, Font_7x10, White);

      // Row 1: BMP180 Pressure
      sprintf(buffer, "P: %ld Pa", (long)bmp180.pressure);
      ssd1306_SetCursor(0, 12);
      ssd1306_WriteString(buffer, Font_7x10, White);

      // Row 2: DHT11 Data
      if (dht_ok)
          sprintf(buffer, "DHT T:%d H:%d%%", dht.Temperature, dht.Humidity);
      else
          sprintf(buffer, "DHT: Error");

      ssd1306_SetCursor(0, 24);
      ssd1306_WriteString(buffer, Font_7x10, White);

      // Row 3: Gas Alarm Status / Sensor Readings
      if (alarm_state == ALARM_ACTIVE)
      {
          sprintf(buffer, "!! GAS ALERT !!");
      }
      else if (alarm_state == ALARM_MUTED)
      {
          sprintf(buffer, "!! ALERT (MUTED) !");
      }
      else
      {
          sprintf(buffer, "135:%d MQ2:%d", mq135_raw, mq2_raw);
      }
      ssd1306_SetCursor(0, 36);
      ssd1306_WriteString(buffer, Font_7x10, White);

      ssd1306_UpdateScreen();

      // 6. --- UPLOAD TO THINGSPEAK CLOUD EVERY 15 SECONDS ---
      if (HAL_GetTick() - last_cloud_update > 15000)
      {
          last_cloud_update = HAL_GetTick();

          ESP_SendDataToCloud(THINGSPEAK_API_KEY,
                              bmp180.temperature,
                              bmp180.pressure,
                              dht.Humidity,
                              mq135_raw,
                              mq2_raw);
      }

      HAL_Delay(200);
  }
  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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

/**
  * @brief ADC1 Initialization Function
  */
static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  */
static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00303D5B;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM6 Initialization Function
  */
static void MX_TIM6_Init(void)
{
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 15; // 16MHz HSI / (15+1) = 1MHz -> 1 tick = 1 microsecond
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 65535;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART3 Initialization Function
  */
static void MX_USART3_UART_Init(void)
{
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Enable Clocks for GPIO Ports A, B, C, E, F */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();

  /* Configure PE0: DHT11 Data Input */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* Configure PE13 (LED on D3): Output */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* Configure PF14 (Buzzer on D4): Output */
  GPIO_InitStruct.Pin = GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /* Configure PE11 (Mute Button on D5): Input with Internal Pull-Up */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* Ensure LED & Buzzer start in OFF state */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_13, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_14, GPIO_PIN_RESET);
}

/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  HAL_MPU_Disable();

  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
