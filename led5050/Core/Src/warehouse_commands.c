/**
 * @file warehouse_commands.c
 * @brief Implementation of command processor
 */

#include "warehouse_commands.h"
#include "warehouse_rack.h"
#include <string.h>
#include <stdio.h>

/* В начале файла добавьте эти определения */
#define MAX_CELLS_PER_LEVEL 16

/*==============================================================================
 * Version Information
 *============================================================================*/

#define FIRMWARE_VERSION_MAJOR  1
#define FIRMWARE_VERSION_MINOR  0
#define FIRMWARE_VERSION_PATCH  0
#define FIRMWARE_VERSION_STR    "1.0.0"

/*==============================================================================
 * Static Variables
 *============================================================================*/

static Rack_t* s_rack = NULL;
static SM16703P_Handle_t* s_led = NULL;

static bool s_test_mode = false;
static uint16_t s_test_segment = 0;
static uint32_t s_test_last_time = 0;
static uint32_t s_test_interval_ms = 300;

static bool s_effect_running = false;
static uint8_t s_current_effect = 0;
static uint16_t s_effect_counter = 0;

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

/* Остальной код warehouse_commands.c без изменений */
