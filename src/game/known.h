// Whether the game can make a thing today. It cannot when the item pack is missing: what we keep for such a thing waits for it then, see base/rest.h
#pragma once
#include "../../third_party/modloader/modloader.h"

namespace game {
bool Known(const MLApi* ml, const char* item);                     // true as well where the game's list cannot be read: then nobody can tell
}
