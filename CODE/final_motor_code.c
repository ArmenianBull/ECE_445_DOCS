/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file : main.c
* @brief : Main program body
******************************************************************************
*/
/* USER CODE END Header */

#include "main.h"

/* USER CODE BEGIN Includes */
#include "motor.h"
/* USER CODE END Includes */

TIM_HandleTypeDef htim1;
UART_HandleTypeDef huart5;

/* USER CODE BEGIN PD */
#define PICTURES_PER_INCH 16UL
#define EVENTS_PER_ROTATION 8652UL
#define EVENTS_PER_INCH 4590UL
#define EVENTS_PER_PICTURE (EVENTS_PER_INCH / PICTURES_PER_INCH)

#define SCAN_SPEED 80
#define SCAN_INCHES 35UL

#define START_DEBOUNCE_MS 20UL
#define STOP_WAIT_MS 1500UL

#define ENCODER_STALL_MS 750UL
#define MAX_FORWARD_MS 110000UL
#define MAX_REVERSE_MS 110000UL
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile uint32_t enc_count = 0;
volatile uint8_t taking_pictures = 0;
/* USER CODE END PV */

void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_UART5_Init(void);

/* USER CODE BEGIN PFP */
static uint32_t go_forward(uint32_t events);
static uint32_t go_reverse(uint32_t events);
static uint8_t start_signal_is_high(void);
static void wait_for_start_pulse(void);
static void wait_for_start_release(void);
static void wait_until_count_or_stall_or_timeout(uint32_t events, uint32_t max_ms);
/* USER CODE END PFP */

int main(void)
{
MPU_Config();

SCB_EnableICache();
SCB_EnableDCache();

HAL_Init();
SystemClock_Config();

MX_GPIO_Init();
MX_TIM1_Init();
MX_UART5_Init();

motor_init();

while (1)
{
wait_for_start_pulse();

taking_pictures = 1;

uint32_t forward_events = go_forward(SCAN_INCHES * EVENTS_PER_INCH);

taking_pictures = 0;
HAL_GPIO_WritePin(Hardware_Trigger_GPIO_Port, Hardware_Trigger_Pin, GPIO_PIN_RESET);

HAL_Delay(STOP_WAIT_MS);

go_reverse(forward_events);

motor_stop();
HAL_GPIO_WritePin(Hardware_Trigger_GPIO_Port, Hardware_Trigger_Pin, GPIO_PIN_RESET);

wait_for_start_release();
}
}

/* USER CODE BEGIN 0 */

static uint8_t start_signal_is_high(void)
{
if (HAL_GPIO_ReadPin(PI_INPUT_GPIO_Port, PI_INPUT_Pin) == GPIO_PIN_SET)
{
return 1;
}

if (HAL_GPIO_ReadPin(Start_GPIO_Port, Start_Pin) == GPIO_PIN_SET)
{
return 1;
}

return 0;
}

static void wait_for_start_pulse(void)
{
while (!start_signal_is_high())
{
}

HAL_Delay(START_DEBOUNCE_MS);

while (!start_signal_is_high())
{
}
}

static void wait_for_start_release(void)
{
while (start_signal_is_high())
{
}

HAL_Delay(START_DEBOUNCE_MS);
}

static void wait_until_count_or_stall_or_timeout(uint32_t events, uint32_t max_ms)
{
uint32_t start_time = HAL_GetTick();
uint32_t last_count = enc_count;
uint32_t last_change_time = HAL_GetTick();

while (enc_count < events)
{
uint32_t now = HAL_GetTick();
uint32_t now_count = enc_count;

if (now_count != last_count)
{
last_count = now_count;
last_change_time = now;
}

if ((now - last_change_time) > ENCODER_STALL_MS)
{
break;
}

if ((now - start_time) > max_ms)
{
break;
}
}
}

static uint32_t go_forward(uint32_t events)
{
HAL_NVIC_DisableIRQ(EXTI12_IRQn);
enc_count = 0;
__HAL_GPIO_EXTI_CLEAR_IT(ENC_Pin);
HAL_NVIC_EnableIRQ(EXTI12_IRQn);

/* physical forward on your setup */
motor_reverse(SCAN_SPEED);

wait_until_count_or_stall_or_timeout(events, MAX_FORWARD_MS);

motor_stop();
return enc_count;
}

static uint32_t go_reverse(uint32_t events)
{
HAL_NVIC_DisableIRQ(EXTI12_IRQn);
enc_count = 0;
__HAL_GPIO_EXTI_CLEAR_IT(ENC_Pin);
HAL_NVIC_EnableIRQ(EXTI12_IRQn);

/* physical reverse on your setup */
motor_forward(SCAN_SPEED);

wait_until_count_or_stall_or_timeout(events, MAX_REVERSE_MS);

motor_stop();
return enc_count;
}

/* USER CODE END 0 */

void SystemClock_Config(void)
{
RCC_OscInitTypeDef RCC_OscInitStruct = {0};
RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
{
Error_Handler();
}

HAL_PWR_EnableBkUpAccess();

RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
RCC_OscInitStruct.HSIState = RCC_HSI_ON;
RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;

RCC_OscInitStruct.PLL1.PLLState = RCC_PLL_NONE;

RCC_OscInitStruct.PLL2.PLLState = RCC_PLL_ON;
RCC_OscInitStruct.PLL2.PLLSource = RCC_PLLSOURCE_HSI;
RCC_OscInitStruct.PLL2.PLLM = 32;
RCC_OscInitStruct.PLL2.PLLN = 200;
RCC_OscInitStruct.PLL2.PLLP = 2;
RCC_OscInitStruct.PLL2.PLLQ = 2;
RCC_OscInitStruct.PLL2.PLLR = 2;
RCC_OscInitStruct.PLL2.PLLS = 2;
RCC_OscInitStruct.PLL2.PLLT = 2;
RCC_OscInitStruct.PLL2.PLLFractional = 0;

RCC_OscInitStruct.PLL3.PLLState = RCC_PLL_NONE;

if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
{
Error_Handler();
}

RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK |
RCC_CLOCKTYPE_SYSCLK |
RCC_CLOCKTYPE_PCLK1 |
RCC_CLOCKTYPE_PCLK2 |
RCC_CLOCKTYPE_PCLK4 |
RCC_CLOCKTYPE_PCLK5;

RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;
RCC_ClkInitStruct.APB5CLKDivider = RCC_APB5_DIV1;

if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
{
Error_Handler();
}
}

static void MX_TIM1_Init(void)
{
TIM_ClockConfigTypeDef sClockSourceConfig = {0};
TIM_MasterConfigTypeDef sMasterConfig = {0};
TIM_OC_InitTypeDef sConfigOC = {0};
TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

htim1.Instance = TIM1;
htim1.Init.Prescaler = 0;
htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
htim1.Init.Period = 65535;
htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
htim1.Init.RepetitionCounter = 0;
htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
{
Error_Handler();
}

sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;

if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
{
Error_Handler();
}

if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
{
Error_Handler();
}

sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;

if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
{
Error_Handler();
}

sConfigOC.OCMode = TIM_OCMODE_PWM1;
sConfigOC.Pulse = 0;
sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;

if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
{
Error_Handler();
}

sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
sBreakDeadTimeConfig.DeadTime = 0;
sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
sBreakDeadTimeConfig.BreakFilter = 0;
sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
sBreakDeadTimeConfig.Break2Filter = 0;
sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;

if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
{
Error_Handler();
}

HAL_TIM_MspPostInit(&htim1);
}

static void MX_UART5_Init(void)
{
huart5.Instance = UART5;
huart5.Init.BaudRate = 115200;
huart5.Init.WordLength = UART_WORDLENGTH_8B;
huart5.Init.StopBits = UART_STOPBITS_1;
huart5.Init.Parity = UART_PARITY_NONE;
huart5.Init.Mode = UART_MODE_TX_RX;
huart5.Init.HwFlowCtl = UART_HWCONTROL_NONE;
huart5.Init.OverSampling = UART_OVERSAMPLING_16;
huart5.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
huart5.Init.ClockPrescaler = UART_PRESCALER_DIV1;
huart5.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

if (HAL_UART_Init(&huart5) != HAL_OK)
{
Error_Handler();
}

if (HAL_UARTEx_SetTxFifoThreshold(&huart5, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
{
Error_Handler();
}

if (HAL_UARTEx_SetRxFifoThreshold(&huart5, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
{
Error_Handler();
}

if (HAL_UARTEx_DisableFifoMode(&huart5) != HAL_OK)
{
Error_Handler();
}
}

static void MX_GPIO_Init(void)
{
GPIO_InitTypeDef GPIO_InitStruct = {0};

__HAL_RCC_GPIOC_CLK_ENABLE();
__HAL_RCC_GPIOA_CLK_ENABLE();
__HAL_RCC_GPIOB_CLK_ENABLE();

HAL_GPIO_WritePin(GPIOB, LED_Pin | Hardware_Trigger_Pin, GPIO_PIN_RESET);
HAL_GPIO_WritePin(GPIOA, DIR1_Pin | DIR2_Pin, GPIO_PIN_RESET);

GPIO_InitStruct.Pin = CD_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(CD_GPIO_Port, &GPIO_InitStruct);

GPIO_InitStruct.Pin = LED_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

GPIO_InitStruct.Pin = DIR1_Pin | DIR2_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

GPIO_InitStruct.Pin = Start_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_PULLDOWN;
HAL_GPIO_Init(Start_GPIO_Port, &GPIO_InitStruct);

GPIO_InitStruct.Pin = Hardware_Trigger_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
HAL_GPIO_Init(Hardware_Trigger_GPIO_Port, &GPIO_InitStruct);

GPIO_InitStruct.Pin = ENC_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
GPIO_InitStruct.Pull = GPIO_PULLDOWN;
HAL_GPIO_Init(ENC_GPIO_Port, &GPIO_InitStruct);

HAL_NVIC_SetPriority(EXTI12_IRQn, 1, 0);
HAL_NVIC_EnableIRQ(EXTI12_IRQn);

GPIO_InitStruct.Pin = PI_INPUT_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_PULLDOWN;
HAL_GPIO_Init(PI_INPUT_GPIO_Port, &GPIO_InitStruct);
}

void EXTI12_IRQHandler(void)
{
HAL_GPIO_EXTI_IRQHandler(ENC_Pin);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
if (GPIO_Pin == ENC_Pin)
{
if (taking_pictures && ((enc_count % EVENTS_PER_PICTURE) < 10U))
{
HAL_GPIO_WritePin(Hardware_Trigger_GPIO_Port, Hardware_Trigger_Pin, GPIO_PIN_SET);
}
else
{
HAL_GPIO_WritePin(Hardware_Trigger_GPIO_Port, Hardware_Trigger_Pin, GPIO_PIN_RESET);
}

enc_count++;
}
}

static void MPU_Config(void)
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
#endif