#ifndef SM16703P_CONFIG_H
#define SM16703P_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Hardware Configuration
 *============================================================================*/
#define SM16703P_MAX_SEGMENTS      256
#define SM16703P_MAX_GROUPS        16

/*==============================================================================
 * Timing Configuration
 *============================================================================*/
#define SM16703P_SPI_PRESCALER     SPI_BAUDRATEPRESCALER_16
#define SM16703P_RESET_US          100
#define SM16703P_DEFAULT_BRIGHTNESS 255
#define SM16703P_AUTO_REFRESH_ENABLE 1
#define SM16703P_REFRESH_RATE_MS   50

/*==============================================================================
 * SPI Encoding Patterns (DO NOT MODIFY)
 *============================================================================*/
#define SM16703P_ENCODE_0_BYTE1    0xE0
#define SM16703P_ENCODE_0_BYTE2    0x00
#define SM16703P_ENCODE_1_BYTE1    0xFE
#define SM16703P_ENCODE_1_BYTE2    0x00

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_CONFIG_H */
