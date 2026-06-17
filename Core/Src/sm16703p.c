#include "sm16703p.h"
#include "sm16703p_config.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/*==============================================================================
 * Private constants & macros
 *============================================================================*/
#define BITS_PER_BYTE           8
#define BYTES_PER_SEG           3
#define COLOR_ORDER_G           0
#define COLOR_ORDER_R           1
#define COLOR_ORDER_B           2

/*==============================================================================
 * Private globals
 *============================================================================*/
static SM16703P_Handle_t *active_dev = NULL;
static volatile bool      transfer_running = false;
static uint16_t          *pwm_buffer = NULL;
static uint32_t           pwm_buffer_len = 0;
static uint16_t           ccr_0 = 0, ccr_1 = 0;

/* External HAL handles */
extern TIM_HandleTypeDef htim2;
extern DMA_HandleTypeDef hdma_tim2_ch2;

/*==============================================================================
 * Private helper functions
 *============================================================================*/
static void calculate_ccr_values(void) {
    TIM_HandleTypeDef *htim = &htim2;
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != 0) {
        timer_clock *= 2;
    }

    uint32_t arr = (uint32_t)((float)timer_clock * SM16703P_PERIOD_NS / 1000000000.0f);
    if (arr < 1) arr = 1;
    if (arr > 65535) arr = 65535;
    htim->Instance->ARR = (uint16_t)(arr - 1);
    htim->Instance->EGR = TIM_EGR_UG;

    uint32_t ccr0_val = (uint32_t)((float)SM16703P_T0H_NS / SM16703P_PERIOD_NS * arr);
    uint32_t ccr1_val = (uint32_t)((float)SM16703P_T1H_NS / SM16703P_PERIOD_NS * arr);
    ccr_0 = (ccr0_val > 0) ? (uint16_t)(ccr0_val - 1) : 0;
    ccr_1 = (ccr1_val > 0) ? (uint16_t)(ccr1_val - 1) : 0;
}

static void pack_colors(SM16703P_Handle_t *dev, uint8_t *dst) {
    for (uint16_t i = 0; i < dev->segment_count; i++) {
        uint8_t r = (dev->segment_colors[i].red * dev->brightness) / 255;
        uint8_t g = (dev->segment_colors[i].green * dev->brightness) / 255;
        uint8_t b = (dev->segment_colors[i].blue * dev->brightness) / 255;
        dst[i * BYTES_PER_SEG + COLOR_ORDER_G] = g;
        dst[i * BYTES_PER_SEG + COLOR_ORDER_R] = r;
        dst[i * BYTES_PER_SEG + COLOR_ORDER_B] = b;
    }
}

static void fill_byte(uint8_t byte, uint16_t **buf_pos) {
    for (int8_t bit = 7; bit >= 0; bit--) {
        uint8_t b = (byte >> bit) & 1;
        *(*buf_pos)++ = b ? ccr_1 : ccr_0;
    }
}

static uint32_t build_pwm_buffer(uint8_t *packed, uint16_t num_leds, uint16_t *pwm_buf) {
    uint16_t *ptr = pwm_buf;
    uint32_t total_bytes = num_leds * BYTES_PER_SEG;
    for (uint32_t i = 0; i < total_bytes; i++) {
        fill_byte(packed[i], &ptr);
    }
    uint16_t reset_pulses = (uint16_t)((float)SM16703P_RESET_US / (SM16703P_PERIOD_NS / 1000.0f));
    if (reset_pulses < 40) reset_pulses = 40;
    for (uint16_t i = 0; i < reset_pulses; i++) {
        *ptr++ = 0;
    }
    return (uint32_t)(ptr - pwm_buf);
}

/* ============================================================================
 * ИСПРАВЛЕННЫЙ DMA CALLBACK - НЕ ОСТАНАВЛИВАЕТ ТАЙМЕР!
 * ============================================================================ */
static void dma_full_cplt(DMA_HandleTypeDef *hdma) {
    (void)hdma;  // Подавляем предупреждение о неиспользуемом параметре

    if (active_dev) {
        active_dev->transfer_complete = true;
    }
    transfer_running = false;

    // НЕ ОСТАНАВЛИВАЕМ ТАЙМЕР И DMA!
    // Просто сбрасываем флаг прерывания для следующего запуска
    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_CC2);
}

/*==============================================================================
 * Public API functions
 *============================================================================*/
bool SM16703P_Init(SM16703P_Handle_t *dev, uint16_t segments) {
    if (!dev || segments == 0 || segments > SM16703P_MAX_SEGMENTS) return false;

    memset(dev, 0, sizeof(SM16703P_Handle_t));
    dev->segment_count = segments;
    dev->brightness = SM16703P_DEFAULT_BRIGHTNESS;
    dev->transfer_complete = true;
    dev->auto_refresh = SM16703P_AUTO_REFRESH_ENABLE;
    dev->refresh_rate_ms = SM16703P_REFRESH_RATE_MS;

    dev->segment_colors = (SM16703P_Color_t*)malloc(segments * sizeof(SM16703P_Color_t));
    if (!dev->segment_colors) return false;
    memset(dev->segment_colors, 0, segments * sizeof(SM16703P_Color_t));

    for (int i = 0; i < SM16703P_MAX_GROUPS; i++) {
        dev->group_sizes[i] = 0;
        dev->group_enabled[i] = false;
    }

    static bool timer_initialized = false;
    if (!timer_initialized) {
        calculate_ccr_values();
        uint32_t max_bytes = SM16703P_MAX_SEGMENTS * BYTES_PER_SEG;
        uint32_t max_pulses = max_bytes * BITS_PER_BYTE + 100;
        pwm_buffer = (uint16_t*)malloc(max_pulses * sizeof(uint16_t));
        if (!pwm_buffer) {
            free(dev->segment_colors);
            return false;
        }
        timer_initialized = true;
    }
    active_dev = dev;
    return true;
}

void SM16703P_Deinit(SM16703P_Handle_t *dev) {
    if (!dev) return;
    if (dev->segment_colors) free(dev->segment_colors);
    dev->segment_colors = NULL;
}

void SM16703P_Update(SM16703P_Handle_t *dev) {
    if (!dev || !dev->transfer_complete || transfer_running) return;

    uint8_t packed[SM16703P_MAX_SEGMENTS * BYTES_PER_SEG];
    pack_colors(dev, packed);
    pwm_buffer_len = build_pwm_buffer(packed, dev->segment_count, pwm_buffer);

    TIM_HandleTypeDef *htim = &htim2;
    TIM_CCxChannelCmd(htim->Instance, TIM_CHANNEL_2, TIM_CCx_DISABLE);
    DMA_HandleTypeDef *hdma = &hdma_tim2_ch2;
    hdma->XferCpltCallback = dma_full_cplt;
    if (HAL_DMA_Start_IT(hdma, (uint32_t)pwm_buffer, (uint32_t)&htim->Instance->CCR2, pwm_buffer_len) != HAL_OK)
        return;
    __HAL_TIM_ENABLE_DMA(htim, TIM_DMA_CC2);
    __HAL_TIM_ENABLE(htim);
    TIM_CCxChannelCmd(htim->Instance, TIM_CHANNEL_2, TIM_CCx_ENABLE);
    dev->transfer_complete = false;
    transfer_running = true;
}

void SM16703P_SetBrightness(SM16703P_Handle_t *dev, uint8_t brightness) {
    if (!dev) return;
    dev->brightness = brightness;
    if (dev->auto_refresh) SM16703P_Update(dev);
}

bool SM16703P_SetSegmentRGB(SM16703P_Handle_t *dev, uint16_t segment, uint8_t red, uint8_t green, uint8_t blue) {
    if (!dev || segment >= dev->segment_count) return false;
    dev->segment_colors[segment].red = red;
    dev->segment_colors[segment].green = green;
    dev->segment_colors[segment].blue = blue;
    if (dev->auto_refresh) SM16703P_Update(dev);
    return true;
}

bool SM16703P_SetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t color) {
    return SM16703P_SetSegmentRGB(dev, segment, color.red, color.green, color.blue);
}

bool SM16703P_SetSegmentPreset(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_PresetColor_t preset) {
    SM16703P_Color_t color = SM16703P_GetPresetColor(preset);
    return SM16703P_SetSegmentColor(dev, segment, color);
}

bool SM16703P_GetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t *color) {
    if (!dev || segment >= dev->segment_count || !color) return false;
    *color = dev->segment_colors[segment];
    return true;
}

void SM16703P_SetSegmentsColor(SM16703P_Handle_t *dev, uint16_t *segments, uint16_t count, SM16703P_Color_t color) {
    if (!dev || !segments) return;
    for (uint16_t i = 0; i < count; i++) {
        if (segments[i] < dev->segment_count) dev->segment_colors[segments[i]] = color;
    }
    if (dev->auto_refresh) SM16703P_Update(dev);
}

bool SM16703P_CreateGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t *segments, uint16_t count) {
    if (!dev || group_id >= SM16703P_MAX_GROUPS || !segments || count == 0) return false;
    if (count > SM16703P_MAX_SEGMENTS) count = SM16703P_MAX_SEGMENTS;
    dev->group_sizes[group_id] = count;
    memcpy(dev->group_members[group_id], segments, count * sizeof(uint16_t));
    dev->group_enabled[group_id] = true;
    return true;
}

bool SM16703P_AddToGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment) {
    if (!dev || group_id >= SM16703P_MAX_GROUPS || segment >= dev->segment_count) return false;
    uint16_t size = dev->group_sizes[group_id];
    if (size >= SM16703P_MAX_SEGMENTS) return false;
    for (uint16_t i = 0; i < size; i++)
        if (dev->group_members[group_id][i] == segment) return true;
    dev->group_members[group_id][size] = segment;
    dev->group_sizes[group_id]++;
    return true;
}

bool SM16703P_RemoveFromGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment) {
    if (!dev || group_id >= SM16703P_MAX_GROUPS) return false;
    uint16_t size = dev->group_sizes[group_id];
    for (uint16_t i = 0; i < size; i++) {
        if (dev->group_members[group_id][i] == segment) {
            for (uint16_t j = i; j < size - 1; j++)
                dev->group_members[group_id][j] = dev->group_members[group_id][j + 1];
            dev->group_sizes[group_id]--;
            return true;
        }
    }
    return false;
}

bool SM16703P_SetGroupColor(SM16703P_Handle_t *dev, uint8_t group_id, SM16703P_Color_t color) {
    if (!dev || group_id >= SM16703P_MAX_GROUPS || !dev->group_enabled[group_id]) return false;
    dev->group_colors[group_id] = color;
    for (uint16_t i = 0; i < dev->group_sizes[group_id]; i++) {
        uint16_t seg = dev->group_members[group_id][i];
        if (seg < dev->segment_count) dev->segment_colors[seg] = color;
    }
    if (dev->auto_refresh) SM16703P_Update(dev);
    return true;
}

void SM16703P_EnableGroup(SM16703P_Handle_t *dev, uint8_t group_id, bool enable) {
    if (dev && group_id < SM16703P_MAX_GROUPS) dev->group_enabled[group_id] = enable;
}

uint16_t SM16703P_GetGroupSize(SM16703P_Handle_t *dev, uint8_t group_id) {
    if (!dev || group_id >= SM16703P_MAX_GROUPS) return 0;
    return dev->group_sizes[group_id];
}

void SM16703P_FillAll(SM16703P_Handle_t *dev, SM16703P_Color_t color) {
    if (!dev) return;
    for (uint16_t i = 0; i < dev->segment_count; i++) dev->segment_colors[i] = color;
    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_ClearAll(SM16703P_Handle_t *dev) {
    SM16703P_Color_t black = {0,0,0};
    SM16703P_FillAll(dev, black);
}

void SM16703P_EffectRainbow(SM16703P_Handle_t *dev, uint8_t offset) {
    if (!dev) return;
    for (uint16_t i = 0; i < dev->segment_count; i++) {
        uint16_t hue = (i * 360 / dev->segment_count + offset * 360 / 256) % 360;
        SM16703P_HSVtoRGB(hue, 255, 255, &dev->segment_colors[i]);
    }
    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_EffectChase(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint16_t position, uint8_t tail_len) {
    if (!dev || tail_len == 0) return;
    SM16703P_ClearAll(dev);
    for (int t = 0; t <= tail_len; t++) {
        uint16_t seg = (position - t + dev->segment_count) % dev->segment_count;
        uint8_t brt = (tail_len - t) * 255 / tail_len;
        dev->segment_colors[seg].red = (color.red * brt) / 255;
        dev->segment_colors[seg].green = (color.green * brt) / 255;
        dev->segment_colors[seg].blue = (color.blue * brt) / 255;
    }
    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_EffectBreath(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint8_t intensity) {
    if (!dev) return;
    uint8_t r = (color.red * intensity) / 255;
    uint8_t g = (color.green * intensity) / 255;
    uint8_t b = (color.blue * intensity) / 255;
    for (uint16_t i = 0; i < dev->segment_count; i++) {
        dev->segment_colors[i].red = r;
        dev->segment_colors[i].green = g;
        dev->segment_colors[i].blue = b;
    }
    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_HSVtoRGB(uint16_t hue, uint8_t saturation, uint8_t value, SM16703P_Color_t *color) {
    if (!color) return;
    if (saturation == 0) {
        color->red = color->green = color->blue = value;
        return;
    }
    uint8_t region = hue / 60;
    uint8_t remainder = (hue % 60) * 255 / 60;
    uint8_t p = (value * (255 - saturation)) / 255;
    uint8_t q = (value * (255 - (saturation * remainder) / 255)) / 255;
    uint8_t t = (value * (255 - (saturation * (255 - remainder)) / 255)) / 255;
    switch (region) {
        case 0: color->red = value; color->green = t; color->blue = p; break;
        case 1: color->red = q; color->green = value; color->blue = p; break;
        case 2: color->red = p; color->green = value; color->blue = t; break;
        case 3: color->red = p; color->green = q; color->blue = value; break;
        case 4: color->red = t; color->green = p; color->blue = value; break;
        default: color->red = value; color->green = p; color->blue = q; break;
    }
}

static const SM16703P_Color_t preset_colors[] =
{
    {0,0,0},           // SM16703P_COLOR_BLACK
    {255,0,0},         // SM16703P_COLOR_RED
    {0,255,0},         // SM16703P_COLOR_GREEN
    {0,0,255},         // SM16703P_COLOR_BLUE
    {255,255,0},       // SM16703P_COLOR_YELLOW
    {0,255,255},       // SM16703P_COLOR_CYAN
    {255,0,255},       // SM16703P_COLOR_MAGENTA
    {255,255,255},     // SM16703P_COLOR_WHITE
    {255,128,0},       // SM16703P_COLOR_ORANGE
    {128,0,255},       // SM16703P_COLOR_PURPLE

    {255,0,0},         // SM16703P_COLOR_RAINBOW_RED
    {255,165,0},       // SM16703P_COLOR_RAINBOW_ORANGE
    {255,255,0},       // SM16703P_COLOR_RAINBOW_YELLOW
    {0,255,0},         // SM16703P_COLOR_RAINBOW_GREEN
    {0,0,255},         // SM16703P_COLOR_RAINBOW_BLUE
    {75,0,130},        // SM16703P_COLOR_RAINBOW_INDIGO
    {238,130,238},     // SM16703P_COLOR_RAINBOW_VIOLET
};

SM16703P_Color_t SM16703P_GetPresetColor(SM16703P_PresetColor_t preset) {
    if (preset >= sizeof(preset_colors)/sizeof(preset_colors[0]))
        preset = SM16703P_COLOR_BLACK;
    return preset_colors[preset];
}

void SM16703P_InterpolateColor(SM16703P_Color_t c1, SM16703P_Color_t c2, uint8_t progress, SM16703P_Color_t *result) {
    if (!result) return;
    result->red   = c1.red   + ((c2.red   - c1.red)   * progress) / 255;
    result->green = c1.green + ((c2.green - c1.green) * progress) / 255;
    result->blue  = c1.blue  + ((c2.blue  - c1.blue)  * progress) / 255;
}

/*==============================================================================
 * Additional Effects Implementations
 *============================================================================*/

void SM16703P_Effect_Meteor(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                            uint16_t position, uint8_t tail_len, uint8_t fade) {
    if (!dev || tail_len == 0) return;

    SM16703P_ClearAll(dev);

    for (int t = 0; t <= tail_len; t++) {
        uint16_t seg = (position - t + dev->segment_count) % dev->segment_count;
        uint8_t brightness = 255 - (t * fade / tail_len);
        if (brightness > 255) brightness = 255;

        dev->segment_colors[seg].red = (color.red * brightness) / 255;
        dev->segment_colors[seg].green = (color.green * brightness) / 255;
        dev->segment_colors[seg].blue = (color.blue * brightness) / 255;
    }

    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_Effect_Fire(SM16703P_Handle_t *dev, uint8_t intensity) {
    if (!dev) return;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        uint8_t flicker = rand() % (intensity / 2) + (intensity / 4);
        uint8_t r = 255;
        uint8_t g = flicker;
        uint8_t b = flicker / 2;

        dev->segment_colors[i].red = r;
        dev->segment_colors[i].green = g;
        dev->segment_colors[i].blue = b;
    }

    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_Effect_Police(SM16703P_Handle_t *dev, uint16_t position) {
    if (!dev) return;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        if ((position / 4) % 2 == 0) {
            // Красный режим
            if (i % 4 == 0 || i % 4 == 1) {
                dev->segment_colors[i].red = 255;
                dev->segment_colors[i].green = 0;
                dev->segment_colors[i].blue = 0;
            } else {
                dev->segment_colors[i].red = 0;
                dev->segment_colors[i].green = 0;
                dev->segment_colors[i].blue = 0;
            }
        } else {
            // Синий режим
            if (i % 4 == 2 || i % 4 == 3) {
                dev->segment_colors[i].red = 0;
                dev->segment_colors[i].green = 0;
                dev->segment_colors[i].blue = 255;
            } else {
                dev->segment_colors[i].red = 0;
                dev->segment_colors[i].green = 0;
                dev->segment_colors[i].blue = 0;
            }
        }
    }

    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_Effect_Twinkle(SM16703P_Handle_t *dev, SM16703P_Color_t color,
                             uint8_t density, uint8_t speed) {
    if (!dev) return;

    static uint16_t twinkle_counter = 0;
    twinkle_counter++;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        if ((rand() % 255) < density) {
            uint8_t brightness = (rand() % 255) * speed / 255;
            dev->segment_colors[i].red = (color.red * brightness) / 255;
            dev->segment_colors[i].green = (color.green * brightness) / 255;
            dev->segment_colors[i].blue = (color.blue * brightness) / 255;
        }
    }

    if (dev->auto_refresh) SM16703P_Update(dev);
}

void SM16703P_Effect_Wave(SM16703P_Handle_t *dev, SM16703P_Color_t color1,
                          SM16703P_Color_t color2, uint8_t position, uint8_t width) {
    if (!dev) return;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        uint8_t wave_pos = (i * 256 / dev->segment_count + position) % 256;
        uint8_t intensity;

        if (wave_pos < width) {
            intensity = (wave_pos * 255) / width;
        } else if (wave_pos < 128) {
            intensity = 255 - ((wave_pos - width) * 255) / (128 - width);
        } else {
            intensity = 0;
        }

        SM16703P_Color_t result;
        SM16703P_InterpolateColor(color1, color2, intensity, &result);
        dev->segment_colors[i] = result;
    }

    if (dev->auto_refresh) SM16703P_Update(dev);
}
