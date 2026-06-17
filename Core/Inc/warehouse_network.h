#ifndef WAREHOUSE_NETWORK_H
#define WAREHOUSE_NETWORK_H

#include <stdint.h>
#include <stdbool.h>
#include "warehouse_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*OnHighlightCells_t)(uint8_t rack_id, uint8_t level, uint16_t cell_bitmap, uint8_t* colors);
typedef void (*OnConnectionEvent_t)(bool connected, const char* remote_ip);

bool Network_Init(uint8_t protocol, uint8_t mode, uint16_t port, const char* remote_ip);
void Network_SetHighlightCallback(OnHighlightCells_t callback);
void Network_SetConnectionCallback(OnConnectionEvent_t callback);
bool Network_SendStatus(uint8_t rack_id, uint8_t level, uint16_t cell_states);
void Network_Process(void);
bool Network_IsConnected(void);

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_NETWORK_H */
