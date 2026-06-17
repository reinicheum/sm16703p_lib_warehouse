#ifndef WAREHOUSE_COMMANDS_H
#define WAREHOUSE_COMMANDS_H

#include <stdint.h>
#include <stdbool.h>
#include "sm16703p.h"
#include "warehouse_rack.h"
#include "warehouse_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * Public Functions
 *============================================================================*/
void Commands_Init(Rack_t* rack, SM16703P_Handle_t* led);
uint16_t Commands_Process(const uint8_t* data, uint16_t len, uint8_t* response);
const char* Commands_GetVersion(void);
void Commands_TestMode(bool enable);
bool Commands_IsTestMode(void);
void Commands_TestModeUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* WAREHOUSE_COMMANDS_H */
