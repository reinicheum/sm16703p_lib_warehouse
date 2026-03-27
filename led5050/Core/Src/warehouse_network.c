/**
 * @file warehouse_network.c
 * @brief Network interface implementation (stub for now)
 */

#include "warehouse_network.h"
#include <string.h>
#include <stdio.h>

/*==============================================================================
 * Static Variables
 *============================================================================*/

static NetworkProtocol_t s_protocol = NETWORK_PROTOCOL_UDP;
static NetworkMode_t s_mode = NETWORK_MODE_SERVER;
static uint16_t s_port = NETWORK_DEFAULT_PORT;
static bool s_connected = false;
static char s_remote_ip[16] = {0};

static OnHighlightCells_t s_highlight_callback = NULL;
static OnConnectionEvent_t s_connection_callback = NULL;

/*==============================================================================
 * Private Helper Functions
 *============================================================================*/

/**
 * @brief Count bits set in 16-bit value
 */
static uint16_t popcount16(uint16_t x) {
    uint16_t count = 0;
    while (x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

/*==============================================================================
 * Public Functions
 *============================================================================*/

bool Network_Init(NetworkProtocol_t protocol, NetworkMode_t mode, uint16_t port, const char* remote_ip) {
    s_protocol = protocol;
    s_mode = mode;
    s_port = port;

    if (remote_ip) {
        strncpy(s_remote_ip, remote_ip, sizeof(s_remote_ip) - 1);
        s_remote_ip[sizeof(s_remote_ip) - 1] = '\0';
    }

    /* TODO: Initialize your Ethernet hardware here (LWIP, W5500, etc.) */

    s_connected = true;

    if (s_connection_callback) {
        s_connection_callback(true, s_remote_ip);
    }

    return true;
}

void Network_SetHighlightCallback(OnHighlightCells_t callback) {
    s_highlight_callback = callback;
}

void Network_SetConnectionCallback(OnConnectionEvent_t callback) {
    s_connection_callback = callback;
}

bool Network_SendStatus(uint8_t rack_id, uint8_t level, uint16_t cell_states) {
    /* TODO: Send UDP/TCP packet with status */
    (void)rack_id;
    (void)level;
    (void)cell_states;
    return true;
}

void Network_Process(void) {
    /* TODO: Poll network and process incoming packets */
    /* When packet received, call parse_frame() */
}

bool Network_IsConnected(void) {
    return s_connected;
}
