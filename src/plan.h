// Planner: what of ours one can plan, and what of that is built
#pragma once
namespace plan {
void Open();                                                       // another map
void Tick();
bool Wanted(const char* type, double x, double z, double within, double out[2]);      // where the nearest planned one of that sort is, across the map
}
