// The splice box opened: every cable that ends in it with its colored lines, and which is joined to which. Two clicks join two lines. It wants the
// splicing van close by
#pragma once
#include <cstdint>
#include <string>

namespace splice {
constexpr double VAN = 25;                                         // m the van may be away
bool Box(uint32_t id, const std::string& title, bool pressed);     // one stands at it with empty hands: its card, and it opens. True, always
bool Empty(bool pressed);                                          // the same for the traffic boxes on the ground
bool IsOpen();
uint32_t Which();                                                  // the box that is open, or 0
void Close();
void Tick();
void Frame(uintptr_t site);
}
