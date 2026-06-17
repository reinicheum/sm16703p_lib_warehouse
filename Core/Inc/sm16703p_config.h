#ifndef SM16703P_CONFIG_H
#define SM16703P_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Configuration Constants
 *============================================================================*/
// #define SM16703P_MAX_SEGMENTS      512    // Увеличено для 300 LED
#define SM16703P_MAX_GROUPS        16
/*==============================================================================
 * Timer & DMA Configuration (match your CubeMX settings)
 *============================================================================*/
#define SM16703P_TIM_NUM           2
#define SM16703P_TIM_CH            TIM_CHANNEL_2
#define SM16703P_DMA_HANDLE        hdma_tim2_ch2

/*==============================================================================
 * Timing for WS2815 (NZR protocol)
 * Согласно даташиту WS2815:
 * - T0H = 220-380 нс (используем 350 нс)
 * - T1H = 580-1600 нс (используем 700 нс)
 * - Период = 1.25 мкс (800 кГц)
 * - RESET = >280 мкс
 *============================================================================*/
#define SM16703P_T0H_NS            400      // 0.35 us (для бита 0)
#define SM16703P_T1H_NS            800      // 0.70 us (для бита 1)
#define SM16703P_PERIOD_NS         1250     // 1.25 us -> 800 kHz
#define SM16703P_RESET_US          300      // >280 us (берём с запасом)

/*==============================================================================
 * General Behaviour
 *============================================================================*/
#define SM16703P_DEFAULT_BRIGHTNESS 255
#define SM16703P_AUTO_REFRESH_ENABLE 1
#define SM16703P_REFRESH_RATE_MS    50

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_CONFIG_H */
