/**
 * @file sm16703p.h
 * @brief Professional LED Driver Library for SM16703P
 * @author Senior Embedded Engineer
 * @version 2.0.0
 *
 * @details High-performance driver for SM16703P LED strips with segment control.
 *          Supports individual segment color control, grouping, and various effects.
 */

#ifndef SM16703P_H
#define SM16703P_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32g4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Configuration Constants
 *============================================================================*/

/** Maximum number of LED segments supported */
#ifndef SM16703P_MAX_SEGMENTS
#define SM16703P_MAX_SEGMENTS       256
#endif

/** Maximum number of groups */
#ifndef SM16703P_MAX_GROUPS
#define SM16703P_MAX_GROUPS         16
#endif

/** SPI buffer size for DMA (auto-calculated) */
#define SM16703P_SPI_BUFFER_SIZE(segments) \
    ((segments) * 24 * 2 + 200)  /* 24 bits * 2 bytes per bit + reset */

/** Default brightness (0-255) */
#define SM16703P_DEFAULT_BRIGHTNESS 255

/*==============================================================================
 * Type Definitions
 *============================================================================*/

/**
 * @brief RGB color structure
 */
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} SM16703P_Color_t;

/**
 * @brief Predefined color constants
 */
typedef enum {
    SM16703P_COLOR_BLACK       = 0,
    SM16703P_COLOR_RED,
    SM16703P_COLOR_GREEN,
    SM16703P_COLOR_BLUE,
    SM16703P_COLOR_YELLOW,
    SM16703P_COLOR_CYAN,
    SM16703P_COLOR_MAGENTA,
    SM16703P_COLOR_WHITE,
    SM16703P_COLOR_ORANGE,
    SM16703P_COLOR_PURPLE,
    SM16703P_COLOR_CUSTOM
} SM16703P_PresetColor_t;

/**
 * @brief Driver state structure
 * @note All members are private. Use accessor functions.
 */
typedef struct {
    SPI_HandleTypeDef   *hspi;              /**< SPI handle */
    uint16_t            segment_count;      /**< Number of LED segments */
    uint8_t             brightness;         /**< Global brightness (0-255) */
    SM16703P_Color_t    *segment_colors;    /**< Color array for each segment */
    uint8_t             *dma_buffer;        /**< DMA transmission buffer */
    volatile bool       transfer_complete;  /**< DMA transfer status */
    bool                auto_refresh;       /**< Auto-refresh after changes */
    uint32_t            refresh_rate_ms;    /**< Auto-refresh rate */

    /* Group management */
    uint16_t            group_members[SM16703P_MAX_GROUPS][SM16703P_MAX_SEGMENTS];
    uint16_t            group_sizes[SM16703P_MAX_GROUPS];
    SM16703P_Color_t    group_colors[SM16703P_MAX_GROUPS];
    bool                group_enabled[SM16703P_MAX_GROUPS];
} SM16703P_Handle_t;

/*==============================================================================
 * Initialization & Core Functions
 *============================================================================*/

/**
 * @brief Initialize LED driver
 * @param dev       Pointer to driver handle
 * @param hspi      SPI handle for communication
 * @param segments  Number of LED segments (each SM16703P chip = 1 segment)
 * @return          true on success, false on failure
 */
bool SM16703P_Init(SM16703P_Handle_t *dev, SPI_HandleTypeDef *hspi, uint16_t segments);

/**
 * @brief Deinitialize driver and free resources
 * @param dev   Pointer to driver handle
 */
void SM16703P_Deinit(SM16703P_Handle_t *dev);

/**
 * @brief Update LED strip with current color data
 * @param dev   Pointer to driver handle
 */
void SM16703P_Update(SM16703P_Handle_t *dev);

/**
 * @brief Set global brightness (without modifying color data)
 * @param dev       Pointer to driver handle
 * @param brightness Brightness value (0-255)
 */
void SM16703P_SetBrightness(SM16703P_Handle_t *dev, uint8_t brightness);

/*==============================================================================
 * Segment Control Functions
 *============================================================================*/

/**
 * @brief Set color for a single segment
 * @param dev       Pointer to driver handle
 * @param segment   Segment index (0-based)
 * @param color     RGB color structure
 * @return          true if segment exists, false otherwise
 */
bool SM16703P_SetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t color);

/**
 * @brief Set color for a single segment using RGB components
 * @param dev       Pointer to driver handle
 * @param segment   Segment index (0-based)
 * @param red       Red component (0-255)
 * @param green     Green component (0-255)
 * @param blue      Blue component (0-255)
 * @return          true if segment exists, false otherwise
 */
bool SM16703P_SetSegmentRGB(SM16703P_Handle_t *dev, uint16_t segment, uint8_t red, uint8_t green, uint8_t blue);

/**
 * @brief Set color for a single segment using preset color
 * @param dev       Pointer to driver handle
 * @param segment   Segment index (0-based)
 * @param preset    Predefined color
 * @return          true if segment exists, false otherwise
 */
bool SM16703P_SetSegmentPreset(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_PresetColor_t preset);

/**
 * @brief Get current color of a segment
 * @param dev       Pointer to driver handle
 * @param segment   Segment index (0-based)
 * @param color     Output color structure
 * @return          true if segment exists, false otherwise
 */
bool SM16703P_GetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t *color);

/**
 * @brief Set multiple segments with the same color
 * @param dev       Pointer to driver handle
 * @param segments  Array of segment indices
 * @param count     Number of segments in array
 * @param color     RGB color to apply
 */
void SM16703P_SetSegmentsColor(SM16703P_Handle_t *dev, uint16_t *segments, uint16_t count, SM16703P_Color_t color);

/*==============================================================================
 * Group Management Functions
 *============================================================================*/

/**
 * @brief Create a group of segments
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID (0-15)
 * @param segments  Array of segment indices
 * @param count     Number of segments in array
 * @return          true on success, false if group_id invalid
 */
bool SM16703P_CreateGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t *segments, uint16_t count);

/**
 * @brief Add segment to existing group
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID
 * @param segment   Segment index to add
 * @return          true on success
 */
bool SM16703P_AddToGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment);

/**
 * @brief Remove segment from group
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID
 * @param segment   Segment index to remove
 * @return          true if segment was in group
 */
bool SM16703P_RemoveFromGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment);

/**
 * @brief Set color for entire group
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID
 * @param color     RGB color to apply
 * @return          true if group exists
 */
bool SM16703P_SetGroupColor(SM16703P_Handle_t *dev, uint8_t group_id, SM16703P_Color_t color);

/**
 * @brief Enable or disable group (disabled groups don't update)
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID
 * @param enable    true to enable, false to disable
 */
void SM16703P_EnableGroup(SM16703P_Handle_t *dev, uint8_t group_id, bool enable);

/**
 * @brief Get number of segments in group
 * @param dev       Pointer to driver handle
 * @param group_id  Group ID
 * @return          Segment count, 0 if group doesn't exist
 */
uint16_t SM16703P_GetGroupSize(SM16703P_Handle_t *dev, uint8_t group_id);

/*==============================================================================
 * Effect Functions
 *============================================================================*/

/**
 * @brief Fill all segments with same color
 * @param dev       Pointer to driver handle
 * @param color     RGB color to apply
 */
void SM16703P_FillAll(SM16703P_Handle_t *dev, SM16703P_Color_t color);

/**
 * @brief Clear all segments (turn off)
 * @param dev       Pointer to driver handle
 */
void SM16703P_ClearAll(SM16703P_Handle_t *dev);

/**
 * @brief Rainbow effect across segments
 * @param dev       Pointer to driver handle
 * @param offset    Phase offset (0-255)
 */
void SM16703P_EffectRainbow(SM16703P_Handle_t *dev, uint8_t offset);

/**
 * @brief Chase effect with single color
 * @param dev       Pointer to driver handle
 * @param color     Color to chase
 * @param position  Current chase position
 * @param tail_len  Length of trailing tail
 */
void SM16703P_EffectChase(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint16_t position, uint8_t tail_len);

/**
 * @brief Breath effect (pulse) for all segments
 * @param dev       Pointer to driver handle
 * @param color     Base color
 * @param intensity Current intensity (0-255)
 */
void SM16703P_EffectBreath(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint8_t intensity);

/*==============================================================================
 * Utility Functions
 *============================================================================*/

/**
 * @brief Convert HSV to RGB color
 * @param hue       Hue (0-359)
 * @param saturation Saturation (0-255)
 * @param value     Value/Brightness (0-255)
 * @param color     Output RGB color
 */
void SM16703P_HSVtoRGB(uint16_t hue, uint8_t saturation, uint8_t value, SM16703P_Color_t *color);

/**
 * @brief Get preset color value
 * @param preset    Preset color enumeration
 * @return          RGB color structure
 */
SM16703P_Color_t SM16703P_GetPresetColor(SM16703P_PresetColor_t preset);

/**
 * @brief Interpolate between two colors
 * @param color1    Start color
 * @param color2    End color
 * @param progress  Interpolation factor (0-255)
 * @param result    Output interpolated color
 */
void SM16703P_InterpolateColor(SM16703P_Color_t color1, SM16703P_Color_t color2, uint8_t progress, SM16703P_Color_t *result);

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_H */
