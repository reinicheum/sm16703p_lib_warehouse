#include "warehouse_commands.h"
#include <string.h>
#include <stdio.h>
#include "main.h"

static Rack_t* s_rack = NULL;
static SM16703P_Handle_t* s_led = NULL;
static bool s_test_mode = false;
static uint16_t s_test_segment = 0;
static uint32_t s_test_last_time = 0;
static uint32_t s_test_interval_ms = 300;
static bool s_effect_running = false;
static uint8_t s_current_effect = 0;
static uint16_t s_effect_counter = 0;

static uint16_t popcount16(uint16_t x) {
    uint16_t count = 0;
    while (x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

void Commands_Init(Rack_t* rack, SM16703P_Handle_t* led) {
    s_rack = rack;
    s_led = led;
    s_test_mode = false;
    s_effect_running = false;
    s_test_last_time = 0;
}

uint16_t Commands_Process(const uint8_t* data, uint16_t len, uint8_t* response) {
    if (!data || len < 1 || !response) return 0;

    uint8_t cmd = data[0];

    switch (cmd) {
        case CMD_HIGHLIGHT_CELLS:
            if (!s_rack) {
                response[0] = cmd;
                response[1] = RESP_ERROR_RACK_NOT_FOUND;
                return 2;
            }
            response[0] = cmd;
            response[1] = RESP_OK;
            return 2;

        case CMD_CLEAR_HIGHLIGHTS:
            if (s_led) {
                SM16703P_ClearAll(s_led);
            }
            response[0] = cmd;
            response[1] = RESP_OK;
            return 2;

        case CMD_SET_BRIGHTNESS:
            if (len >= 2 && s_led) {
                SM16703P_SetBrightness(s_led, data[1]);
            }
            response[0] = cmd;
            response[1] = RESP_OK;
            return 2;

        case CMD_TEST_MODE:
            if (len >= 2) {
                Commands_TestMode(data[1] != 0);
            }
            response[0] = cmd;
            response[1] = RESP_OK;
            return 2;

        case CMD_GET_VERSION:
            response[0] = cmd;
            response[1] = RESP_OK;
            strcpy((char*)&response[2], Commands_GetVersion());
            return 2 + strlen(Commands_GetVersion()) + 1;

        default:
            response[0] = cmd;
            response[1] = RESP_ERROR_INVALID_CMD;
            return 2;
    }
}

const char* Commands_GetVersion(void) {
    return "1.0.0";
}

void Commands_TestMode(bool enable) {
    s_test_mode = enable;
    s_test_segment = 0;
    s_test_last_time = 0;
    if (!enable && s_led) {
        SM16703P_ClearAll(s_led);
    }
}

bool Commands_IsTestMode(void) {
    return s_test_mode;
}

void Commands_TestModeUpdate(void) {
    if (!s_test_mode || !s_led || !s_rack) return;

    uint32_t now = HAL_GetTick();
    if (now - s_test_last_time >= s_test_interval_ms) {
        s_test_last_time = now;

        uint16_t total = Rack_GetTotalSegments(s_rack);
        if (total == 0) return;

        SM16703P_ClearAll(s_led);

        SM16703P_Color_t col;
        switch (s_test_segment % 3) {
            case 0: col.red = 255; col.green = 0; col.blue = 0; break;
            case 1: col.red = 0; col.green = 255; col.blue = 0; break;
            default: col.red = 0; col.green = 0; col.blue = 255; break;
        }

        SM16703P_SetSegmentColor(s_led, s_test_segment % total, col);
        SM16703P_Update(s_led);
        s_test_segment++;
    }
}
