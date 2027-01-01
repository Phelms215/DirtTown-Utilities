// Catch basins that are connected to the sewer take the water that stands around their grate. It is gone then: the sewer has it
#pragma once
#include <cstdint>

namespace drains {
enum State { NOTHING, RUNS, LOW };                                 // LOW: water is there, but it stands lower than the grate
void Open();
void Tick();
State Of(uint32_t basin);
}
