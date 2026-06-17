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

/* Effect mode enumeration */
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

typedef struct {
    SM16703P_EffectMode_t mode;
    uint16_t speed;
    uint8_t intensity;
    SM16703P_Color_t color1;
    SM16703P_Color_t color2;
    uint16_t start_segment;
    uint16_t end_segment;
    bool loop;
    bool reverse;
} SM16703P_EffectParams_t;

void SM16703P_Effects_Init(SM16703P_Handle_t *dev, SM16703P_EffectParams_t *params);
bool SM16703P_Effects_Run(SM16703P_Handle_t *dev, SM16703P_EffectParams_t *params, uint32_t elapsed_ms);
void SM16703P_Effects_Stop(SM16703P_Handle_t *dev);

void SM16703P_Effect_Rainbow(SM16703P_Handle_t *dev, uint8_t offset);
void SM16703P_Effect_RainbowCycle(SM16703P_Handle_t *dev, uint8_t speed);
void SM16703P_Effect_Chase(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                           uint16_t position, uint8_t tail_len, bool sparkle);
void SM16703P_Effect_ChaseRainbow(SM16703P_Handle_t *dev, uint16_t position, uint8_t tail_len);
void SM16703P_Effect_Meteor(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                            uint16_t position, uint8_t tail_len, uint8_t fade);
void SM16703P_Effect_Fire(SM16703P_Handle_t *dev, uint8_t intensity);
void SM16703P_Effect_Twinkle(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                             uint8_t density, uint8_t speed);
void SM16703P_Effect_Wave(SM16703P_Handle_t *dev, SM16703P_Color_t color1,
                          SM16703P_Color_t color2, uint8_t position, uint8_t width);
void SM16703P_Effect_Pulse(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                           uint8_t intensity, uint8_t speed);
void SM16703P_Effect_Gradient(SM16703P_Handle_t *dev, SM16703P_Color_t color1,
                              SM16703P_Color_t color2, uint8_t offset);
void SM16703P_Effect_Police(SM16703P_Handle_t *dev, uint16_t position);
void SM16703P_Effect_TrafficLight(SM16703P_Handle_t *dev, uint8_t state);

SM16703P_Color_t SM16703P_Effect_RandomColor(void);
void SM16703P_Effect_ColorFromTemp(uint16_t temp_k, SM16703P_Color_t *color);
uint8_t SM16703P_Effect_SineWave(uint8_t phase, uint8_t amplitude);

#ifdef __cplusplus
}
#endif

#endif /* SM16703P_EFFECTS_H */
