/**
 * @file warehouse_rack.h
 * @brief Rack and shelf management for warehouse LED system
 */

#ifndef WAREHOUSE_RACK_H
#define WAREHOUSE_RACK_H

#include <stdint.h>
#include <stdbool.h>
#include "sm16703p.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Rack Configuration
 *============================================================================*/

#define MAX_LEVELS              3
#define MAX_CELLS_PER_LEVEL     16
#define MAX_SEGMENTS_TOTAL      48

/*==============================================================================
 * Rack Types
 *============================================================================*/

typedef enum {
    RACK_TYPE_SMALL = 0,
    RACK_TYPE_MEDIUM,
    RACK_TYPE_LARGE
} RackType_t;

/*==============================================================================
 * Cell Structure
 *============================================================================*/

typedef struct {
    uint16_t segment_index;
    bool occupied;
    char product_id[16];
    SM16703P_Color_t default_color;
} Cell_t;

/*==============================================================================
 * Level Structure
 *============================================================================*/

typedef struct {
    uint8_t level_index;
    uint8_t cell_count;
    uint16_t cell_bitmap;
    Cell_t cells[MAX_CELLS_PER_LEVEL];
    uint16_t base_segment;
} Level_t;

/*==============================================================================
 * Rack Structure
 *============================================================================*/

typedef struct {
    uint8_t rack_id;
    RackType_t rack_type;
    uint8_t level_count;
    Level_t levels[MAX_LEVELS];
    SM16703P_Handle_t* led_driver;
} Rack_t;

/*==============================================================================
 * Public Functions
 *============================================================================*/

bool Rack_Init(Rack_t* rack, uint8_t rack_id, RackType_t rack_type, SM16703P_Handle_t* led_driver);
bool Rack_ConfigureLevel(Rack_t* rack, uint8_t level_idx, uint8_t cell_count, uint16_t base_segment);
bool Rack_HighlightCells(Rack_t* rack, uint8_t level_idx, uint16_t cell_bitmap,
                         SM16703P_Color_t* colors, uint8_t color_count);
void Rack_SetCellOccupied(Rack_t* rack, uint8_t level_idx, uint8_t cell_idx, bool occupied, const char* product_id);
bool Rack_GetCellStatus(Rack_t* rack, uint8_t level_idx, uint8_t cell_idx, bool* occupied, char* product_id);
void Rack_ClearHighlights(Rack_t* rack, int level_idx);
void Rack_UpdateLEDs(Rack_t* rack);
uint16_t Rack_GetTotalSegments(Rack_t* rack);

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_RACK_H */
