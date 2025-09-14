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
#include "cmsis_os.h"
#include "ICM42688.h"
#include "BMP388.h"
#include "BMM150.h"
#include "GPS.h"
#include "ekf2.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
imuSample imu_data_main{};
gps_message gps_msg1{};
magSample mag_data1{};
vehicle_air_data_s air_data1{};

struct State {
    Quatf q;   // orientation
    Vector3f v;     // velocity (NED)
    Vector3f p;     // position (NED)
};
State _State;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart4;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for EKF */
osThreadId_t EKFHandle;
const osThreadAttr_t EKF_attributes = {
  .name = "EKF",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for myTask03 */
osThreadId_t myTask03Handle;
const osThreadAttr_t myTask03_attributes = {
  .name = "myTask03",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};

osSemaphoreId_t calibIMUDoneHandle;
const osSemaphoreAttr_t calibIMUDone_attributes = {
  .name = "calibIMUDone"
};
/* USER CODE BEGIN PV */
volatile uint32_t cnt[10];
volatile int i;
volatile int check;
int16_t ax, ay, az;
float ax1,ay1,az1;
float pressure, temperature;
float pressure1, temperature1;
uint8_t check_BMP;
float check_calib[14];
uint32_t raw_temp, raw_press;
int16_t x,y,z;
double latitude;
double longitude;
float altitude;
int16_t add;
uint8_t data[6];


char uart_buf1[128];
int len1;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_UART4_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);

/* USER CODE BEGIN PFP */
static GPS_M8N gps1(&huart4);
uint8_t gps_rx_byte;



void ubx_checksum(uint8_t *data, uint16_t len, uint8_t *ck_a, uint8_t *ck_b) {
    *ck_a = 0;
    *ck_b = 0;
    for (uint16_t i = 0; i < len; i++) {
        *ck_a += data[i];
        *ck_b += *ck_a;
    }
}

#define UBX_SYNC1 0xB5
#define UBX_SYNC2 0x62

// msgClass, msgID: ID của message (ví dụ 0x01 0x02 = NAV-POSLLH)
// enable: 0 = tắt, 1 = bật (trên UART1)
void gps_set_msg(uint8_t msgClass, uint8_t msgID, uint8_t enable) {
    uint8_t buf[16];
    uint8_t ck_a, ck_b;

    // Header
    buf[0] = UBX_SYNC1;
    buf[1] = UBX_SYNC2;
    buf[2] = 0x06;   // CFG
    buf[3] = 0x01;   // MSG
    buf[4] = 0x08;   // LEN LSB = 8 (payload)
    buf[5] = 0x00;   // LEN MSB

    // Payload
    buf[6] = msgClass;
    buf[7] = msgID;
    buf[8] = 0;         // I2C
    buf[9] = enable;    // UART1
    buf[10] = 0;        // UART2
    buf[11] = 0;        // USB
    buf[12] = 0;        // SPI
    buf[13] = 0;        // reserved

    // Checksum
    ubx_checksum(&buf[2], 12, &ck_a, &ck_b);
    buf[14] = ck_a;
    buf[15] = ck_b;

    // Gửi qua UART
    HAL_UART_Transmit(&huart4, buf, 16, HAL_MAX_DELAY);
}




extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == UART4) {
        gps1.pushByte(gps_rx_byte);
//        parse_ubx(gps_rx_byte);
        HAL_UART_Receive_IT(&huart4, &gps_rx_byte, 1);
    }
}

typedef struct {
    float mag_x_G;
    float mag_y_G;
    float mag_z_G;
} ist8310_data_t;

ist8310_data_t ist8310_1;

#define IST8310_DATA_REG    0x03          // thanh ghi bắt đầu dữ liệu
#define IST8310_SCALE       0.3f          // µT per LSB

void ist8310_read_data(ist8310_data_t *out)
{
    uint8_t raw[6];
    if (HAL_I2C_Mem_Read(&hi2c1, 0x0e<<1,
                         IST8310_DATA_REG, I2C_MEMADD_SIZE_8BIT,
                         raw, 6, HAL_MAX_DELAY) == HAL_OK) {

        // Ghép byte: LSB trước, MSB sau
        int16_t raw_x = (int16_t)((raw[1] << 8) | raw[0]);
        int16_t raw_y = (int16_t)((raw[3] << 8) | raw[2]);
        int16_t raw_z = (int16_t)((raw[5] << 8) | raw[4]);

        // Scale sang µT
        out->mag_x_G = raw_x ;
        out->mag_y_G = raw_y ;
        out->mag_z_G = raw_z ;
//         1320
    }

}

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

/* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_UART4_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // Bật truy cập DWT
  DWT->CYCCNT = 0;                                 // Reset counter
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
//  if(HAL_I2C_IsDeviceReady(&hi2c1, 0xE<<1, 10, 1) == HAL_OK){
//	  HAL_Delay(10);
//	  uint8_t active = 0x01;
//	  HAL_I2C_Mem_Write(&hi2c1, 0xE<<1, 0x0A, 1, &active, 1, 100);
//	  HAL_I2C_Mem_Write(&hi2c1, 0xE<<1, 0x0E, 1, data, 6, 100);
//  }
  gps_set_msg(0x01, 0x07, 1);
//  HAL_Delay(100);
//  gps_set_msg(0xF0, 0x00, 0);
//  gps_set_msg(0xF0, 0x01, 0);
//  gps_set_msg(0xF0, 0x02, 0);
//  gps_set_msg(0xF0, 0x03, 0);
//  gps_set_msg(0xF0, 0x04, 0);
//  gps_set_msg(0xF0, 0x05, 0);
  HAL_UART_Receive_IT(&huart4, &gps_rx_byte, 1);




  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
//  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of EKF */
  EKFHandle = osThreadNew(StartTask02, NULL, &EKF_attributes);

  /* creation of myTask03 */
//  myTask03Handle = osThreadNew(StartTask03, NULL, &myTask03_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Macro to configure the PLL clock source
  */
  __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSE);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 2;
  RCC_OscInitStruct.PLL.PLLN = 240;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SPI1|RCC_PERIPHCLK_UART4;
  PeriphClkInitStruct.PLL2.PLL2M = 2;
  PeriphClkInitStruct.PLL2.PLL2N = 80;
  PeriphClkInitStruct.PLL2.PLL2P = 16;
  PeriphClkInitStruct.PLL2.PLL2Q = 16;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL2;
  PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10707DBC;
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

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 0x0;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi1.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi1.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi1.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi1.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi1.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(IMU_CS1_GPIO_Port, IMU_CS1_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin : IMU_CS1_Pin */
  GPIO_InitStruct.Pin = IMU_CS1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(IMU_CS1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PD11 PD12 PD13 */
  GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */
volatile uint32_t last_dwt = 0;
volatile uint64_t dwt_overflow = 0;

uint64_t micros(void) {
    static uint32_t last = 0;
    uint32_t curr = DWT->CYCCNT;

    if (curr < last) {
        // Tràn (overflow)
        dwt_overflow++;
    }
    last = curr;

    uint64_t total_cycles = ((uint64_t)dwt_overflow << 32) | curr;
    return total_cycles / (SystemCoreClock / 1000000);
}


//BMP388 	bmp1(&hi2c1, 0x77);
//BMM150	bmm1(&hi2c1, 0x10);
//float pressure_hpa = 0, temp_c = 0;
//void process_barodata(void){
//	int16_t x,y,z;
////	data=bmp1.read8(0x03);
//  	bmp1.readSensor(pressure_hpa, temp_c);
//      uint64_t now = micros();
//
//      air_data1.timestamp = now;
//      air_data1.timestamp_sample = now;  // ví dụ
////      last = now;
//      air_data1.baro_device_id =1;
//      air_data1.baro_pressure_pa = pressure_hpa * 100.0f;
//      air_data1.ambient_temperature = temp_c;
//
//      // Công thức độ cao tiêu chuẩn ISA
//      air_data1.baro_alt_meter = 44330.0f * (1.0f - powf(air_data1.baro_pressure_pa / 101325.0f, 0.1903f));
//
//      // Công thức mật độ không khí
//      const float R_air = 287.05f;
//      float temp_K = temp_c + 273.15f;
//      air_data1.rho = air_data1.baro_pressure_pa / (R_air * temp_K);
//
//      air_data1.temperature_source = 0;
//      air_data1.calibration_count = 0;
//}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the EKF thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
EKF2 _ekf2;
static ICM42688 imu1(&hspi1,GPIOD,GPIO_PIN_12);
Vector3f accel,accel1;
Vector3f gyro, gyro1;
void StartTask02(void *argument)
{
	  int16_t ax_raw, ay_raw, az_raw;
	  int16_t gx_raw, gy_raw, gz_raw;
	  float dt;
	  uint64_t now_tick;


	  Vector3f last_accel(0.0f, 0.0f, -9.80665f);
	  float alpha = 0.03f;
	  constexpr float GYRO_SCALE = (3.14159265359f / 180.0f) / 16.4f;  // rad/s
	  constexpr float ACCEL_SCALE = 9.80665f / 2048.0f;                // m/s²
	  const float ANGLE_THRESHOLD = 0.1f; // rad
	  imu1.writeRegister(0x4E,0xF);  // Bật Accel và Gyro
	  imu1.writeRegister(0x53, 0x15);
	  osDelay(1000);
	  imu1.calibrate(500);
	  uint64_t last_tick = micros();
	  const auto& calib = imu1.getCalibration();
//	  osSemaphoreRelease(calibIMUDoneHandle);

/* USER CODE BEGIN StartTask02 */
/* Infinite loop */
for(;;)
{
	  imu1.readAccel(ax_raw, ay_raw, az_raw);
	  imu1.readGyro(gx_raw, gy_raw, gz_raw);
	  accel1 = (Vector3f(ax_raw, ay_raw, az_raw) * ACCEL_SCALE) - calib.accel_offset;
//	  accel1 = (Vector3f(ax_raw, ay_raw, az_raw) * ACCEL_SCALE);



	  accel = Vector3f(-accel1(0),accel1(1),-accel1(2));
	  gyro1  = (Vector3f(gx_raw, gy_raw, gz_raw) * GYRO_SCALE) - calib.gyro_offset;
	  gyro = Vector3f(gyro1(0),-gyro1(1),-gyro1(2));
	  now_tick = micros();
	  dt = (now_tick - last_tick) / 1000000.0f;
	  last_tick = now_tick;
	  imu_data_main.time_us = now_tick;
	  imu_data_main.delta_vel = accel * dt;
	  imu_data_main.delta_ang = gyro * dt;

	  imu_data_main.delta_vel_dt = dt;
	  imu_data_main.delta_ang_dt = dt;
	  imu_data_main.delta_vel_clipping[0] = (ax_raw >= 32760 || ax_raw <= -32760);
	  imu_data_main.delta_vel_clipping[1] = (ay_raw >= 32760 || ay_raw <= -32760);
	  imu_data_main.delta_vel_clipping[2] = (az_raw >= 32760 || az_raw <= -32760);
//	  process_barodata();
	    gps_msg1.time_usec = micros();
//	    gps_msg1.lat = static_cast<int32_t>(gps1.getLatitude() * 1e7);
//	    gps_msg1.lon = static_cast<int32_t>(gps1.getLongitude() * 1e7);
//	    gps_msg1.alt = static_cast<int32_t>(gps1.getAltitude() * 1000);

	    gps_msg1.lat = 21.0278000;
	    gps_msg1.lon = 105.8342000;
	    gps_msg1.alt = 0;

	    gps_msg1.eph = 1.5f;
	    gps_msg1.epv = 2.5f;
	    gps_msg1.sacc = 0.5f;
//
	    gps_msg1.fix_type = 3;

	    gps_msg1.vel_ned = Vector3f(0.0f, 0.0f, 0.0f);
	    gps_msg1.vel_ned_valid = true;
	    gps_msg1.yaw = NAN;
	    gps_msg1.yaw_offset = NAN;
      _ekf2.Run();
      osDelay(2);
}
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
	  ist8310_read_data(&ist8310_1);
	  mag_data1.mag = Vector3f(ist8310_1.mag_x_G,ist8310_1.mag_y_G,ist8310_1.mag_z_G);
	  mag_data1.time_us=micros();
    osDelay(200);
  }
  /* USER CODE END StartTask03 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
