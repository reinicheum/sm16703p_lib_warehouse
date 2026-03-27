/**
 * @file warehouse_commands.h
 * @brief Command processor for warehouse LED system
 * @author Lead Embedded Engineer
 * @version 1.0.0
 */

#ifndef WAREHOUSE_COMMANDS_H
#define WAREHOUSE_COMMANDS_H

#include <stdint.h>
#include <stdbool.h>
#include "sm16703p.h"
#include "warehouse_rack.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Command Types
 *============================================================================*/

typedef enum {
    CMD_HIGHLIGHT_CELLS = 0x01,     /* Highlight specific cells */
    CMD_CLEAR_HIGHLIGHTS = 0x02,    /* Clear all highlights */
    CMD_SET_CELL_STATUS = 0x03,     /* Set cell occupied/empty */
    CMD_GET_STATUS = 0x04,          /* Request rack status */
    CMD_SET_BRIGHTNESS = 0x05,      /* Set global brightness */
    CMD_EFFECT_START = 0x06,        /* Start demo effect */
    CMD_EFFECT_STOP = 0x07,         /* Stop demo effect */
    CMD_TEST_MODE = 0x08,           /* Enter test mode */
    CMD_GET_VERSION = 0x09,         /* Get firmware version */
    CMD_RESET = 0x0F                /* Reset system */
} CommandType_t;

/*==============================================================================
 * Command Response Codes
 *============================================================================*/

typedef enum {
    RESP_OK = 0x00,
    RESP_ERROR_INVALID_CMD = 0x01,
    RESP_ERROR_INVALID_PARAM = 0x02,
    RESP_ERROR_RACK_NOT_FOUND = 0x03,
    RESP_ERROR_LEVEL_INVALID = 0x04,
    RESP_ERROR_CELL_INVALID = 0x05,
    RESP_ERROR_BUSY = 0x06
} CommandResponse_t;

/*==============================================================================
 * Command Structures
 *============================================================================*/

#pragma pack(push, 1)

typedef struct {
    uint8_t command;            /* Command type (CommandType_t) */
    uint8_t rack_id;            /* Target rack ID */
    uint8_t level;              /* Level index (0-2) */
    uint16_t cell_bitmap;       /* Bitmap of cells */
    uint8_t color_count;        /* Number of colors in payload */
    /* Variable: RGB data follows */
} HighlightCommand_t;

typedef struct {
    uint8_t command;
    uint8_t rack_id;
    uint8_t level;
    uint8_t cell_index;
    uint8_t occupied;           /* 0=empty, 1=occupied */
    uint8_t product_id[16];     /* Product identifier */
} SetCellStatusCommand_t;

typedef struct {
    uint8_t command;
    uint8_t rack_id;
    uint8_t brightness;         /* 0-255 */
} SetBrightnessCommand_t;

typedef struct {
    uint8_t command;
    uint8_t rack_id;
    uint8_t effect_id;          /* Effect type */
    uint8_t speed;              /* Speed 0-255 */
} EffectCommand_t;

typedef struct {
    uint8_t command;
    uint8_t response_code;      /* CommandResponse_t */
    uint8_t rack_id;
    uint8_t level_count;
    uint16_t cell_bitmap;
    uint8_t cell_states[48];    /* 3 levels × 16 cells */
} StatusResponse_t;

#pragma pack(pop)

/*==============================================================================
 * Public Functions
 *============================================================================*/

/**
 * @brief Initialize command processor
 * @param rack      Pointer to rack structure
 * @param led       Pointer to LED driver handle
 */
void Commands_Init(Rack_t* rack, SM16703P_Handle_t* led);

/**
 * @brief Process incoming command
 * @param data      Command data buffer
 * @param len       Length of data
 * @param response  Output buffer for response (can be NULL if no response needed)
 * @return          Length of response, 0 if no response
 */
uint16_t Commands_Process(const uint8_t* data, uint16_t len, uint8_t* response);

/**
 * @brief Get version string
 * @return Pointer to version string
 */
const char* Commands_GetVersion(void);

/**
 * @brief Enter test mode (sequentially light all segments)
 * @param enable    true to enable, false to disable
 */
void Commands_TestMode(bool enable);

/**
 * @brief Check if test mode is active
 * @return true if test mode active
 */
bool Commands_IsTestMode(void);

/**
 * @brief Update test mode (call in main loop)
 */
void Commands_TestModeUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_COMMANDS_H */
