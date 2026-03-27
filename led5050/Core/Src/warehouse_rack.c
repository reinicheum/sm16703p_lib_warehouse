/**
 * @file warehouse_rack.c
 * @brief Implementation of rack management
 */

#include "warehouse_rack.h"
#include <string.h>

/*==============================================================================
 * Private Helper Functions
 *============================================================================*/

static uint16_t popcount16(uint16_t x) {
    uint16_t count = 0;
    while (x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

static SM16703P_Color_t get_default_color_for_cell(uint8_t cell_idx, bool occupied) {
    SM16703P_Color_t color;
    (void)cell_idx;

    if (occupied) {
        color.red = 0;
        color.green = 50;
        color.blue = 0;
    } else {
        color.red = 20;
        color.green = 20;
        color.blue = 20;
    }
    return color;
}

/*==============================================================================
 * Public Functions
 *============================================================================*/

bool Rack_Init(Rack_t* rack, uint8_t rack_id, RackType_t rack_type, SM16703P_Handle_t* led_driver) {
    if (rack == NULL || led_driver == NULL) return false;

    memset(rack, 0, sizeof(Rack_t));

    rack->rack_id = rack_id;
    rack->rack_type = rack_type;
    rack->level_count = MAX_LEVELS;
    rack->led_driver = led_driver;

    for (int i = 0; i < MAX_LEVELS; i++) {
        rack->levels[i].level_index = i;
    }

    return true;
}

bool Rack_ConfigureLevel(Rack_t* rack, uint8_t level_idx, uint8_t cell_count, uint16_t base_segment) {
    if (rack == NULL || level_idx >= MAX_LEVELS || cell_count > MAX_CELLS_PER_LEVEL) return false;

    Level_t* level = &rack->levels[level_idx];
    level->cell_count = cell_count;
    level->base_segment = base_segment;

    level->cell_bitmap = 0;
    for (int i = 0; i < cell_count; i++) {
        level->cell_bitmap |= (1 << i);
        level->cells[i].segment_index = base_segment + i;
        level->cells[i].occupied = false;
        level->cells[i].product_id[0] = '\0';
        level->cells[i].default_color = get_default_color_for_cell(i, false);
    }

    return true;
}

bool Rack_HighlightCells(Rack_t* rack, uint8_t level_idx, uint16_t cell_bitmap,
                         SM16703P_Color_t* colors, uint8_t color_count) {
    if (rack == NULL || level_idx >= MAX_LEVELS) return false;

    Level_t* level = &rack->levels[level_idx];

    uint16_t valid_bitmap = cell_bitmap & level->cell_bitmap;
    if (valid_bitmap != cell_bitmap) return false;

    if (color_count != popcount16(cell_bitmap)) return false;

    uint8_t color_idx = 0;
    for (int i = 0; i < MAX_CELLS_PER_LEVEL; i++) {
        if (cell_bitmap & (1 << i)) {
            level->cells[i].default_color = colors[color_idx++];
        }
    }

    Rack_UpdateLEDs(rack);

    return true;
}

void Rack_SetCellOccupied(Rack_t* rack, uint8_t level_idx, uint8_t cell_idx,
                          bool occupied, const char* product_id) {
    if (rack == NULL || level_idx >= MAX_LEVELS || cell_idx >= MAX_CELLS_PER_LEVEL) return;

    Level_t* level = &rack->levels[level_idx];
    Cell_t* cell = &level->cells[cell_idx];

    cell->occupied = occupied;

    if (product_id != NULL) {
        strncpy((char*)cell->product_id, product_id, sizeof(cell->product_id) - 1);
        cell->product_id[sizeof(cell->product_id) - 1] = '\0';
    } else {
        cell->product_id[0] = '\0';
    }

    cell->default_color = get_default_color_for_cell(cell_idx, occupied);

    Rack_UpdateLEDs(rack);
}

bool Rack_GetCellStatus(Rack_t* rack, uint8_t level_idx, uint8_t cell_idx,
                        bool* occupied, char* product_id) {
    if (rack == NULL || level_idx >= MAX_LEVELS || cell_idx >= MAX_CELLS_PER_LEVEL) return false;

    Level_t* level = &rack->levels[level_idx];
    Cell_t* cell = &level->cells[cell_idx];

    if (occupied) *occupied = cell->occupied;
    if (product_id) strcpy(product_id, (char*)cell->product_id);

    return true;
}

void Rack_ClearHighlights(Rack_t* rack, int level_idx) {
    if (rack == NULL) return;

    if (level_idx == -1) {
        for (int l = 0; l < MAX_LEVELS; l++) {
            Level_t* level = &rack->levels[l];
            for (int i = 0; i < level->cell_count; i++) {
                level->cells[i].default_color = get_default_color_for_cell(i, level->cells[i].occupied);
            }
        }
    } else if (level_idx < MAX_LEVELS) {
        Level_t* level = &rack->levels[level_idx];
        for (int i = 0; i < level->cell_count; i++) {
            level->cells[i].default_color = get_default_color_for_cell(i, level->cells[i].occupied);
        }
    }

    Rack_UpdateLEDs(rack);
}

void Rack_UpdateLEDs(Rack_t* rack) {
    if (rack == NULL || rack->led_driver == NULL) return;

    for (int l = 0; l < MAX_LEVELS; l++) {
        Level_t* level = &rack->levels[l];
        for (int i = 0; i < level->cell_count; i++) {
            Cell_t* cell = &level->cells[i];
            SM16703P_SetSegmentColor(rack->led_driver, cell->segment_index, cell->default_color);
        }
    }

    SM16703P_Update(rack->led_driver);
}

uint16_t Rack_GetTotalSegments(Rack_t* rack) {
    if (rack == NULL) return 0;

    uint16_t total = 0;
    for (int l = 0; l < MAX_LEVELS; l++) {
        total += rack->levels[l].cell_count;
    }
    return total;
}
