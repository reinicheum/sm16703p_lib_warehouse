/**
 * @file sm16703p.c
 * @brief Professional LED Driver Implementation for SM16703P
 */

#include "sm16703p.h"
#include <stdlib.h>
#include <string.h>

/*==============================================================================
 * Private Constants
 *============================================================================*/

/** SPI encoding for data bits at 10 MHz */
static const uint8_t BIT_ENCODING[2][2] = {
    {0xE0, 0x00},  /* Bit 0: 3 HIGH + 7 LOW -> 0.3us + 0.7us */
    {0xFE, 0x00}   /* Bit 1: 7 HIGH + 3 LOW -> 0.7us + 0.3us */
};

/** Preset color lookup table */
static const SM16703P_Color_t PRESET_COLORS[] = {
    {0, 0, 0},       /* BLACK */
    {255, 0, 0},     /* RED */
    {0, 255, 0},     /* GREEN */
    {0, 0, 255},     /* BLUE */
    {255, 255, 0},   /* YELLOW */
    {0, 255, 255},   /* CYAN */
    {255, 0, 255},   /* MAGENTA */
    {255, 255, 255}, /* WHITE */
    {255, 128, 0},   /* ORANGE */
    {128, 0, 255}    /* PURPLE */
};

/*==============================================================================
 * Private Functions
 *============================================================================*/

/**
 * @brief Encode color data into SPI buffer
 * @param dev       Driver handle
 * @param buffer    Output buffer
 * @param size      Output buffer size
 * @return          Number of bytes written
 */
static uint32_t encode_buffer(SM16703P_Handle_t *dev, uint8_t *buffer, uint32_t size) {
    uint32_t spi_idx = 0;
    uint16_t seg;

    (void)size; /* Parameter validation handled at call site */

    for (seg = 0; seg < dev->segment_count; seg++) {
        /* Apply global brightness to each component */
        uint8_t r = (dev->segment_colors[seg].red * dev->brightness) / 255;
        uint8_t g = (dev->segment_colors[seg].green * dev->brightness) / 255;
        uint8_t b = (dev->segment_colors[seg].blue * dev->brightness) / 255;

        /* Combine into 24-bit GRB format (datasheet order) */
        uint32_t color = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;

        /* Encode each bit */
        for (int bit = 23; bit >= 0; bit--) {
            uint8_t bit_val = (color >> bit) & 1;
            buffer[spi_idx++] = BIT_ENCODING[bit_val][0];
            buffer[spi_idx++] = BIT_ENCODING[bit_val][1];
        }
    }

    /* Add reset signal (minimum 80us) */
    for (int i = 0; i < 100; i++) {
        buffer[spi_idx++] = 0x00;
    }

    return spi_idx;
}

/*==============================================================================
 * Public Functions
 *============================================================================*/

bool SM16703P_Init(SM16703P_Handle_t *dev, SPI_HandleTypeDef *hspi, uint16_t segments) {
    if (dev == NULL || hspi == NULL || segments == 0 || segments > SM16703P_MAX_SEGMENTS) {
        return false;
    }

    /* Initialize structure */
    memset(dev, 0, sizeof(SM16703P_Handle_t));

    dev->hspi = hspi;
    dev->segment_count = segments;
    dev->brightness = SM16703P_DEFAULT_BRIGHTNESS;
    dev->transfer_complete = true;
    dev->auto_refresh = true;
    dev->refresh_rate_ms = 50;

    /* Allocate color buffer */
    dev->segment_colors = (SM16703P_Color_t*)malloc(segments * sizeof(SM16703P_Color_t));
    if (dev->segment_colors == NULL) {
        return false;
    }
    memset(dev->segment_colors, 0, segments * sizeof(SM16703P_Color_t));

    /* Allocate DMA buffer */
    uint32_t buf_size = SM16703P_SPI_BUFFER_SIZE(segments);
    dev->dma_buffer = (uint8_t*)malloc(buf_size);
    if (dev->dma_buffer == NULL) {
        free(dev->segment_colors);
        return false;
    }

    /* Clear all groups */
    for (int i = 0; i < SM16703P_MAX_GROUPS; i++) {
        dev->group_sizes[i] = 0;
        dev->group_enabled[i] = false;
    }

    return true;
}

void SM16703P_Deinit(SM16703P_Handle_t *dev) {
    if (dev == NULL) return;

    if (dev->segment_colors != NULL) {
        free(dev->segment_colors);
        dev->segment_colors = NULL;
    }

    if (dev->dma_buffer != NULL) {
        free(dev->dma_buffer);
        dev->dma_buffer = NULL;
    }

    memset(dev, 0, sizeof(SM16703P_Handle_t));
}

void SM16703P_Update(SM16703P_Handle_t *dev) {
    if (dev == NULL || dev->transfer_complete == false) {
        return;
    }

    uint32_t spi_size = encode_buffer(dev, dev->dma_buffer, SM16703P_SPI_BUFFER_SIZE(dev->segment_count));

    dev->transfer_complete = false;
    HAL_SPI_Transmit_DMA(dev->hspi, dev->dma_buffer, spi_size);
}

void SM16703P_SetBrightness(SM16703P_Handle_t *dev, uint8_t brightness) {
    if (dev == NULL) return;
    dev->brightness = brightness;

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

bool SM16703P_SetSegmentRGB(SM16703P_Handle_t *dev, uint16_t segment, uint8_t red, uint8_t green, uint8_t blue) {
    if (dev == NULL || segment >= dev->segment_count) {
        return false;
    }

    dev->segment_colors[segment].red = red;
    dev->segment_colors[segment].green = green;
    dev->segment_colors[segment].blue = blue;

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }

    return true;
}

bool SM16703P_SetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t color) {
    return SM16703P_SetSegmentRGB(dev, segment, color.red, color.green, color.blue);
}

bool SM16703P_SetSegmentPreset(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_PresetColor_t preset) {
    if (preset >= sizeof(PRESET_COLORS) / sizeof(PRESET_COLORS[0])) {
        preset = SM16703P_COLOR_BLACK;
    }
    return SM16703P_SetSegmentColor(dev, segment, PRESET_COLORS[preset]);
}

bool SM16703P_GetSegmentColor(SM16703P_Handle_t *dev, uint16_t segment, SM16703P_Color_t *color) {
    if (dev == NULL || segment >= dev->segment_count || color == NULL) {
        return false;
    }

    *color = dev->segment_colors[segment];
    return true;
}

void SM16703P_SetSegmentsColor(SM16703P_Handle_t *dev, uint16_t *segments, uint16_t count, SM16703P_Color_t color) {
    if (dev == NULL || segments == NULL) return;

    for (uint16_t i = 0; i < count; i++) {
        if (segments[i] < dev->segment_count) {
            dev->segment_colors[segments[i]] = color;
        }
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

bool SM16703P_CreateGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t *segments, uint16_t count) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS || segments == NULL || count == 0) {
        return false;
    }

    if (count > SM16703P_MAX_SEGMENTS) {
        count = SM16703P_MAX_SEGMENTS;
    }

    dev->group_sizes[group_id] = count;
    memcpy(dev->group_members[group_id], segments, count * sizeof(uint16_t));
    dev->group_enabled[group_id] = true;

    return true;
}

bool SM16703P_AddToGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS || segment >= dev->segment_count) {
        return false;
    }

    uint16_t size = dev->group_sizes[group_id];
    if (size >= SM16703P_MAX_SEGMENTS) {
        return false;
    }

    /* Check if already in group */
    for (uint16_t i = 0; i < size; i++) {
        if (dev->group_members[group_id][i] == segment) {
            return true; /* Already present */
        }
    }

    dev->group_members[group_id][size] = segment;
    dev->group_sizes[group_id]++;

    return true;
}

bool SM16703P_RemoveFromGroup(SM16703P_Handle_t *dev, uint8_t group_id, uint16_t segment) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS) {
        return false;
    }

    uint16_t size = dev->group_sizes[group_id];
    for (uint16_t i = 0; i < size; i++) {
        if (dev->group_members[group_id][i] == segment) {
            /* Shift remaining elements */
            for (uint16_t j = i; j < size - 1; j++) {
                dev->group_members[group_id][j] = dev->group_members[group_id][j + 1];
            }
            dev->group_sizes[group_id]--;
            return true;
        }
    }

    return false;
}

bool SM16703P_SetGroupColor(SM16703P_Handle_t *dev, uint8_t group_id, SM16703P_Color_t color) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS || !dev->group_enabled[group_id]) {
        return false;
    }

    dev->group_colors[group_id] = color;

    for (uint16_t i = 0; i < dev->group_sizes[group_id]; i++) {
        uint16_t seg = dev->group_members[group_id][i];
        if (seg < dev->segment_count) {
            dev->segment_colors[seg] = color;
        }
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }

    return true;
}

void SM16703P_EnableGroup(SM16703P_Handle_t *dev, uint8_t group_id, bool enable) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS) return;
    dev->group_enabled[group_id] = enable;
}

uint16_t SM16703P_GetGroupSize(SM16703P_Handle_t *dev, uint8_t group_id) {
    if (dev == NULL || group_id >= SM16703P_MAX_GROUPS) return 0;
    return dev->group_sizes[group_id];
}

void SM16703P_FillAll(SM16703P_Handle_t *dev, SM16703P_Color_t color) {
    if (dev == NULL) return;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        dev->segment_colors[i] = color;
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

void SM16703P_ClearAll(SM16703P_Handle_t *dev) {
    SM16703P_Color_t black = {0, 0, 0};
    SM16703P_FillAll(dev, black);
}

void SM16703P_EffectRainbow(SM16703P_Handle_t *dev, uint8_t offset) {
    if (dev == NULL) return;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        uint16_t hue = (i * 360 / dev->segment_count + offset * 360 / 256) % 360;
        SM16703P_HSVtoRGB(hue, 255, 255, &dev->segment_colors[i]);
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

void SM16703P_EffectChase(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint16_t position, uint8_t tail_len) {
    if (dev == NULL) return;

    /* Clear all */
    SM16703P_ClearAll(dev);

    /* Apply chase with tail */
    for (int t = 0; t <= tail_len; t++) {
        uint16_t seg = (position - t + dev->segment_count) % dev->segment_count;
        uint8_t brightness = (tail_len - t) * 255 / tail_len;

        dev->segment_colors[seg].red = (color.red * brightness) / 255;
        dev->segment_colors[seg].green = (color.green * brightness) / 255;
        dev->segment_colors[seg].blue = (color.blue * brightness) / 255;
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

void SM16703P_EffectBreath(SM16703P_Handle_t *dev, SM16703P_Color_t color, uint8_t intensity) {
    if (dev == NULL) return;

    uint8_t r = (color.red * intensity) / 255;
    uint8_t g = (color.green * intensity) / 255;
    uint8_t b = (color.blue * intensity) / 255;

    for (uint16_t i = 0; i < dev->segment_count; i++) {
        dev->segment_colors[i].red = r;
        dev->segment_colors[i].green = g;
        dev->segment_colors[i].blue = b;
    }

    if (dev->auto_refresh) {
        SM16703P_Update(dev);
    }
}

/*==============================================================================
 * Utility Functions
 *============================================================================*/

void SM16703P_HSVtoRGB(uint16_t hue, uint8_t saturation, uint8_t value, SM16703P_Color_t *color) {
    uint8_t region, remainder, p, q, t;

    if (saturation == 0) {
        color->red = value;
        color->green = value;
        color->blue = value;
        return;
    }

    region = hue / 60;
    remainder = (hue % 60) * 255 / 60;

    p = (value * (255 - saturation)) / 255;
    q = (value * (255 - (saturation * remainder) / 255)) / 255;
    t = (value * (255 - (saturation * (255 - remainder)) / 255)) / 255;

    switch (region) {
        case 0:
            color->red = value;
            color->green = t;
            color->blue = p;
            break;
        case 1:
            color->red = q;
            color->green = value;
            color->blue = p;
            break;
        case 2:
            color->red = p;
            color->green = value;
            color->blue = t;
            break;
        case 3:
            color->red = p;
            color->green = q;
            color->blue = value;
            break;
        case 4:
            color->red = t;
            color->green = p;
            color->blue = value;
            break;
        default:
            color->red = value;
            color->green = p;
            color->blue = q;
            break;
    }
}

SM16703P_Color_t SM16703P_GetPresetColor(SM16703P_PresetColor_t preset) {
    if (preset >= sizeof(PRESET_COLORS) / sizeof(PRESET_COLORS[0])) {
        preset = SM16703P_COLOR_BLACK;
    }
    return PRESET_COLORS[preset];
}

void SM16703P_InterpolateColor(SM16703P_Color_t color1, SM16703P_Color_t color2, uint8_t progress, SM16703P_Color_t *result) {
    if (result == NULL) return;

    result->red = color1.red + ((color2.red - color1.red) * progress) / 255;
    result->green = color1.green + ((color2.green - color1.green) * progress) / 255;
    result->blue = color1.blue + ((color2.blue - color1.blue) * progress) / 255;
}

/*==============================================================================
 * HAL Callback (to be placed in main.c or stm32g4xx_it.c)
 *============================================================================*/
