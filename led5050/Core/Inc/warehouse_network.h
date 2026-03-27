/**
 * @file warehouse_network.h
 * @brief Network interface for warehouse LED control
 */

#ifndef WAREHOUSE_NETWORK_H
#define WAREHOUSE_NETWORK_H

#include <stdint.h>
#include <stdbool.h>
#include "sm16703p.h"
#include "warehouse_rack.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Network Configuration
 *============================================================================*/

#define NETWORK_BUFFER_SIZE         512
#define NETWORK_DEFAULT_PORT        8888
#define NETWORK_UDP_BROADCAST_PORT  8889

/*==============================================================================
 * Network Protocols
 *============================================================================*/

typedef enum {
    NETWORK_PROTOCOL_UDP = 0,
    NETWORK_PROTOCOL_TCP
} NetworkProtocol_t;

typedef enum {
    NETWORK_MODE_SERVER = 0,
    NETWORK_MODE_CLIENT,
    NETWORK_MODE_UDP_BROADCAST
} NetworkMode_t;

/*==============================================================================
 * Network Message Structure
 *============================================================================*/

#pragma pack(push, 1)
typedef struct {
    uint8_t  start_byte;        /* 0xAA - frame start */
    uint8_t  rack_id;           /* Rack identifier (0-255) */
    uint8_t  level;             /* 0=bottom, 1=middle, 2=top */
    uint16_t cell_bitmap;       /* Bitmap of cells to highlight (max 16 cells per level) */
    uint8_t  color_count;       /* Number of colors in payload */
    /* Variable length RGB data follows: [R,G,B] for each highlighted cell */
} NetworkFrame_t;
#pragma pack(pop)

/*==============================================================================
 * Callback Types
 *============================================================================*/

typedef void (*OnHighlightCells_t)(uint8_t rack_id, uint8_t level, uint16_t cell_bitmap, uint8_t* colors);
typedef void (*OnConnectionEvent_t)(bool connected, const char* remote_ip);

/*==============================================================================
 * Public Functions
 *============================================================================*/

bool Network_Init(NetworkProtocol_t protocol, NetworkMode_t mode, uint16_t port, const char* remote_ip);
void Network_SetHighlightCallback(OnHighlightCells_t callback);
void Network_SetConnectionCallback(OnConnectionEvent_t callback);
bool Network_SendStatus(uint8_t rack_id, uint8_t level, uint16_t cell_states);
void Network_Process(void);
bool Network_IsConnected(void);

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_NETWORK_H */
