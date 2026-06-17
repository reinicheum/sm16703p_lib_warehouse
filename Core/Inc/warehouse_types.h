/**
 * @file warehouse_types.h
 * @brief Common types for warehouse LED system
 */

#ifndef WAREHOUSE_TYPES_H
#define WAREHOUSE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Command Types
 *============================================================================*/
#define CMD_HIGHLIGHT_CELLS     0x01
#define CMD_CLEAR_HIGHLIGHTS    0x02
#define CMD_SET_CELL_STATUS     0x03
#define CMD_GET_STATUS          0x04
#define CMD_SET_BRIGHTNESS      0x05
#define CMD_EFFECT_START        0x06
#define CMD_EFFECT_STOP         0x07
#define CMD_TEST_MODE           0x08
#define CMD_GET_VERSION         0x09
#define CMD_RESET               0x0F

/*==============================================================================
 * Command Response Codes
 *============================================================================*/
#define RESP_OK                 0x00
#define RESP_ERROR_INVALID_CMD  0x01
#define RESP_ERROR_INVALID_PARAM 0x02
#define RESP_ERROR_RACK_NOT_FOUND 0x03
#define RESP_ERROR_LEVEL_INVALID 0x04
#define RESP_ERROR_CELL_INVALID  0x05
#define RESP_ERROR_BUSY         0x06

/*==============================================================================
 * Network Configuration
 *============================================================================*/
#define NETWORK_BUFFER_SIZE         512
#define NETWORK_DEFAULT_PORT        8888
#define NETWORK_UDP_BROADCAST_PORT  8889

#define NETWORK_PROTOCOL_UDP        0
#define NETWORK_PROTOCOL_TCP        1

#define NETWORK_MODE_SERVER         0
#define NETWORK_MODE_CLIENT         1
#define NETWORK_MODE_UDP_BROADCAST  2

/*==============================================================================
 * Rack Configuration
 *============================================================================*/
#define MAX_LEVELS              3
#define MAX_CELLS_PER_LEVEL     16
#define MAX_SEGMENTS_TOTAL      48

/*==============================================================================
 * Type Definitions
 *============================================================================*/
typedef enum {
    RACK_TYPE_SMALL = 0,
    RACK_TYPE_MEDIUM,
    RACK_TYPE_LARGE
} RackType_t;

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_TYPES_H */
