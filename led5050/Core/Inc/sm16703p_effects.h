/**
 * @file sm16703p_effects.h
 * @brief Built-in effects for SM16703P LED Driver
 * @version 2.0.0
 */

#ifndef SM16703P_EFFECTS_H
#define SM16703P_EFFECTS_H

#include "sm16703p.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Effect Types
 *============================================================================*/

/**
 * @brief Effect mode enumeration
 */
typedef enum {
    SM16703P_EFFECT_NONE = 0,
    SM16703P_EFFECT_STATIC,
    SM16703P_EFFECT_RAINBOW,
    SM16703P_EFFECT_RAINBOW_CYCLE,
    SM16703P_EFFECT_CHASE,
    SM16703P_EFFECT_CHASE_RAINBOW,
    SM16703P_EFFECT_BREATH,
    SM16703P_EFFECT_METEOR,
    SM16703P_EFFECT_FIRE,
    SM16703P_EFFECT_TWINKLE,
    SM16703P_EFFECT_WAVE,
    SM16703P_EFFECT_PULSE,
    SM16703P_EFFECT_GRADIENT,
    SM16703P_EFFECT_POLICE,
    SM16703P_EFFECT_TRAFFIC_LIGHT,
    SM16703P_EFFECT_CUSTOM
} SM16703P_EffectMode_t;

/**
 * @brief Effect parameter structure
 */
typedef struct {
    SM16703P_EffectMode_t mode;      /**< Current effect mode */
    uint16_t speed;                   /**< Effect speed (0-1000) */
    uint8_t intensity;                /**< Effect intensity (0-255) */
    SM16703P_Color_t color1;          /**< Primary color */
    SM16703P_Color_t color2;          /**< Secondary color (for dual-color effects) */
    uint16_t start_segment;           /**< Start segment for effects */
    uint16_t end_segment;             /**< End segment for effects */
    bool loop;                        /**< Loop effect */
    bool reverse;                     /**< Reverse direction */
} SM16703P_EffectParams_t;

/*==============================================================================
 * Effect Manager Functions
 *============================================================================*/

/**
 * @brief Initialize effect manager
 * @param dev       Pointer to driver handle
 * @param params    Effect parameters
 */
void SM16703P_Effects_Init(SM16703P_Handle_t *dev, SM16703P_EffectParams_t *params);

/**
 * @brief Run effect (call periodically)
 * @param dev       Pointer to driver handle
 * @param params    Effect parameters
 * @param elapsed_ms Time elapsed since last call in milliseconds
 * @return          true if effect updated LEDs
 */
bool SM16703P_Effects_Run(SM16703P_Handle_t *dev, SM16703P_EffectParams_t *params, uint32_t elapsed_ms);

/**
 * @brief Stop current effect and clear LEDs
 * @param dev       Pointer to driver handle
 */
void SM16703P_Effects_Stop(SM16703P_Handle_t *dev);

/*==============================================================================
 * Individual Effects
 *============================================================================*/

/**
 * @brief Rainbow effect across all segments
 * @param dev       Pointer to driver handle
 * @param offset    Phase offset (0-255)
 */
void SM16703P_Effect_Rainbow(SM16703P_Handle_t *dev, uint8_t offset);

/**
 * @brief Rainbow cycle (spinning rainbow)
 * @param dev       Pointer to driver handle
 * @param speed     Rotation speed (0-255)
 */
void SM16703P_Effect_RainbowCycle(SM16703P_Handle_t *dev, uint8_t speed);

/**
 * @brief Chase effect with single color
 * @param dev       Pointer to driver handle
 * @param color     Color to chase
 * @param position  Current position
 * @param tail_len  Tail length
 * @param sparkle   Enable sparkle effect
 */
void SM16703P_Effect_Chase(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                           uint16_t position, uint8_t tail_len, bool sparkle);

/**
 * @brief Rainbow chase effect
 * @param dev       Pointer to driver handle
 * @param position  Current position
 * @param tail_len  Tail length
 */
void SM16703P_Effect_ChaseRainbow(SM16703P_Handle_t *dev, uint16_t position, uint8_t tail_len);

/**
 * @brief Meteor effect (falling star)
 * @param dev       Pointer to driver handle
 * @param color     Meteor color
 * @param position  Current position
 * @param tail_len  Tail length
 * @param fade      Fade factor (0-255)
 */
void SM16703P_Effect_Meteor(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                            uint16_t position, uint8_t tail_len, uint8_t fade);

/**
 * @brief Fire effect (simulates flickering flame)
 * @param dev       Pointer to driver handle
 * @param intensity  Fire intensity (0-255)
 */
void SM16703P_Effect_Fire(SM16703P_Handle_t *dev, uint8_t intensity);

/**
 * @brief Twinkle effect (random LEDs blink)
 * @param dev       Pointer to driver handle
 * @param color     Twinkle color
 * @param density   Probability of twinkle (0-255)
 * @param speed     Twinkle speed (0-255)
 */
void SM16703P_Effect_Twinkle(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                             uint8_t density, uint8_t speed);

/**
 * @brief Wave effect (sine wave of color)
 * @param dev       Pointer to driver handle
 * @param color1    First color
 * @param color2    Second color
 * @param position  Wave position (0-255)
 * @param width     Wave width (0-255)
 */
void SM16703P_Effect_Wave(SM16703P_Handle_t *dev, SM16703P_Color_t color1,
                          SM16703P_Color_t color2, uint8_t position, uint8_t width);

/**
 * @brief Pulse effect (all segments pulse)
 * @param dev       Pointer to driver handle
 * @param color     Pulse color
 * @param intensity  Current intensity (0-255)
 * @param speed     Pulse speed (0-255)
 */
void SM16703P_Effect_Pulse(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                           uint8_t intensity, uint8_t speed);

/**
 * @brief Gradient effect (smooth transition between colors)
 * @param dev       Pointer to driver handle
 * @param color1    Start color
 * @param color2    End color
 * @param offset    Gradient offset (0-255)
 */
void SM16703P_Effect_Gradient(SM16703P_Handle_t *dev, SM16703P_Color_t color1,
                              SM16703P_Color_t color2, uint8_t offset);

/**
 * @brief Police effect (alternating red/blue)
 * @param dev       Pointer to driver handle
 * @param position  Current position
 */
void SM16703P_Effect_Police(SM16703P_Handle_t *dev, uint16_t position);

/**
 * @brief Traffic light effect (red -> yellow -> green)
 * @param dev       Pointer to driver handle
 * @param state     Current state (0=red, 1=yellow, 2=green)
 */
void SM16703P_Effect_TrafficLight(SM16703P_Handle_t *dev, uint8_t state);

/*==============================================================================
 * Utility Functions for Effects
 *============================================================================*/

/**
 * @brief Random color generator
 * @return Random RGB color
 */
SM16703P_Color_t SM16703P_Effect_RandomColor(void);

/**
 * @brief Get color based on temperature (Kelvin)
 * @param temp_k    Temperature in Kelvin (1000-10000)
 * @param color     Output color
 */
void SM16703P_Effect_ColorFromTemp(uint16_t temp_k, SM16703P_Color_t *color);

/**
 * @brief Calculate brightness for sine wave effect
 * @param phase     Phase (0-255)
 * @param amplitude Amplitude (0-255)
 * @return Brightness value
 */
uint8_t SM16703P_Effect_SineWave(uint8_t phase, uint8_t amplitude);

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_EFFECTS_H */
