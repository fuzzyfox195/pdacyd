#pragma once

#include <stdint.h>

namespace PDACYD {
namespace BatteryService {

bool begin();
uint8_t readPercent();

} // namespace BatteryService
} // namespace PDACYD
