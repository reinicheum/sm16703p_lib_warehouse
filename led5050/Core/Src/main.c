/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Random segment highlight demo for SM16703P
  ******************************************************************************
  */
#include "main.h"
#include "sm16703p.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_tx;
SM16703P_Handle_t leds;

#define SEGMENTS_TOTAL             20
#define RANDOM_INTERVAL_MIN_MS     1000
#define RANDOM_INTERVAL_MAX_MS     2000
#define HIGHLIGHT_DURATION_MS      800

static uint16_t current_highlight = 0xFFFF;
static uint32_t highlight_start_time = 0;
static uint32_t next_random_time = 0;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_SPI1_Init(void);

void TurnOffAllSegments(void);
void HighlightSegment(uint16_t segment, SM16703P_Color_t color);
void ClearHighlight(void);
SM16703P_Color_t RandomColor(void);
uint8_t RandomByte(void);
uint16_t RandomSegment(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_SPI1_Init();

    SM16703P_Init(&leds, &hspi1, SEGMENTS_TOTAL);
    SM16703P_SetBrightness(&leds, 200);
    TurnOffAllSegments();

    srand(HAL_GetTick());
    next_random_time = HAL_GetTick() + (rand() % (RANDOM_INTERVAL_MAX_MS - RANDOM_INTERVAL_MIN_MS) + RANDOM_INTERVAL_MIN_MS);

    while (1)
    {
        uint32_t now = HAL_GetTick();

        if (current_highlight != 0xFFFF && (now - highlight_start_time >= HIGHLIGHT_DURATION_MS)) {
            ClearHighlight();
        }

        if (now >= next_random_time) {
            uint16_t segment = RandomSegment();
            SM16703P_Color_t color = RandomColor();
            HighlightSegment(segment, color);

            uint32_t delay = rand() % (RANDOM_INTERVAL_MAX_MS - RANDOM_INTERVAL_MIN_MS) + RANDOM_INTERVAL_MIN_MS;
            next_random_time = now + delay;
        }

        HAL_Delay(20);
    }
}

void TurnOffAllSegments(void)
{
    for (int i = 0; i < SEGMENTS_TOTAL; i++) {
        SM16703P_SetSegmentRGB(&leds, i, 0, 0, 0);
    }
    SM16703P_Update(&leds);
}

void HighlightSegment(uint16_t segment, SM16703P_Color_t color)
{
    if (segment >= SEGMENTS_TOTAL) return;
    current_highlight = segment;
    highlight_start_time = HAL_GetTick();

    for (int i = 0; i < SEGMENTS_TOTAL; i++) {
        SM16703P_SetSegmentRGB(&leds, i, 0, 0, 0);
    }
    SM16703P_SetSegmentColor(&leds, segment, color);
    SM16703P_Update(&leds);
}

void ClearHighlight(void)
{
    if (current_highlight == 0xFFFF) return;
    for (int i = 0; i < SEGMENTS_TOTAL; i++) {
        SM16703P_SetSegmentRGB(&leds, i, 0, 0, 0);
    }
    SM16703P_Update(&leds);
    current_highlight = 0xFFFF;
}

SM16703P_Color_t RandomColor(void)
{
    SM16703P_Color_t color;
    do {
        color.red = RandomByte();
        color.green = RandomByte();
        color.blue = RandomByte();
    } while ((color.red < 80 && color.green < 80 && color.blue < 80) ||
             (color.red < 50 && color.green < 50 && color.blue < 50));
    return color;
}

uint8_t RandomByte(void)
{
    static uint32_t seed = 0x12345678;
    seed = seed * 1103515245 + 12345;
    return (seed >> 16) & 0xFF;
}

uint16_t RandomSegment(void)
{
    return rand() % SEGMENTS_TOTAL;
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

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
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                 | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4);
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
}

static void MX_DMA_Init(void)
{
    __HAL_RCC_DMAMUX1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
    HAL_NVIC_SetPriority(DMAMUX_OVR_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMAMUX_OVR_IRQn);
}

static void MX_SPI1_Init(void)
{
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7;
    hspi1.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
    HAL_SPI_Init(&hspi1);
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1) {
        leds.transfer_complete = true;
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
