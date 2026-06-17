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
#ifndef SM16703P_MAX_SEGMENTS
#define SM16703P_MAX_SEGMENTS       256
#endif

#ifndef SM16703P_MAX_GROUPS
#define SM16703P_MAX_GROUPS         16
#endif

/*==============================================================================
 * Type Definitions
 *============================================================================*/
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} SM16703P_Color_t;

typedef enum {
    SM16703P_COLOR_BLACK = 0,
    SM16703P_COLOR_RED,
    SM16703P_COLOR_GREEN,
    SM16703P_COLOR_BLUE,
    SM16703P_COLOR_YELLOW,
    SM16703P_COLOR_CYAN,
    SM16703P_COLOR_MAGENTA,
    SM16703P_COLOR_WHITE,
    SM16703P_COLOR_ORANGE,
    SM16703P_COLOR_PURPLE,


    SM16703P_COLOR_RAINBOW_RED,      /* Красный */
    SM16703P_COLOR_RAINBOW_ORANGE,   /* Оранжевый */
    SM16703P_COLOR_RAINBOW_YELLOW,   /* Жёлтый */
    SM16703P_COLOR_RAINBOW_GREEN,    /* Зелёный */
    SM16703P_COLOR_RAINBOW_BLUE,     /* Голубой */
    SM16703P_COLOR_RAINBOW_INDIGO,   /* Синий */
    SM16703P_COLOR_RAINBOW_VIOLET,   /* Фиолетовый */

    SM16703P_COLOR_CUSTOM
} SM16703P_PresetColor_t;

typedef struct {
    uint16_t            segment_count;
    uint8_t             brightness;
    SM16703P_Color_t    *segment_colors;
    volatile bool       transfer_complete;
    bool                auto_refresh;
    uint32_t            refresh_rate_ms;

    /* Group management */
    uint16_t            group_members[SM16703P_MAX_GROUPS][SM16703P_MAX_SEGMENTS];
    uint16_t            group_sizes[SM16703P_MAX_GROUPS];
    SM16703P_Color_t    group_colors[SM16703P_MAX_GROUPS];
    bool                group_enabled[SM16703P_MAX_GROUPS];
} SM16703P_Handle_t;

/*==============================================================================
 * Initialization & Core Functions
 *============================================================================*/
bool SM16703P_Init(SM16703P_Handle_t *dev, uint16_t segments);
void SM16703P_Deinit(SM16703P_Handle_t *dev);
void SM16703P_Update(SM16703P_Handle_t *dev);
void SM16703P_SetBrightness(SM16703P_Handle_t *dev, uint8_t brightness);

/*==============================================================================
 * Segment Control Functions
 *============================================================================*/
bool SM16703P_SetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t color);
bool SM16703P_SetSegmentRGB(SM16703P_Handle_t *dev, uint16_t segment, uint8_t red, uint8_t green, uint8_t blue);
bool SM16703P_SetSegmentPreset(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_PresetColor_t preset);
bool SM16703P_GetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t *color);
void SM16703P_SetSegmentsColor(SM16703P_Handle_t *dev, uint16_t *segments, uint16_t count, SM16703P_Color_t color);

/*==============================================================================
 * Group Management Functions
 *============================================================================*/
bool SM16703P_CreateGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t *segments, uint16_t count);
bool SM16703P_AddToGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment);
bool SM16703P_RemoveFromGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment);
bool SM16703P_SetGroupColor(SM16703P_Handle_t *dev, uint8_t group_id, SM16703P_Color_t color);
void SM16703P_EnableGroup(SM16703P_Handle_t *dev, uint8_t group_id, bool enable);
uint16_t SM16703P_GetGroupSize(SM16703P_Handle_t *dev, uint8_t group_id);

/*==============================================================================
 * Effect Functions
 *============================================================================*/
void SM16703P_FillAll(SM16703P_Handle_t *dev, SM16703P_Color_t color);
void SM16703P_ClearAll(SM16703P_Handle_t *dev);
void SM16703P_EffectRainbow(SM16703P_Handle_t *dev, uint8_t offset);
void SM16703P_EffectChase(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint16_t position, uint8_t tail_len);
void SM16703P_EffectBreath(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint8_t intensity);
void SM16703P_Effect_Meteor(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint16_t position, uint8_t tail_len, uint8_t fade);
void SM16703P_Effect_Fire(SM16703P_Handle_t *dev, uint8_t intensity);
void SM16703P_Effect_Police(SM16703P_Handle_t *dev, uint16_t position);
void SM16703P_Effect_Twinkle(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint8_t density, uint8_t speed);
void SM16703P_Effect_Wave(SM16703P_Handle_t *dev, SM16703P_Color_t color1, SM16703P_Color_t color2, uint8_t position, uint8_t width);

/*==============================================================================
 * Utility Functions
 *============================================================================*/
void SM16703P_HSVtoRGB(uint16_t hue, uint8_t saturation, uint8_t value, SM16703P_Color_t *color);
SM16703P_Color_t SM16703P_GetPresetColor(SM16703P_PresetColor_t preset);
void SM16703P_InterpolateColor(SM16703P_Color_t color1, SM16703P_Color_t color2, uint8_t progress, SM16703P_Color_t *result);

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_H */
